#pragma once
#include "aig_dependency.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <kitty/bit_operations.hpp>
#include <kitty/print.hpp>
#include <kitty/properties.hpp>
#include <kitty/dynamic_truth_table.hpp>
#include <mockturtle/algorithms/aig_resub.hpp>
#include <mockturtle/algorithms/resyn_engines/xag_resyn.hpp>
#include <mockturtle/stp_resub/stp_aig_resyn_decompose.hpp>
#include <mockturtle/stp_resub/stp_aig_resub_impl.hpp>
#include <mockturtle/networks/aig.hpp>
#include <mockturtle/utils/index_list/index_list.hpp>
#include <mockturtle/utils/node_map.hpp>
#include <mockturtle/algorithms/detail/resub_utils.hpp>
#include <mockturtle/utils/stopwatch.hpp>
#include <optional>
#include <map>
#include <chrono>
#include <iomanip>
#include <vector>

#include <mockturtle/stp_resub/stp_reduce_with_model.hpp>

// #define PROFILE_RELY_FN

namespace stp_resub
{
struct RelyFnProfiler {
#ifdef PROFILE_RELY_FN
    // Key: ds.size()
    // Value: <Conventional Time, New Method Time> (Seconds)
    static inline std::map<size_t, std::pair<double, double>> time_stats;
    static inline std::map<size_t, size_t> counts;

    static void reset() {
        time_stats.clear();
        counts.clear();
    }

    static void record(size_t size, double t1, double t2) {
        time_stats[size].first += t1;
        time_stats[size].second += t2;
        counts[size]++;
    }

    static void print(std::string benchmark_name) {
        std::cout << "\n[Profiler] Rely Function Stats for " << benchmark_name << ":\n";
        std::cout << "--------------------------------------------------------------------------\n";
        std::cout << "| DS Size | Count |   old Time(s)  |   new Time(s)  |   improvement(%)    |\n";
        std::cout << "|---------|-------|----------------|----------------|---------------------|\n";

        double total_old = 0.0;
        double total_new = 0.0;
        size_t total_count = 0;

        for (auto const& [size, time] : time_stats) {
            size_t n = counts[size];
            double t_old = time.first;
            double t_new = time.second;

            total_old += t_old;
            total_new += t_new;
            total_count += n;

            double improvement = (t_old > 1e-12) ? ((t_new - t_old) / t_old * 100.0) : 0.0;

            std::cout << "| " << std::setw(7) << size << " | "
                    << std::setw(5) << n << " | "
                    << std::setw(14) << std::fixed << std::setprecision(6) << t_old << " | "
                    << std::setw(14) << t_new << " | "
                    << std::setw(18) << std::setprecision(2) << improvement << "% |\n";
        }

        std::cout << "|---------|-------|----------------|----------------|---------------------|\n";

        double total_improvement =
            (total_old > 1e-12) ? ((total_new - total_old) / total_old * 100.0) : 0.0;

        // Total 行
        std::cout << "| " << std::setw(7) << "Total" << " | "
                << std::setw(5) << total_count << " | "
                << std::setw(14) << std::fixed << std::setprecision(6) << total_old << " | "
                << std::setw(14) << total_new << " | "
                << std::setw(18) << std::setprecision(2) << total_improvement << "% |\n";

        std::cout << "---------------------------------------------------------------------------\n\n";
    }

#else
    // 当宏关闭时，这些函数为空，编译器会将其优化掉
    static void reset() {}
    static void record(size_t, double, double) {}
    static void print(std::string) {}
#endif
};


struct stp_aig_resyn_functor_stats
{
    mockturtle::stopwatch<>::duration time_compute_function{0};
    uint32_t num_success{0};
    uint32_t num_fail{0};
    void report() const
    {
        fmt::print( "[i]     <ResubFn: aig_resyn_functor>\n" );
        fmt::print( "[i]         #solution = {:6d}\n", num_success );
        fmt::print( "[i]         #invoke   = {:6d}\n", num_success + num_fail );
        fmt::print( "[i]         engine time: {:>5.2f} secs\n", mockturtle::to_seconds( time_compute_function ) );
    }
};

template<typename Ntk, class TT = kitty::dynamic_truth_table, class ResynDecom = stp_resub::stp_aig_resyn_decompose<Ntk>>
struct  stp_aig_resyn_functor
{
public:
    using node = mockturtle::aig_network::node;
    using signal = mockturtle::aig_network::signal;

public:
    explicit stp_aig_resyn_functor(Ntk& ntk, mockturtle::detail::window_simulator<Ntk, TT> const& sim, std::vector<node> const& divs, uint32_t num_divs,std::vector<node> const& ori_divs, stp_aig_resyn_functor_stats& stp_aig_resyn_fn_st)
        : _ntk(ntk), _sim(sim), _tts(ntk), _divs(divs), _ori_divs(ori_divs), _stp_aig_resyn_fn_st(stp_aig_resyn_fn_st)
    {
        assert(divs.size() == num_divs);
        _div_signals.reserve(divs.size());
    }

    std::optional<signal> operator()(node const& root, TT care, uint32_t required, uint8_t max_pis, uint32_t max_inserts, uint32_t potential_gain, uint32_t& real_gain, mockturtle::xag_npn_resynthesis<mockturtle::aig_network, mockturtle::xag_network, mockturtle::xag_npn_db_kind::aig_complete>& resyn_aig, stp::aig::IdsdStats* idsd, std::ostream* dependency_log)
    {
        (void)required;
        TT target = _sim.get_tt(_sim.get_phase(root) ? !_ntk.make_signal(root) : _ntk.make_signal(root));
        target = target & care;
        if (kitty::count_ones(target) == 0)
        {
            std::vector<signal> ori_div_signals;
            ori_div_signals.reserve(_ori_divs.size());
            for(auto const& d : _ori_divs)
            {
                ori_div_signals.emplace_back(_sim.get_phase(d) ? !_ntk.make_signal(d) : _ntk.make_signal(d));
            }
            mockturtle::xag_index_list<true> index_list;
            index_list.clear();
            index_list.add_inputs( _ori_divs.size() );
            index_list.add_output(0);

            ++_stp_aig_resyn_fn_st.num_success;
            signal ret;
            real_gain = potential_gain - (index_list).num_gates();
            insert(_ntk, ori_div_signals.begin(), ori_div_signals.end(), index_list, [&](signal const& s){ret = s;});
            return ret;         
        }
        if(kitty::count_zeros(target) == 0)
        {
            std::vector<signal> ori_div_signals;
            ori_div_signals.reserve(_ori_divs.size());
            for(auto const& d : _ori_divs)
            {
                ori_div_signals.emplace_back(_sim.get_phase(d) ? !_ntk.make_signal(d) : _ntk.make_signal(d));
            }
            mockturtle::xag_index_list<true> index_list;
            index_list.clear();
            index_list.add_inputs( _ori_divs.size() );
            index_list.add_output(1);

            ++_stp_aig_resyn_fn_st.num_success;
            signal ret;
            real_gain = potential_gain - (index_list).num_gates();
            insert(_ntk, ori_div_signals.begin(), ori_div_signals.end(), index_list, [&](signal const& s){ret = s;});
            return ret;
        }
        
        if(_divs.size() == 0)
        {
            return std::nullopt;
        }

        std::vector<TT> ds;
        for(auto const& d : _divs)
        {
            _div_signals.emplace_back(_ntk.make_signal(d));
            _tts[d] = _sim.get_tt(_sim.get_phase(d) ? !_ntk.make_signal(d) : _ntk.make_signal(d));
            ds.push_back(_tts[d]);
        }
        std::reverse(ds.begin(), ds.end());

        // bool bcheck = kitty::is_covered_with_divisors(target, ds);
        // assert( bcheck == 1 );

        const auto [rely_func, bits] = paper_dependency(ds, target);
        if (dependency_log)
        {
            *dependency_log << "[dep] root=" << root << " divisors=";
            const char* separator = "";
            for (auto it = _divs.rbegin(); it != _divs.rend(); ++it)
            {
                *dependency_log << separator << *it;
                separator = ",";
            }
            *dependency_log << " h=" << bits << '\n';
        }

        // return std::nullopt;

        stp_resub::stp_aig_resyn_decompose_stats stp_resyn_decom_st;
        stp_resyn_decom_st.use_xor = false;
        ResynDecom decom(stp_resyn_decom_st);

        std::optional<mockturtle::xag_index_list<true>> res = mockturtle::call_with_stopwatch(_stp_aig_resyn_fn_st.time_compute_function, [&]()
        {
            return decom(root, rely_func, _divs.size(), std::min(potential_gain-1, max_inserts), resyn_aig, idsd, dependency_log);
        });

        if(res == std::nullopt)
        {
            return std::nullopt;
        }
        
        ++_stp_aig_resyn_fn_st.num_success;
        signal ret;
        real_gain = potential_gain - (*res).num_gates();
        insert(_ntk, _div_signals.begin(), _div_signals.end(), *res, [&](signal const& s){ret = s;});
        return ret;
    }

private:
    Ntk& _ntk;
    mockturtle::detail::window_simulator<Ntk, TT> _sim;
    mockturtle::unordered_node_map<TT, Ntk> _tts;
    std::vector<node> const& _divs;
    std::vector<node> const& _ori_divs;
    std::vector<signal> _div_signals;
    stp_aig_resyn_functor_stats& _stp_aig_resyn_fn_st;


};

}