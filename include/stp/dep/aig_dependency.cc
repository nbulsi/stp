// SPDX-License-Identifier: MIT
#include <stp/dep/dep.hpp>

std::string paper_dependency_bits(const std::string& target, const std::vector<std::string>& divisors)
{
  return stp::dependency(target, divisors);
}
