// SPDX-License-Identifier: MIT
#include "aig_run.hpp"
#include <stp/aig/mockturtle_export.hpp>

#include <chrono>
#include <limits>
#include <mockturtle/algorithms/aig_resub.hpp>
#include <mockturtle/algorithms/cleanup.hpp>
#include <mockturtle/networks/aig.hpp>
#include <mockturtle/stp_resub/stp_aig_resubstitution.hpp>
#include <mockturtle/views/depth_view.hpp>
#include <mockturtle/views/fanout_view.hpp>

namespace stp::aig
{
namespace
{
using namespace mockturtle;
using Clock = std::chrono::steady_clock;

aig_network import_aig(const Network &source)
{
  aig_network aig;
  std::vector<aig_network::signal> signals(source.nodes.size());
  signals[0] = aig.get_constant(false);
  for (auto id : source.inputs) signals[id] = aig.create_pi();

  auto import = [&](Literal literal) { return signals[node(literal)] ^ (literal & 1u); };
  for (auto id : aiger_gate_order(source))
  {
    const auto &gate = source.nodes[id];
    // Match the author's AIGER reader, which inserts gates in file order.
    signals[id] = aig.create_and(import(gate.left), import(gate.right));
  }
  for (auto output : source.outputs) aig.create_po(import(output));
  return aig;
}

aig_network run_mockturtle(aig_network aig, bool until_convergence, std::ostream &log)
{
  // mock_iter_resub.cpp and aig_resubstitution.cpp
  std::chrono::duration<double> elapsed{};
  uint32_t before, iteration = 0;
  do
  {
    before = aig.num_gates();
    resubstitution_params params;
    resubstitution_stats stats;
    params.max_pis = 8u;
    params.max_inserts = std::numeric_limits<uint32_t>::max();
    params.progress = false;
    params.use_dont_cares = true;
    depth_view depth{aig};
    fanout_view fanout{depth};
    const auto start = Clock::now();
    aig_resubstitution2(fanout, params, &stats);
    elapsed += Clock::now() - start;
    aig = cleanup_dangling(aig);
    log << "[mockturtle " << ++iteration << "] AND " << before << " -> " << aig.num_gates() << '\n';
  } while (until_convergence && aig.num_gates() < before);
  log << "Mockturtle AND=" << aig.num_gates() << " depth=" << depth_view{aig}.depth()
      << " algorithm time = " << elapsed.count() << "s\n";
  return aig;
}
} // namespace

Network run_paper_resub(const Network &network, PaperExperiment experiment, bool idsd, std::ostream &log)
{
  auto aig = import_aig(network);
  log << "Input AND=" << aig.num_gates() << '\n';
  if (experiment == PaperExperiment::experiment_one)
    run_mockturtle(import_aig(network), false, log);
  if (experiment == PaperExperiment::experiment_two)
    aig = import_aig(export_aig(run_mockturtle(std::move(aig), true, log)));

  // stp_aig_resubstitution.cpp and stp_resub_after_mock_iter.cpp
  stp_resub::stp_resubstitution_params params;
  stp_resub::stp_resubstitution_stats stats;
  params.use_dont_cares = false;
  params.max_pis = 8;
  params.max_divisors = 150;
  IdsdStats idsd_stats;
  params.idsd = idsd ? &idsd_stats : nullptr;
  // params.dependency_log = &log;
  // log << "[STP iter 1] dependency tables (11...1 -> 00...0, x = don't care)\n";
  log << (idsd ? "[i] STP decomposition: IDSD (>4 inputs)\n"
               : "[i] STP decomposition: paper don't-care decomposition\n");
  depth_view<aig_network, unit_cost<aig_network>> depth{aig};
  fanout_view fanout{depth};
  const auto start = Clock::now();
  stp_resub::stp_aig_new_resubstitution(fanout, params, &stats);
  const std::chrono::duration<double> elapsed = Clock::now() - start;
  aig = cleanup_dangling(aig);
  log << "STP AND=" << aig.num_gates() << " depth=" << depth_view{aig}.depth()
      << " algorithm time = " << elapsed.count() << "s\n";
  if (idsd)
    log << "[i] IDSD: attempted=" << idsd_stats.attempted
        << " synthesized=" << idsd_stats.synthesized
        << " skipped=" << idsd_stats.attempted - idsd_stats.synthesized << '\n';
  auto result = export_aig(aig);
  result.footer = network.footer;
  return result;
}
} // namespace stp::aig
