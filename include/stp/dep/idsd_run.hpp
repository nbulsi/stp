// SPDX-License-Identifier: MIT
#pragma once
#include <cstddef>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

namespace stp::aig
{
struct IdsdLut
{
  std::vector<size_t> inputs;
  std::string truth;
};

struct IdsdNetwork
{
  // Slots 0 and 1 are constants, followed by original inputs and then LUTs.
  std::vector<IdsdLut> gates;
  size_t output = 0;
};

struct IdsdStats
{
  size_t attempted = 0;
  size_t synthesized = 0;
};

struct Network;
Network synthesize_idsd_network(const IdsdNetwork &network, size_t num_inputs);
void print_idsd_network(std::ostream &out, const IdsdNetwork &network, size_t num_inputs);
std::optional<IdsdNetwork> decompose_idsd(std::string table, size_t num_inputs);
}
