// SPDX-License-Identifier: MIT
#include "idsd_run.hpp"
#include <stp/dsd/decomposer.hpp>
#include <ostream>

namespace stp::aig
{
void print_idsd_network(std::ostream &out, const IdsdNetwork &network, size_t num_inputs)
{
  const auto signal = [&](size_t slot) {
    if (slot < 2) return std::to_string(slot);
    if (slot < num_inputs + 2) return "d" + std::to_string(num_inputs + 2 - slot);
    return "lut" + std::to_string(slot - num_inputs - 1);
  };

  for (size_t i = 0; i < network.gates.size(); ++i)
  {
    const auto &gate = network.gates[i];
    out << "[idsd] lut" << i + 1 << " inputs=";
    const char *separator = "";
    for (const auto input : gate.inputs)
    {
      out << separator << signal(input);
      separator = ",";
    }
    out << " tt=" << gate.truth << '\n';
  }
  out << "[idsd] h=" << signal(network.output) << '\n';
}

std::optional<IdsdNetwork> decompose_idsd(std::string table, size_t num_inputs)
{
  std::replace(table.begin(), table.end(), 'x', '-');
  std::vector<size_t> inputs;
  for (size_t i = num_inputs; i > 0; --i) inputs.push_back(i + 1);

  // Merge compatible cofactors before running dense IDSD, in MSB-to-LSB order.
  for (size_t i = inputs.size(); i > 0; --i)
  {
    const size_t stride = table.size() >> i;
    std::string merged;
    merged.reserve(table.size() / 2);
    bool compatible = true;
    for (size_t offset = 0; compatible && offset < table.size(); offset += 2 * stride)
      for (size_t j = 0; j < stride; ++j)
      {
        const char high = table[offset + j], low = table[offset + stride + j];
        if (high != '-' && low != '-' && high != low)
        {
          compatible = false;
          break;
        }
        merged.push_back(high == '-' ? low : high);
      }
    if (compatible)
    {
      table = std::move(merged);
      inputs.erase(inputs.begin() + (i - 1));
    }
  }

  IdsdNetwork result;
  if (inputs.empty())
  {
    result.output = table.front() == '1';
    return result;
  }

  std::vector<std::string> variables;
  for (size_t i = 0; i < inputs.size(); ++i) variables.push_back("d" + std::to_string(i));
  DsdDecomposer decomposer(size_t{1} << 18);
  if (!decomposer.run_incomplete(table, variables, "po", std::nullopt, 1).valid)
    return std::nullopt;

  const auto &network = decomposer.graph;
  std::vector<size_t> care_rows;
  for (size_t i = 0; i < table.size(); ++i)
    if (table[i] != '-') care_rows.push_back(i);
  std::vector<size_t> slots(network.get_lines().size());
  std::vector<std::vector<bool>> values(network.get_lines().size(),
                                       std::vector<bool>(care_rows.size()));
  for (size_t i = 0; i < inputs.size(); ++i)
  {
    const auto line = network.get_inputs()[i];
    slots[line] = inputs[inputs.size() - 1 - i];
    for (size_t j = 0; j < care_rows.size(); ++j)
      values[line][j] = ((table.size() - 1 - care_rows[j]) >> i) & 1;
  }

  for (const auto &gate : network.get_gates())
  {
    const auto &fanins = gate.get_inputs();
    if (fanins.empty() || fanins.size() > 4) return std::nullopt;
    const auto type = gate.get_type();
    IdsdLut lut;
    lut.truth.resize(size_t{1} << fanins.size(), '0');
    for (size_t i = 0; i < lut.truth.size(); ++i)
      if (type(lut.truth.size() - i) == 0) lut.truth[i] = '1';
    // CircuitGraph fanins are MSB first, whereas Kitty expects LSB first.
    for (auto fanin = fanins.rbegin(); fanin != fanins.rend(); ++fanin)
      lut.inputs.push_back(slots[*fanin]);
    const auto output = gate.get_output();
    slots[output] = 2 + num_inputs + result.gates.size();
    for (size_t i = 0; i < care_rows.size(); ++i)
    {
      size_t assignment = 0;
      for (auto fanin : fanins) assignment = (assignment << 1) | values[fanin][i];
      values[output][i] = lut.truth[assignment] == '1';
    }
    result.gates.push_back(std::move(lut));
  }

  const auto output = network.get_outputs().front();
  for (size_t i = 0; i < care_rows.size(); ++i)
    if (values[output][i] != (table[care_rows[i]] == '1')) return std::nullopt;
  result.output = slots[output];
  return result;
}
}
