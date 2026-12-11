#pragma once
#include <fstream>
#include <cctype>

namespace stp::lutxx {
inline int LUT_PAIR_FANIN_LIMIT = 6;
inline int mx_lut_fanin_limit() { return LUT_PAIR_FANIN_LIMIT - 1; }
}

#include "lut_pair_bidec.hpp"
#include "lut_pair_dsd.hpp"
#include <stdexcept>

namespace stp::lutxx {
struct Result {
  bool found = false;
  std::string method, my, mx;
  std::vector<int> my_vars, mx_vars; // MSB to LSB; 0 denotes MY.

  bool has_dont_cares() const {
    return my.find('x') != std::string::npos || mx.find('x') != std::string::npos;
  }
};

inline std::string parse_table(std::string text) {
  std::string bits;
  const bool binary_prefix = text.rfind("0b", 0) == 0 || text.rfind("0B", 0) == 0;
  const bool hex_prefix = text.rfind("0x", 0) == 0 || text.rfind("0X", 0) == 0;
  if (binary_prefix || (!hex_prefix && text.find_first_of("xX-") != std::string::npos)) {
    bits = binary_prefix ? text.substr(2) : text;
    if (bits.find_first_not_of("01xX-") != std::string::npos)
      throw std::invalid_argument("binary truth table must contain only 0, 1, or x");
    for (auto &bit : bits)
      if (bit == 'X' || bit == '-') bit = 'x';
  } else {
    if (text.rfind("0x", 0) == 0 || text.rfind("0X", 0) == 0) text.erase(0, 2);
    if (text.size() > (1u << 18)) throw std::invalid_argument("truth table exceeds 20 variables");
    for (char c : text) {
      auto value = std::string("0123456789abcdef").find(c);
      if (value == std::string::npos) value = std::string("0123456789ABCDEF").find(c);
      if (value == std::string::npos) throw std::invalid_argument("invalid hexadecimal truth table");
      for (int j = 3; j >= 0; --j) bits += ((value >> j) & 1) ? '1' : '0';
    }
  }
  if (bits.empty() || bits.size() > (1u << 20) || (bits.size() & (bits.size() - 1)))
    throw std::invalid_argument("truth table width must be a power of two, at most 2^20");
  return bits;
}

// Bounds a and b drive MY. The free variables c and shared variables b
// drive MX alongside MY. In each shared slice, conflicting rows must have
// opposite MY values.
inline Result partial_partition(const std::string &bits, const std::vector<int> &order,
                                const std::vector<int> &a, const std::vector<int> &b,
                                const std::vector<int> &c) {
  const auto ao = cofactor_offsets(a, order);
  const auto bo = cofactor_offsets(b, order);
  const auto co = cofactor_offsets(c, order);
  const auto outer_width = bo.size() * co.size();
  std::string inner(ao.size() * bo.size(), 'x'), outer(2 * outer_width, 'x');
  for (size_t shared = 0; shared < bo.size(); ++shared) {
    std::vector<uint64_t> conflicts(ao.size());
    std::vector<int> color(ao.size(), -1);
    for (size_t i = 0; i < ao.size(); ++i)
      for (size_t j = 0; j < i; ++j)
        for (auto offset : co) {
          const char left = bits[ao[i] | bo[shared] | offset];
          const char right = bits[ao[j] | bo[shared] | offset];
          if (left == 'x' || right == 'x' || left == right) continue;
          conflicts[i] |= uint64_t{1} << j;
          conflicts[j] |= uint64_t{1} << i;
          break;
        }

    for (size_t i = 0; i < color.size(); ++i) {
      if (color[i] != -1) continue;
      color[i] = 0;
      std::vector<size_t> pending{i};
      for (size_t row = 0; row < pending.size(); ++row) {
        const auto current = pending[row];
        for (auto edges = conflicts[current]; edges; edges &= edges - 1) {
          const auto neighbor = __builtin_ctzll(edges);
          if (color[neighbor] == color[current]) return {};
          if (color[neighbor] == -1) {
            color[neighbor] = 1 - color[current];
            pending.push_back(neighbor);
          }
        }
      }
    }

    for (size_t i = 0; i < ao.size(); ++i) {
      for (size_t j = 0; j < co.size(); ++j) {
        const char value = bits[ao[i] | bo[shared] | co[j]];
        if (value != 'x')
          outer[(1 - color[i]) * outer_width + shared * co.size() + j] = value;
      }
    }

    // MY is free only when both MX branches already satisfy every care bit
    // in this row. This makes all exported x bits independently assignable.
    for (size_t i = 0; i < ao.size(); ++i) {
      for (size_t j = 0; j < co.size(); ++j) {
        const char value = bits[ao[i] | bo[shared] | co[j]];
        const auto index = shared * co.size() + j;
        if (value != 'x' && (outer[index] != value || outer[outer_width + index] != value)) {
          inner[i * bo.size() + shared] = color[i] ? '1' : '0';
          break;
        }
      }
    }
  }

  auto my_vars = a;
  my_vars.insert(my_vars.end(), b.begin(), b.end());
  std::vector<int> mx_vars{0};
  mx_vars.insert(mx_vars.end(), b.begin(), b.end());
  mx_vars.insert(mx_vars.end(), c.begin(), c.end());
  return {true, b.empty() ? "incomplete disjoint decomposition" : "incomplete bi-decomposition",
          std::move(inner), std::move(outer), std::move(my_vars), std::move(mx_vars)};
}

inline Result decompose_partial(std::string bits, std::vector<int> order, int k) {
  const auto original_bits = bits;
  const auto original_order = order;
  for (size_t pos = order.size(); pos-- > 0;) {
    const size_t stride = size_t{1} << (order.size() - 1 - pos);
    std::string projected;
    projected.reserve(bits.size() / 2);
    bool compatible = true;
    for (size_t base = 0; compatible && base < bits.size(); base += 2 * stride)
      for (size_t j = 0; j < stride; ++j) {
        const char high = bits[base + j], low = bits[base + stride + j];
        if (high != 'x' && low != 'x' && high != low) {
          compatible = false;
          break;
        }
        projected.push_back(high == 'x' ? low : high);
      }
    if (compatible) {
      bits = std::move(projected);
      order.erase(order.begin() + pos);
    }
  }

  if (order.size() <= static_cast<size_t>(k)) {
    return {true, "single LUT (incomplete table)", {}, std::move(bits), {}, std::move(order)};
  }
  const auto search = [k](const std::string &table, const std::vector<int> &vars) -> Result {
    const int n = vars.size();
    if (n > 2 * k - 1) return {};
    for (int shared = 0; shared < k; ++shared)
      for (int bound = 1; bound + shared <= k; ++bound) {
        const int free = n - bound - shared;
        if (free < 0 || shared + free + 1 > k) continue;
        for (const auto &[a, b, c] : enumerate_variable_partitions(vars, bound, shared, free))
          if (auto result = partial_partition(table, vars, a, b, c); result.found)
            return result;
      }
    return {};
  };
  auto result = search(bits, order);
  if (!result.found && order != original_order) return search(original_bits, original_order);
  return result;
}

inline Result decompose(const std::string &bits, int k) {
  if (k != 4 && k != 6) throw std::invalid_argument("-x only supports 4 or 6");
  if (bits.empty() || bits.size() > (1u << 20) || (bits.size() & (bits.size()-1)) ||
      bits.find_first_not_of("01x") != std::string::npos)
    throw std::invalid_argument("invalid binary truth table");
  struct Restore { int old; ~Restore() { LUT_PAIR_FANIN_LIMIT = old; } } restore{LUT_PAIR_FANIN_LIMIT};
  LUT_PAIR_FANIN_LIMIT = k;
  unsigned n = 0;
  while ((size_t{1} << n) < bits.size()) ++n;
  std::vector<int> order;
  if (bits.find('x') != std::string::npos) {
    for (int v = static_cast<int>(n); v > 0; --v) order.push_back(v);
    return decompose_partial(bits, std::move(order), k);
  }
  // Remove variables whose paired cofactors are identical, retaining MSB order.
  for (int v = static_cast<int>(n); v > 0; --v) {
    bool active = false;
    for (size_t i = 0; i < bits.size(); ++i)
      if (bits[i] != bits[i ^ (size_t{1} << (v-1))]) { active = true; break; }
    if (active) order.push_back(v);
  }
  std::string table(size_t{1} << order.size(), '0');
  for (size_t i = 0; i < table.size(); ++i) {
    size_t old = 0;
    for (size_t j = 0; j < order.size(); ++j)
      old |= ((i >> (order.size()-1-j)) & 1) << (order[j]-1);
    table[i] = bits[old];
  }
  if (order.size() <= static_cast<size_t>(k)) return {true, "single LUT", {}, table, {}, order};
  if (order.size() > static_cast<size_t>(2*k-1)) return {};
  auto dsd = run_66lut_dsd_by_mx_subset(table, order);
  if (dsd.found) {
    auto mx_order = dsd.mx_vars_msb2lsb;
    mx_order.insert(mx_order.begin(), 0);
    return {true, "disjoint decomposition", dsd.My, dsd.Mx, dsd.my_vars_msb2lsb, mx_order};
  }
  for (auto [x,y,z] : enumerate_xyz(static_cast<int>(order.size()))) {
    for (const auto &[a,b,c] : enumerate_variable_partitions(order,x,y,z)) {
      std::string mx, symbolic, my;
      if (!solve_MX_MY_from_cofactors(table,order,a,b,c,mx,symbolic,my)) continue;
      auto my_order = a;
      my_order.insert(my_order.end(),b.begin(),b.end());
      std::vector<int> mx_order{0};
      mx_order.insert(mx_order.end(),b.begin(),b.end());
      mx_order.insert(mx_order.end(),c.begin(),c.end());
      // Use merged MX constraints; the legacy symbolic string can retain
      // x in positions constrained by later blocks.
      return {true, "bi-decomposition", my, mx, my_order, mx_order};
    }
  }
  return {};
}
}

namespace stp::lutxx {
inline std::string to_hex(const std::string& bits) {
  if (bits.empty() || bits.find_first_not_of("01") != std::string::npos)
    throw std::invalid_argument("BENCH LUT must contain binary values");
  std::string padded((4 - bits.size() % 4) % 4, '0');
  padded += bits;
  std::string hex = "0x";
  for (size_t i = 0; i < padded.size(); i += 4) {
    unsigned value = 0;
    for (size_t j = 0; j < 4; ++j) value = value * 2 + (padded[i+j] - '0');
    hex += "0123456789abcdef"[value];
  }
  return hex;
}

inline std::string format_table(const std::string &bits) {
  return bits.find('x') == std::string::npos ? to_hex(bits) : "0b" + bits;
}

inline void write_bench(const Result& result, unsigned variable_count,
                        const std::string& filename,
                        const std::string& output_name = "po") {
  if (!result.found) throw std::invalid_argument("no decomposition to export");
  if (variable_count > 20) throw std::invalid_argument("too many BENCH inputs");
  if (output_name.empty() ||
      !(std::isalpha(static_cast<unsigned char>(output_name[0])) || output_name[0] == '_'))
    throw std::invalid_argument("invalid output name");
  for (unsigned char c : output_name)
    if (!(std::isalnum(c) || c == '_')) throw std::invalid_argument("invalid output name");
  // Constant LUTs use one ignored input for compatibility with the LUT reader.
  const unsigned input_count = std::max(1u, variable_count);
  for (unsigned i = 1; i <= input_count; ++i)
    if (output_name == "x" + std::to_string(i))
      throw std::invalid_argument("output name conflicts with an input");
  auto validate = [&](const std::string& bits, const std::vector<int>& vars, bool outer) {
    if (vars.size() > 20 || bits.size() != (size_t{1} << vars.size()) ||
        bits.find_first_not_of("01x") != std::string::npos)
      throw std::invalid_argument("invalid BENCH LUT table");
    for (size_t i = 0; i < vars.size(); ++i) {
      int v = vars[i];
      if (v < 0 || static_cast<unsigned>(v) > variable_count ||
          (v == 0 && (!outer || result.my.empty())) ||
          std::find(vars.begin(), vars.begin()+i, v) != vars.begin()+i)
        throw std::invalid_argument("invalid BENCH LUT input");
    }
  };
  if (!result.my.empty()) validate(result.my, result.my_vars, false);
  validate(result.mx, result.mx_vars, true);
  std::string inner_name = "lutxx_n0";
  if (inner_name == output_name) inner_name += "_";
  std::ofstream stream(filename);
  if (!stream) throw std::runtime_error("cannot write bench file " + filename);
  for (unsigned i = 1; i <= input_count; ++i)
    stream << "INPUT(x" << i << ")\n";
  stream << "OUTPUT(" << output_name << ")\n\n";
  auto emit = [&](const std::string& name, const std::string& bits,
                  const std::vector<int>& vars) {
    stream << name << " = LUT " << format_table(vars.empty() ? bits + bits : bits) << " (";
    // The project LUT reader reverses BENCH inputs; emit LSB-to-MSB order.
    if (vars.empty()) stream << "x1";
    for (size_t i = vars.size(); i-- > 0;) {
      if (i + 1 != vars.size()) stream << ", ";
      stream << (vars[i] == 0 ? inner_name : "x" + std::to_string(vars[i]));
    }
    stream << ")\n";
  };
  if (!result.my.empty()) emit(inner_name, result.my, result.my_vars);
  emit(output_name, result.mx, result.mx_vars);
  stream.close();
  if (!stream) throw std::runtime_error("cannot write bench file " + filename);
}
} // namespace stp::lutxx
