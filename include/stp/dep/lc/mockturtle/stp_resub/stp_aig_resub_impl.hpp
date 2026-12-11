#pragma once
#include <cstdint>
#include <cstdlib>
#include<iostream>
#include <mockturtle/traits.hpp>
#include <mockturtle/utils/progress_bar.hpp>
#include <mockturtle/utils/stopwatch.hpp>
#include <mockturtle/views/depth_view.hpp>
#include <mockturtle/views/fanout_view.hpp>

#include "mockturtle/stp_resub/stp_reduce_with_model_new.hpp"
#include "mockturtle/stp_resub/stp_aig_resub_utils.hpp"
#include "mockturtle/algorithms/detail/resub_utils.hpp"
#include "mockturtle/algorithms/resubstitution.hpp"
#include "mockturtle/algorithms/dont_cares.hpp"
#include "mockturtle/algorithms/reconv_cut.hpp"
#include "mockturtle/networks/events.hpp"
#include <kitty/dynamic_truth_table.hpp>
#include <kitty/print.hpp>
#include <memory>
#include <mockturtle/networks/aig.hpp>
#include <mockturtle/networks/events.hpp>
#include <optional>
#include <type_traits>
#include <vector>



namespace stp_resub 
{
struct stp_resubstitution_params
{
    uint32_t max_pis{ 8 };
    uint32_t max_divisors{ 150 };
    uint32_t window_size{ 12u };
    uint32_t max_inserts{ std::numeric_limits<uint32_t>::max() };

    uint32_t skip_fanout_limit_for_roots{ 1000 };
    uint32_t skip_fanout_limit_for_divisors{ 100 };
    
    bool use_dont_cares{ false };
    bool preserve_depth{ false };
    bool progress{ false };
    bool verbose{ false };
    stp::aig::IdsdStats* idsd{ nullptr };
    std::ostream* dependency_log{ nullptr };
};

struct stp_resubstitution_stats
{
    mockturtle::stopwatch<>::duration time_total{ 0 };
    mockturtle::stopwatch<>::duration time_collect_divs{ 0 };
    mockturtle::stopwatch<>::duration time_compute_rely_fn{ 0 };
    mockturtle::stopwatch<>::duration time_reduce_divs{ 0 };
    mockturtle::stopwatch<>::duration time_callback{ 0 };
    mockturtle::stopwatch<>::duration time_resub{ 0 };

    uint64_t num_total_divs{ 0 };
    uint64_t num_use_divs{ 0 };
    uint64_t initial_size{ 0 };
    uint64_t estimated_gain{ 0 };

    void report() const
    {
        fmt::print( "[i] <Top level>\n" );
        fmt::print( "[i]     ========  Stats  ========\n" );
        fmt::print( "[i]     #num_total_divs = {:8d}\n", num_total_divs );
        fmt::print( "[i]     #num_use_divs = {:8d}\n", num_use_divs );
        fmt::print( "[i]     est. gain = {:8d} ({:>5.2f}%)\n", estimated_gain, ( 100.0 * estimated_gain ) / initial_size );
        
        fmt::print( "[i]     ======== Runtime ========\n" );
        fmt::print( "[i]     total                  : {:>5.2f} secs\n", mockturtle::to_seconds( time_total ) );
        fmt::print( "[i]       DivCollector         : {:>5.2f} secs\n", mockturtle::to_seconds( time_collect_divs ) );
        fmt::print( "[i]       Reduce divs          : {:>5.2f} secs\n", mockturtle::to_seconds( time_reduce_divs ) );
        fmt::print( "[i]       Compute rely function: {:>5.2f} secs\n", mockturtle::to_seconds( time_compute_rely_fn ) );
        fmt::print( "[i]       Win_Resub_Engine     : {:>5.2f} secs\n", mockturtle::to_seconds( time_resub ) );
        fmt::print( "[i]       Callback             : {:>5.2f} secs\n", mockturtle::to_seconds( time_callback ) );
        fmt::print( "[i]     =========================\n\n" );
    }

};

struct stp_collector_stats
{
  /*! \brief Total number of leaves. */
  uint64_t num_total_leaves{ 0 };

  /*! \brief Accumulated runtime for cut computation. */
  mockturtle::stopwatch<>::duration time_cuts{ 0 };

  /*! \brief Accumulated runtime for mffc computation. */
  mockturtle::stopwatch<>::duration time_mffc{ 0 };

  /*! \brief Accumulated runtime for divisor computation. */
  mockturtle::stopwatch<>::duration time_divs{ 0 };

  void report() const
  {
    // clang-format off
    fmt::print( "[i] <DivCollector: default_divisor_collector>\n" );
    fmt::print( "[i]     #leaves = {:6d}\n", num_total_leaves );
    fmt::print( "[i]     ======== Runtime ========\n" );
    fmt::print( "[i]     reconv. cut : {:>5.2f} secs\n", mockturtle::to_seconds( time_cuts ) );
    fmt::print( "[i]     MFFC        : {:>5.2f} secs\n", mockturtle::to_seconds( time_mffc ) );
    fmt::print( "[i]     divs collect: {:>5.2f} secs\n", mockturtle::to_seconds( time_divs ) );
    fmt::print( "[i]     =========================\n\n" );
    // clang-format on
  }
};

template<class Ntk, class MffcMgr = mockturtle::detail::node_mffc_inside<Ntk>, class cut_comp = mockturtle::detail::reconvergence_driven_cut_impl<Ntk>>
class stp_divisor_collector
{
public:
  //using mffc_result_t = MffcRes;
  using node = typename Ntk::node;

  using cut_comp_parameters_type = typename cut_comp::parameters_type;
  using cut_comp_statistics_type = typename cut_comp::statistics_type;

public:
  explicit stp_divisor_collector( Ntk const& ntk, stp_resub::stp_resubstitution_params const& stp_resub_ps, stp_resub::stp_collector_stats& stp_collect_st )
      : _ntk( ntk ), _stp_resub_ps( stp_resub_ps ), _stp_collect_st( stp_collect_st ), _cuts( ntk, cut_comp_parameters_type{ stp_resub_ps.max_pis }, _cuts_st )
  {
  }

  bool run( node const& n, uint32_t& potential_gain )
  {
      /* skip nodes with many fanouts */
      if ( _ntk.fanout_size( n ) > _stp_resub_ps.skip_fanout_limit_for_roots )
      {
          return false;
      }

      /* compute a reconvergence-driven cut */
      _leaves = mockturtle::call_with_stopwatch( _stp_collect_st.time_cuts, [&]() 
      {
          return _cuts.run( { n } ).first;
      } );
      _stp_collect_st.num_total_leaves += _leaves.size();

      /* collect the MFFC */
      MffcMgr mffc_mgr( _ntk );
      potential_gain = mockturtle::call_with_stopwatch( _stp_collect_st.time_mffc, [&]() 
      {
          return mffc_mgr.run( n, _leaves, _mffc );
      } );

      /* collect the divisor nodes in the cut */
      bool div_comp_success = mockturtle::call_with_stopwatch( _stp_collect_st.time_divs, [&]() 
      {
          return collect_divisors( n );
      } );

      if ( !div_comp_success )
      {
          return false;
      }

      return true;
  }

private:
  void collect_divisors_rec( node const& n )
  {
      /* skip visited nodes */
      if ( _ntk.visited( n ) == _ntk.trav_id() )
      {// 一开始aig的trav_id()为0，在depth_view时，depth_view的构造函数中会将trav_id()加一，收集leaves时trav_id()加一，收集mffc时trav_id()加一，collect_divisors方法中调用collect_divisors_rec之前trav_id()加一
          return;//这将跳过leaves中的节点，因为leaves中的节点已经被添加到divs中了
      }
      _ntk.set_visited( n, _ntk.trav_id() );
      
      _ntk.foreach_fanin( n, [&]( const auto& f ) 
      {
          collect_divisors_rec( _ntk.get_node( f ) );
      } );

      /* collect the internal nodes */
      if ( _ntk.value( n ) == 0 && n != 0 ) /* ntk.fanout_size( n ) */
      {//这将跳过mffc中的节点因为collect_divisors方法中调研collect_divisors_rec之前已经将mffc中节点的value设置为1 
          _divs.emplace_back( n );
      }
  }

  bool collect_divisors( node const& root )
  {
      auto max_depth = std::numeric_limits<uint32_t>::max();
      if ( _stp_resub_ps.preserve_depth )
      {
          max_depth = _ntk.level( root );
      }
      /* add the leaves of the cuts to the divisors */
      _divs.clear();

      _ntk.incr_trav_id();
      for ( const auto& l : _leaves )
      {
          _divs.emplace_back( l );
          _ntk.set_visited( l, _ntk.trav_id() );// 为了在后续调用collect_divisors_rec时跳过已收集的节点
      }

      /* mark nodes in the MFFC */
      for ( const auto& t : _mffc )
      {
          _ntk.set_value( t, 1 );
      }

      /* collect the cone (without MFFC) */
      collect_divisors_rec( root );

      /* unmark the current MFFC */
      for ( const auto& t : _mffc )
      {
          _ntk.set_value( t, 0 );
      }

      /* check if the number of divisors is not exceeded */
      if ( _divs.size() + _mffc.size() - _leaves.size() > _stp_resub_ps.max_divisors - _stp_resub_ps.max_pis )
      {
          return false;
      }
      uint32_t limit = _stp_resub_ps.max_divisors - _stp_resub_ps.max_pis - _mffc.size() + _leaves.size();

      /* explore the fanouts, which are not in the MFFC */
      bool quit = false;
      for ( auto i = 0u; i < _divs.size(); ++i )
      {
          auto const d = _divs.at( i );

          if ( _ntk.fanout_size( d ) > _stp_resub_ps.skip_fanout_limit_for_divisors )
          {
              continue;
          }
          if ( _divs.size() >= limit )
          {
              break;
          }

          /* if the fanout has all fanins in the set, add it */
          _ntk.foreach_fanout( d, [&]( node const& p ) 
          {
              if ( _ntk.visited( p ) == _ntk.trav_id() || _ntk.level( p ) > max_depth )
              {
                  return true; /* next fanout */
              }

              bool all_fanins_visited = true;
              _ntk.foreach_fanin( p, [&]( const auto& g ) 
              {
                  if ( _ntk.visited( _ntk.get_node( g ) ) != _ntk.trav_id() )
                  {
                    all_fanins_visited = false;
                    return false; /* terminate fanin-loop */
                  }
                  return true; /* next fanin */
              } );

              if ( !all_fanins_visited )
                  return true; /* next fanout */

              bool has_root_as_child = false;
              _ntk.foreach_fanin( p, [&]( const auto& g ) 
              {
                  if ( _ntk.get_node( g ) == root )
                  {
                    has_root_as_child = true;
                    return false; /* terminate fanin-loop */
                  }
                  return true; /* next fanin */
              } );

              if ( has_root_as_child )
              {
                  return true; /* next fanout */
              }

              _divs.emplace_back( p );
              _ntk.set_visited( p, _ntk.trav_id() );

              /* quit computing divisors if there are too many of them */
              if ( _divs.size() >= limit )
              {
                  quit = true;
                  return false; /* terminate fanout-loop */
              }

              return true; /* next fanout */
          } );

          if ( quit )
          {
              break;
          }
      }

      /* note: different from the previous version, now we do not add MFFC nodes into divs */
      assert( root == _mffc.at( _mffc.size() - 1u ) );
      /* note: this assertion makes sure window_simulator does not go out of bounds */
      assert( _divs.size() + _mffc.size() - _leaves.size() <= _stp_resub_ps.max_divisors - _stp_resub_ps.max_pis );

      return true;
  }

private:
  Ntk const& _ntk;
  stp_resubstitution_params _stp_resub_ps;
  stp_collector_stats& _stp_collect_st;

  cut_comp _cuts;
  cut_comp_statistics_type _cuts_st;

public:
  std::vector<node> _leaves;
  std::vector<node> _divs;
  std::vector<node> _mffc;
};

template<class Func_Stats = stp_resub::stp_aig_resyn_functor_stats>
struct stp_windows_based_resub_engine_stats
{
    uint32_t num_resub{ 0 };
    mockturtle::stopwatch<>::duration time_sim{ 0 };
    mockturtle::stopwatch<>::duration time_dont_care{ 0 };
    mockturtle::stopwatch<>::duration time_resub{ 0 };
    Func_Stats functor_st;

    void report() const
    {
        fmt::print( "[i] <ResubEngine: window_based_resub_engine>\n" );
        fmt::print( "[i]     #resub = {:8d}\n", num_resub );
        fmt::print( "[i]     ======== Runtime ========\n" );
        fmt::print( "[i]     time_sim = {:8.2f} secs\n", mockturtle::to_seconds( time_sim ) );
        fmt::print( "[i]     time_dont_care = {:8.2f} secs\n", mockturtle::to_seconds( time_dont_care ) );
        fmt::print( "[i]     time_resub = {:8.2f} secs\n", mockturtle::to_seconds( time_resub ) );
        fmt::print( "[i]     ======== Details ========\n" );
        functor_st.report();
        fmt::print( "[i]     =========================\n\n" );
    }

};

template<class Ntk, class TT = kitty::dynamic_truth_table, class ResubFn = stp_resub::stp_aig_resyn_functor<Ntk, TT, stp_resub::stp_aig_resyn_decompose<Ntk>>>
class stp_windows_based_resub_engine
{
public:
    using node = typename Ntk::node;
    using signal = typename Ntk::signal;

    
    explicit stp_windows_based_resub_engine(Ntk& ntk, 
                                            stp_resubstitution_params const& stp_resub_ps,
                                            stp_windows_based_resub_engine_stats<>& stp_win_engine_st)
    :_ntk(ntk), _stp_resub_ps(stp_resub_ps), _stp_win_engine_st(stp_win_engine_st), _sim( ntk, stp_resub_ps.max_divisors, stp_resub_ps.max_pis)
    {
    }

    void init(){}
    void update(){}

    std::optional<signal> run(node const& n,
                                std::vector<node> const& leaves,
                                std::vector<node> const& divs,
                                std::vector<node> const& mffc,
                                uint32_t potential_gain,
                                uint32_t& last_gain,
                                mockturtle::xag_npn_resynthesis<mockturtle::aig_network, mockturtle::xag_network, mockturtle::xag_npn_db_kind::aig_complete>& resyn_aig)
    {
        mockturtle::call_with_stopwatch(_stp_win_engine_st.time_sim, [&]()
        {
            simulate(leaves, divs, mffc);
        });

        TT care = kitty::create<TT>(_stp_resub_ps.max_pis);
        TT r = _sim.get_tt(_sim.get_phase(n) ? !_ntk.make_signal(n) : _ntk.make_signal(n));
        mockturtle::call_with_stopwatch(_stp_win_engine_st.time_dont_care, [&]()
        {
            if(_stp_resub_ps.use_dont_cares)
            {
                care = ~mockturtle::satisfiability_dont_cares(_ntk, leaves, _stp_resub_ps.window_size);
                care = kitty::extend_to<8>(care);
                r = r & care;
            }
            else
            {
                care = ~care;
            }
        });

        std::vector<node> reduced_divs;
        // if(divs.size() == 17)
        // {
        //     assert(false && "divs.size() = 17");
        // }
        
        if(divs.size() > 16)
        {
            std::vector<TT> initial_ds;
            for(auto di : divs)
            {
                TT tt_di = _sim.get_tt(_sim.get_phase(di) ? !_ntk.make_signal(di) : _ntk.make_signal(di));
                initial_ds.push_back(tt_di);
            }    
            std::vector<int> reduced_indices = find_minimum_p_with_exp_prob_new(r, initial_ds);
            
            for(auto rii : reduced_indices)
            {
                reduced_divs.push_back(divs[rii]);
            }
        }

        if(divs.size() <= 16)
        {
            reduced_divs = divs;
        }

        ResubFn resub_fn(_ntk, _sim, reduced_divs, reduced_divs.size(), divs, _stp_win_engine_st.functor_st);
        std::optional<signal> res = mockturtle::call_with_stopwatch(_stp_win_engine_st.time_resub, [&]()
        {
            auto max_depth = std::numeric_limits<uint32_t>::max();
            if(_stp_resub_ps.preserve_depth)
            {
                max_depth = _ntk.level(n);
            } 
            return resub_fn(n, care, max_depth, _stp_resub_ps.max_pis, _stp_resub_ps.max_inserts, potential_gain, last_gain, resyn_aig, _stp_resub_ps.idsd, _stp_resub_ps.dependency_log);
        });
        if (res)
        {
            auto s=*res;
        }
        return res;
        
    }

private:
    void simulate(std::vector<node> const& leaves, std::vector<node> const& divs, std::vector<node> const& mffc)
    {
        _sim.resize();
        for(auto i = 0u; i < divs.size() + mffc.size(); ++i)
        {
            const auto d = i < divs.size() ? divs.at(i) : mffc.at(i - divs.size());
            if (d == 0) 
            {
                continue;
            }
            if (i < leaves.size())
            {
                _sim.assign(d, i + 1);
                continue;
            }
            _sim.assign(d, i-uint32_t(leaves.size()) + _stp_resub_ps.max_pis + 1);
            std::vector<TT> tts;
            _ntk.foreach_fanin(d, [&](const auto& s)
            {
                tts.emplace_back(_sim.get_tt(_ntk.make_signal( _ntk.get_node(s) ) ) );
            });

            TT tt = _ntk.compute( d, tts.begin(), tts.end() );
            _sim.set_tt(i-uint32_t(leaves.size()) + _stp_resub_ps.max_pis + 1, tt);
        }

        _sim.normalize(divs);
        _sim.normalize(mffc);
    }


private:
    Ntk& _ntk;
    stp_resubstitution_params const& _stp_resub_ps;
    stp_windows_based_resub_engine_stats<>& _stp_win_engine_st;

    mockturtle::detail::window_simulator<Ntk, TT> _sim; 

};

template<typename Ntk>
bool substitute_fn( Ntk& ntk, typename Ntk::node const& n, typename Ntk::signal const& g )
{
    //std::cout<<"\t\t\tcall substitute_fn for n,*g"<<std::endl;
    ntk.substitute_node( n, g );
    return true;
}


// 此时的Ntk类型是 mockturtle::fanout_view<mockturtle::depth_view< mockturtle::aig_network, mockturtle::unit_cost, false >, false >

template<class Ntk, class ResubEngine = stp_windows_based_resub_engine<Ntk,kitty::dynamic_truth_table>, class DivCollector = stp_resub::stp_divisor_collector<Ntk> >
class stp_resubstitution_impl
{
public:    
    using node = typename Ntk::node;
    using signal = typename Ntk::signal;
    using resub_callback_t = std::function<bool( Ntk&, node const&, signal const& )>;

    explicit stp_resubstitution_impl(Ntk& ntk,
                                    stp_resubstitution_params const& stp_resub_ps,
                                    stp_resubstitution_stats& st,
                                    stp_windows_based_resub_engine_stats<>& stp_win_engine_st,
                                    stp_resub::stp_collector_stats& collector_st)
    : _ntk(ntk), _stp_resub_ps(stp_resub_ps), _stp_resub_st(st), _stp_win_engine_st(stp_win_engine_st), _collector_st(collector_st)
    {
        _stp_resub_st.initial_size = ntk.num_gates();
        register_events();
    }

    ~stp_resubstitution_impl()
    {
        _ntk.events().release_add_event( _add_event );
        _ntk.events().release_modified_event( _modified_event );
        _ntk.events().release_delete_event( _delete_event );
    }

    void run( resub_callback_t const& callback = substitute_fn<Ntk> )
    {
        mockturtle::xag_npn_resynthesis<mockturtle::aig_network, mockturtle::xag_network, mockturtle::xag_npn_db_kind::aig_complete> resyn_aig;
        mockturtle::stopwatch t( _stp_resub_st.time_total );

        DivCollector collector( _ntk, _stp_resub_ps, _collector_st );
        ResubEngine stp_win_resub_engine( _ntk, _stp_resub_ps, _stp_win_engine_st );
        mockturtle::call_with_stopwatch( _stp_win_engine_st.time_resub, [&]() 
        {
            stp_win_resub_engine.init();
        } );

        mockturtle::progress_bar pbar{ _ntk.size(), "resub |{0}| node = {1:>4}   cand = {2:>4}   est. gain = {3:>5}", _stp_resub_ps.progress };

        auto const size = _ntk.num_gates();
        _ntk.foreach_gate(
            [&]( auto const& n, auto i )
            {
                // std::cout<<"n = "<<n<<", i = "<<i<<" size = "<<_ntk.num_gates()<<"#######################################################################"<<std::endl;
                if (i >= size)
                {
                    return false;
                }
                pbar(i, i, candidates, _stp_resub_st.estimated_gain);
                uint32_t potential_gain;
                const auto collector_success = mockturtle::call_with_stopwatch( _stp_resub_st.time_collect_divs, [&]() 
                {
                    return collector.run( n, potential_gain );
                } );

                if(!collector_success)
                {
                    return true;
                }

                last_gain = 0;
                _stp_resub_st.num_total_divs += collector._divs.size();
                assert( potential_gain == collector._mffc.size() );

                std::optional<signal> g = mockturtle::call_with_stopwatch(_stp_win_engine_st.time_resub, [&]()
                {
                    return stp_win_resub_engine.run( n, collector._leaves, collector._divs, collector._mffc, potential_gain, last_gain, resyn_aig);
                });

                if(!g)
                {
                    return true;
                }

                candidates ++;
                _stp_resub_st.estimated_gain += last_gain;

                bool updated = mockturtle::call_with_stopwatch( _stp_resub_st.time_callback, [&]()
                {
                    return callback( _ntk, n, *g );
                });

                if(updated)
                {
                    stp_win_resub_engine.update();
                }
                return true;
            }
        );
    }

private:
    void register_events()
    {
        auto const update_level_of_new_node = [&]( const auto& n ) 
        {
            _ntk.resize_levels();
            update_node_level( n );
        };

        auto const update_level_of_existing_node = [&]( node const& n, const auto& old_children ) 
        {
            (void)old_children;
            _ntk.resize_levels();
            update_node_level( n );
        };

        auto const update_level_of_deleted_node = [&]( const auto& n ) 
        {
            _ntk.set_level( n, -1 );
        };

        _add_event = _ntk.events().register_add_event( update_level_of_new_node );
        _modified_event = _ntk.events().register_modified_event( update_level_of_existing_node );
        _delete_event = _ntk.events().register_delete_event( update_level_of_deleted_node );
    }

    void update_node_level( node const& n, bool top_most = true )
    {
        uint32_t curr_level = _ntk.level( n );

        uint32_t max_level = 0;
        _ntk.foreach_fanin( n, 
                            [&]( const auto& f ) 
                            {
                                auto const p = _ntk.get_node( f );
                                auto const fanin_level = _ntk.level( p );
                                if ( fanin_level > max_level )
                                {
                                    max_level = fanin_level;
                                }
                            } );
        ++max_level;

        if ( curr_level != max_level )
        {
            _ntk.set_level( n, max_level );

            /* update only one more level */
            if ( top_most )
            {
                _ntk.foreach_fanout( n, [&]( const auto& p ) 
                                        {
                                            update_node_level( p, false );
                                        } );
            }
        }
    }


private:
    Ntk& _ntk;
    stp_resubstitution_params const& _stp_resub_ps;
    stp_resubstitution_stats& _stp_resub_st;
    stp_windows_based_resub_engine_stats<>& _stp_win_engine_st;
    stp_resub::stp_collector_stats& _collector_st;

    uint32_t candidates{0};
    uint32_t last_gain{0};

    std::shared_ptr<typename mockturtle::network_events<Ntk>::add_event_type> _add_event;
    std::shared_ptr<typename mockturtle::network_events<Ntk>::modified_event_type> _modified_event;
    std::shared_ptr<typename mockturtle::network_events<Ntk>::delete_event_type> _delete_event;

};

}
