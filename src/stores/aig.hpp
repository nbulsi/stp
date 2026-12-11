// SPDX-License-Identifier: MIT
#pragma once

#include <alice/alice.hpp>
#include <stp/aig/aiger.hpp>

namespace stp
{
struct StoredAig
{
  std::string name;
  aig::Network network;
};

inline std::string aig_summary(const aig::Network &network)
{
  return "nodes=" + std::to_string(1 + network.inputs.size() + network.gates.size()) +
         " AND=" + std::to_string(network.gates.size()) +
         " PI=" + std::to_string(network.inputs.size()) +
         " PO=" + std::to_string(network.outputs.size()) +
         " levels=" + std::to_string(aig::topology(network).depth);
}
} // namespace stp

namespace alice
{
ALICE_ADD_STORE(stp::StoredAig, "aig", "a", "AIG circuit", "AIG circuits")

ALICE_DESCRIBE_STORE(stp::StoredAig, element)
{
  return element.name + " " + stp::aig_summary(element.network);
}

inline stp::StoredAig &current_aig(const environment::ptr &env)
{
  auto &entries = env->store<stp::StoredAig>();
  if (entries.empty()) throw std::runtime_error("AIG store is empty; use read_aiger first");
  return entries.current();
}

inline void read_aig_file(const environment::ptr &env, const std::string &filename)
{
  auto network = stp::aig::read_aiger(filename);
  const auto summary = stp::aig_summary(network);
  env->store<stp::StoredAig>().extend() = {filename, std::move(network)};
  // The BENCH/truth viewer also consults the default store, so leave it selected.
  env->out() << "[i] Read " << filename << ' ' << summary << '\n';
}

inline void write_aig_file(const environment::ptr &env, const stp::aig::Network &network,
                           const std::string &filename)
{
  stp::aig::write_aiger(network, filename);
  env->out() << "[i] Wrote " << filename << ' ' << stp::aig_summary(network) << '\n';
}
} // namespace alice
