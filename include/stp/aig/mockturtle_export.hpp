// SPDX-License-Identifier: MIT
#pragma once
#include <mockturtle/networks/aig.hpp>
#include <stp/aig/aiger.hpp>

namespace stp::aig
{
inline Network export_aig(const mockturtle::aig_network &aig)
{
  Network result;
  std::vector<NodeId> ids(aig.size());
  const auto literal = [&](mockturtle::aig_network::signal signal) {
    return 2 * ids[aig.get_node(signal)] + aig.is_complemented(signal);
  };
  aig.foreach_pi([&](auto n) {
    ids[n] = result.nodes.size();
    result.inputs.push_back(ids[n]);
    result.nodes.push_back({Kind::input});
  });
  aig.foreach_gate([&](auto n) {
    Node gate{Kind::and_gate};
    aig.foreach_fanin(n, [&](auto f, auto index) {
      (index == 0 ? gate.left : gate.right) = literal(f);
    });
    ids[n] = result.nodes.size();
    result.gates.push_back(ids[n]);
    result.nodes.push_back(gate);
  });
  aig.foreach_po([&](auto output) { result.outputs.push_back(literal(output)); });
  return result;
}
}
