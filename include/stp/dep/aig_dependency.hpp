// SPDX-License-Identifier: MIT
#pragma once
#include <kitty/bit_operations.hpp>
#include <kitty/dc_truth_table_with_constraint_2.hpp>
#include <string>
#include <utility>
#include <vector>

std::string paper_dependency_bits(const std::string& target, const std::vector<std::string>& divisors);

inline std::pair<kitty::dc_truth_table, std::string> paper_dependency(
    const std::vector<kitty::dynamic_truth_table>& divisors,
    const kitty::dynamic_truth_table& target)
{
  // The caller already reverses divisors so the first is the most significant input.
  const auto to_stp = [](const kitty::dynamic_truth_table& table) {
    std::string bits(table.num_bits(), '0');
    for (size_t i = 0; i < bits.size(); ++i)
      if (kitty::get_bit(table, i)) bits[bits.size() - 1 - i] = '1';
    return bits;
  };

  std::vector<std::string> tables;
  tables.reserve(divisors.size());
  for (const auto& divisor : divisors) tables.push_back(to_stp(divisor));
  auto result = paper_dependency_bits(to_stp(target), tables);

  kitty::dynamic_truth_table values(divisors.size()), dont_cares(divisors.size());
  for (size_t i = 0; i < result.size(); ++i)
  {
    const char bit = result[result.size() - 1 - i];
    if (bit == '1') kitty::set_bit(values, i);
    if (bit == 'x') kitty::set_bit(dont_cares, i);
  }
  return {kitty::dc_truth_table(std::move(values), std::move(dont_cares)), std::move(result)};
}
