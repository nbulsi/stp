// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace stp::aig
{
using Literal = uint32_t;
using NodeId = uint32_t;
inline NodeId node(Literal literal) { return literal >> 1; }

enum class Kind { undefined, input, and_gate };
struct Node
{
  Kind kind = Kind::undefined;
  Literal left = 0, right = 0;
};

struct Network
{
  std::vector<Node> nodes{1};
  std::vector<NodeId> inputs, gates;
  std::vector<Literal> outputs;
  std::vector<std::string> footer;
};

struct Topology
{
  std::vector<NodeId> order;
  std::vector<std::vector<NodeId>> fanouts;
  std::vector<unsigned> level, references;
  unsigned depth = 0;
};

inline Topology topology(const Network &aig)
{
  Topology result;
  result.fanouts.resize(aig.nodes.size());
  result.level.resize(aig.nodes.size());
  result.references.resize(aig.nodes.size());
  std::vector<unsigned> pending(aig.nodes.size());
  auto check = [&](Literal literal) {
    const auto id = node(literal);
    if (id >= aig.nodes.size() || (id && aig.nodes[id].kind == Kind::undefined))
      throw std::runtime_error("AIGER references an undefined node");
    return id;
  };
  for (auto id : aig.gates)
  {
    const auto &gate = aig.nodes[id];
    for (auto literal : {gate.left, gate.right})
    {
      const auto child = check(literal);
      ++result.references[child];
      result.fanouts[child].push_back(id);
      pending[id] += aig.nodes[child].kind == Kind::and_gate;
    }
    if (!pending[id]) result.order.push_back(id);
  }
  for (size_t i = 0; i < result.order.size(); ++i)
  {
    const auto id = result.order[i];
    const auto &gate = aig.nodes[id];
    result.level[id] = 1 + std::max(result.level[node(gate.left)], result.level[node(gate.right)]);
    for (auto user : result.fanouts[id])
      if (--pending[user] == 0) result.order.push_back(user);
  }
  if (result.order.size() != aig.gates.size())
    throw std::runtime_error("AIGER contains a combinational cycle");
  for (auto literal : aig.outputs)
  {
    const auto id = check(literal);
    ++result.references[id];
    result.depth = std::max(result.depth, result.level[id]);
  }
  return result;
}

inline std::string line(std::istream &in)
{
  std::string value;
  if (!std::getline(in, value)) throw std::runtime_error("unexpected end of AIGER");
  if (!value.empty() && value.back() == '\r') value.pop_back();
  return value;
}

inline std::vector<uint64_t> aiger_integers(std::istream &in)
{
  std::vector<uint64_t> values;
  for (std::string token; in >> token;)
  {
    uint64_t value;
    const auto end = token.data() + token.size();
    const auto parsed = std::from_chars(token.data(), end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end)
      throw std::runtime_error("invalid AIGER integer");
    values.push_back(value);
  }
  return values;
}

inline uint32_t read_delta(std::istream &in)
{
  uint64_t result = 0;
  for (unsigned shift = 0; shift <= 28; shift += 7)
  {
    const auto byte = in.get();
    if (byte == std::char_traits<char>::eof()) throw std::runtime_error("truncated AIGER delta");
    result |= uint64_t(byte & 127) << shift;
    if (!(byte & 128) && result <= std::numeric_limits<uint32_t>::max())
      return static_cast<uint32_t>(result);
    if (!(byte & 128)) break;
  }
  throw std::runtime_error("invalid AIGER delta");
}

inline Network read_aiger(const std::string &filename)
{
  std::ifstream in(filename, std::ios::binary);
  if (!in) throw std::runtime_error("cannot open " + filename);
  std::istringstream header(line(in));
  std::string format;
  header >> format;
  const auto counts = aiger_integers(header);
  if ((format != "aig" && format != "aag") || counts.size() < 5 || counts.size() > 9)
    throw std::runtime_error("invalid AIGER header");
  const auto max_id = counts[0], inputs = counts[1], outputs = counts[3], gates = counts[4];
  const bool binary = format == "aig";
  if (counts[2] || std::any_of(counts.begin() + 5, counts.end(), [](auto n) { return n != 0; }))
    throw std::runtime_error("only combinational AIGER without property sections is supported");
  if (max_id > (std::numeric_limits<Literal>::max() >> 1) ||
      inputs > max_id || gates > max_id - inputs ||
      outputs > std::numeric_limits<uint32_t>::max() || (binary && inputs + gates != max_id))
    throw std::runtime_error("invalid AIGER counts");

  Network result;
  result.nodes.resize(max_id + 1);
  auto read_record = [&](size_t size) {
    std::istringstream record(line(in));
    auto values = aiger_integers(record);
    if (values.size() != size ||
        std::any_of(values.begin(), values.end(), [&](auto v) { return v > 2 * max_id + 1; }))
      throw std::runtime_error("invalid AIGER literal record");
    return values;
  };
  auto define_node = [&](Literal lhs, Node entry) {
    const auto id = node(lhs);
    if (!id || (lhs & 1) || result.nodes[id].kind != Kind::undefined)
      throw std::runtime_error("invalid or duplicate AIGER node definition");
    result.nodes[id] = entry;
    return id;
  };
  for (uint64_t i = 0; i < inputs; ++i)
  {
    const auto literal = binary ? 2 * (i + 1) : read_record(1).front();
    result.inputs.push_back(define_node(static_cast<Literal>(literal), {Kind::input}));
  }
  for (uint64_t i = 0; i < outputs; ++i)
    result.outputs.push_back(static_cast<Literal>(read_record(1).front()));
  for (uint64_t i = 0; i < gates; ++i)
  {
    if (binary)
    {
      const auto lhs = static_cast<Literal>(2 * (inputs + i + 1));
      const auto first = read_delta(in), second = read_delta(in);
      if (!first || first > lhs || second > lhs - first)
        throw std::runtime_error("invalid binary AIGER fanins");
      result.gates.push_back(define_node(lhs, {Kind::and_gate, lhs - first, lhs - first - second}));
    }
    else
    {
      const auto values = read_record(3);
      result.gates.push_back(define_node(static_cast<Literal>(values[0]),
          {Kind::and_gate, static_cast<Literal>(values[1]), static_cast<Literal>(values[2])}));
    }
  }
  for (std::string entry; std::getline(in, entry);)
    result.footer.push_back(std::move(entry));
  (void)topology(result);
  return result;
}

inline void write_delta(std::ostream &out, uint32_t delta)
{
  while (delta >= 128)
  {
    out.put(static_cast<char>((delta & 127) | 128));
    delta >>= 7;
  }
  out.put(static_cast<char>(delta));
}

inline std::vector<NodeId> aiger_gate_order(const Network &aig)
{
  std::vector<bool> seen(aig.nodes.size());
  seen[0] = true;
  for (auto input : aig.inputs) seen[input] = true;
  for (auto id : aig.gates)
  {
    const auto &gate = aig.nodes[id];
    if (!seen[node(gate.left)] || !seen[node(gate.right)]) return topology(aig).order;
    seen[id] = true;
  }
  return aig.gates;
}

inline void write_aiger(const Network &aig, const std::string &filename)
{
  const bool binary = filename.size() >= 4 && filename.substr(filename.size() - 4) == ".aig";
  const auto order = topology(aig).order;
  std::ofstream out(filename, std::ios::binary);
  if (!out) throw std::runtime_error("cannot write " + filename);

  std::vector<Literal> literals(aig.nodes.size());
  Literal next = 2;
  for (auto id : aig.inputs) { literals[id] = next; next += 2; }
  for (auto id : order) { literals[id] = next; next += 2; }
  auto map = [&](Literal literal) { return literals[node(literal)] ^ (literal & 1); };
  out << (binary ? "aig " : "aag ") << aig.inputs.size() + order.size() << ' '
      << aig.inputs.size() << " 0 " << aig.outputs.size() << ' ' << order.size() << '\n';
  if (!binary)
    for (auto id : aig.inputs) out << literals[id] << '\n';
  for (auto output : aig.outputs) out << map(output) << '\n';
  for (auto id : order)
  {
    const auto lhs = literals[id];
    auto left = map(aig.nodes[id].left), right = map(aig.nodes[id].right);
    if (left < right) std::swap(left, right);
    if (binary)
    {
      write_delta(out, lhs - left);
      write_delta(out, left - right);
    }
    else
      out << lhs << ' ' << left << ' ' << right << '\n';
  }
  for (const auto &entry : aig.footer) out << entry << '\n';
  out.close();
  if (!out) throw std::runtime_error("failed to write " + filename);
}
} // namespace stp::aig
