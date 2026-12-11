#pragma once
#include <mockturtle/traits.hpp>
#include <mockturtle/utils/progress_bar.hpp>
#include <mockturtle/utils/stopwatch.hpp>
#include <mockturtle/views/depth_view.hpp>
#include <mockturtle/views/fanout_view.hpp>

#include <mockturtle/algorithms/dont_cares.hpp>
#include <mockturtle/algorithms/reconv_cut.hpp>
#include "mockturtle/stp_resub/stp_aig_resub_impl.hpp"
#include "mockturtle/stp_resub/stp_aig_resub_utils.hpp"
#include <cassert>
#include <cstdint>
#include <fmt/core.h>
#include <kitty/dynamic_truth_table.hpp>
#include <mockturtle/algorithms/resubstitution.hpp>
#include <mockturtle/networks/aig.hpp>

using namespace mockturtle; 

namespace stp_resub
{
template<typename Ntk> // Ntk 是fanout_view< depth_view<aig_network, unit_cost<aig_network>, false >, false >类型
void stp_aig_new_resubstitution( Ntk& ntk,
                                 stp_resubstitution_params const& stp_resub_ps,
                                 stp_resubstitution_stats* ptr_stp_resub_st = nullptr )
{
  using TT = kitty::dynamic_truth_table;

  stp_resubstitution_stats stp_resub_stats;
  stp_resub::stp_windows_based_resub_engine_stats stp_win_resub_engine_st;
  stp_collector_stats collector_st;

  stp_resub::stp_resubstitution_impl<Ntk,
                                     stp_windows_based_resub_engine<Ntk,
                                                                    TT,
                                                                    stp_resub::stp_aig_resyn_functor<Ntk,
                                                                                                     TT,
                                                                                                     stp_resub::stp_aig_resyn_decompose<Ntk>>>,
                                     stp_resub::stp_divisor_collector<Ntk, 
                                                                      mockturtle::detail::node_mffc_inside<Ntk>, 
                                                                      mockturtle::detail::reconvergence_driven_cut_impl<Ntk>
                                                                      >
                                    > p( ntk, stp_resub_ps, stp_resub_stats, stp_win_resub_engine_st, collector_st );
  p.run();
  if ( stp_resub_ps.verbose )
  {
    stp_resub_stats.report();
    collector_st.report();
    stp_win_resub_engine_st.report();
  }

  if ( ptr_stp_resub_st )
  {
    *ptr_stp_resub_st = stp_resub_stats;
  }
}

} // namespace stp_resub
