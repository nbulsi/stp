#pragma once
#include <stp/dep/idsd_run.hpp>
#include <cassert>
#include <iostream>
#include <kitty/dc_truth_table_with_constraint_2.hpp>
#include <kitty/operations.hpp>
#include <kitty/print.hpp>
#include <mockturtle/algorithms/cleanup.hpp>
#include <mockturtle/algorithms/node_resynthesis/xag_npn.hpp>
#include <mockturtle/networks/xag.hpp>
#include <mockturtle/utils/index_list/index_list.hpp>
#include <kitty/dynamic_truth_table.hpp>
#include <mockturtle/networks/aig.hpp>
#include <mockturtle/networks/klut.hpp>
#include <mockturtle/algorithms/node_resynthesis.hpp>   
#include <optional>
#include <vector>

#include <mockturtle/dont_care_decompose/simplify_tt_with_dc.hpp>
#include <mockturtle/dont_care_decompose/dont_care_decom_flow_detail.hpp>


namespace stp_resub
{ 

struct stp_aig_resyn_decompose_stats
{
    static constexpr uint32_t reserve{ 200u };
    bool use_xor{ true };
};

template<typename Ntk, class TT = kitty::dynamic_truth_table>
class stp_aig_resyn_decompose
{
public:
    using node = mockturtle::aig_network::node;
    using signal = mockturtle::aig_network::signal;
    stp_aig_resyn_decompose(stp_aig_resyn_decompose_stats& stp_resyn_decom_st)
        : _stp_resyn_decom_st(stp_resyn_decom_st)
    {
    }

public:
    std::optional<mockturtle::xag_index_list<true>> operator()(node const& root, kitty::dc_truth_table const& rely_func, uint64_t num_divs, uint32_t max_size, mockturtle::xag_npn_resynthesis<mockturtle::aig_network, mockturtle::xag_network, mockturtle::xag_npn_db_kind::aig_complete>& resyn_aig, stp::aig::IdsdStats* idsd, std::ostream* dependency_log)
    {
        mockturtle::aig_network sub_aig;
        // mockturtle::aig_network sub_aig1;
        // mockturtle::aig_network sub_aig2;
        // std::cout<<"rely_func = ";kitty::print_dc_table(rely_func);std::cout<<std::endl;

        // kitty::dynamic_truth_table rely_func1 = rely_func._self_tt;
        // kitty::dynamic_truth_table rely_func2 = rely_func._self_tt | rely_func._dc;

        if (num_divs == 0)
        {
            return std::nullopt;        
        }
        else if(num_divs <= 4)
        {   
            mockturtle::klut_network sub_klut;
            // mockturtle::klut_network sub_klut1;
            // mockturtle::klut_network sub_klut2;
            std::vector<mockturtle::klut_network::signal> children;
            // std::vector<mockturtle::klut_network::signal> children1;
            // std::vector<mockturtle::klut_network::signal> children2;
            for(auto i=0;i<num_divs;++i)
            {
                children.push_back(sub_klut.create_pi());
                // children1.push_back(sub_klut1.create_pi());
                // children2.push_back(sub_klut2.create_pi());
            }

            auto simple_rely_func = mockturtle::simplify_with_dc(rely_func);    
            //std::cout<<"!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!after simplify_with_dc, rely_func = ";kitty::print_binary(simple_rely_func);std::cout<<std::endl;
            //auto simple_rely_func = kitty::binary_and(rely_func._self_tt, ~rely_func._dc);

            sub_klut.create_po(sub_klut.create_node(children, simple_rely_func));
            // sub_klut1.create_po(sub_klut1.create_node(children1, rely_func1));
            // sub_klut2.create_po(sub_klut2.create_node(children2, rely_func2));
            // assert( sub_klut.num_gates() == 1 );
            // assert( sub_klut.num_pos() == 1 );
            // assert( sub_klut.num_pis() == num_divs );
            // assert( sub_klut.size() == num_divs + 3 );// num_divs + 2 + num_gates 

            
            sub_aig = mockturtle::node_resynthesis<mockturtle::aig_network>(sub_klut, resyn_aig);

            // sub_aig1 = mockturtle::node_resynthesis<mockturtle::aig_network>(sub_klut1, resyn_aig); 
            // sub_aig2 = mockturtle::node_resynthesis<mockturtle::aig_network>(sub_klut2, resyn_aig); 
        }
        else if (idsd)
        {
            ++idsd->attempted;
            std::string table(rely_func._self_tt.num_bits(), '0');
            for (size_t i = 0; i < table.size(); ++i)
            {
                const size_t bit = table.size() - 1 - i;
                if (kitty::get_bit(rely_func._dc, bit)) table[i] = 'x';
                else if (kitty::get_bit(rely_func._self_tt, bit)) table[i] = '1';
            }
            const auto result = stp::aig::decompose_idsd(std::move(table), num_divs);
            if (!result)
            {
                if (dependency_log) *dependency_log << "[idsd] root=" << root << " skipped\n";
                return std::nullopt;
            }
            if (dependency_log)
            {
                *dependency_log << "[idsd] root=" << root
                                << " LUT truth tables (ascending, first input is bit 0)\n";
                stp::aig::print_idsd_network(*dependency_log, *result, num_divs);
            }

            mockturtle::klut_network sub_klut;
            std::vector<mockturtle::klut_network::signal> signals{
                sub_klut.get_constant(false), sub_klut.get_constant(true)};
            for (size_t i = 0; i < num_divs; ++i) signals.push_back(sub_klut.create_pi());
            for (const auto& gate : result->gates)
            {
                std::vector<mockturtle::klut_network::signal> leaves;
                for (const auto input : gate.inputs) leaves.push_back(signals[input]);
                kitty::dynamic_truth_table truth(leaves.size());
                for (size_t i = 0; i < gate.truth.size(); ++i)
                    if (gate.truth[i] == '1') kitty::set_bit(truth, i);
                signals.push_back(sub_klut.create_node(leaves, truth));
            }
            sub_klut.create_po(signals[result->output]);
            sub_aig = mockturtle::node_resynthesis<mockturtle::aig_network>(sub_klut, resyn_aig);
            ++idsd->synthesized;
        }
        else 
        {
            //auto simple_rely_func = kitty::binary_and(rely_func._self_tt, ~rely_func._dc);
            mockturtle::klut_network sub_klut;
            // mockturtle::klut_network sub_klut1;
            // mockturtle::klut_network sub_klut2;

            std::vector<mockturtle::klut_network::signal> children;
            // std::vector<mockturtle::klut_network::signal> children1;
            // std::vector<mockturtle::klut_network::signal> children2;

            kitty::dynamic_truth_table remainder;
            mockturtle::dc_decomposition_flow_params dec_ps;
            // mockturtle::decomposition_flow_params dec_ps;
            dec_ps.allow_xor = false;
            dec_ps.allow_mux = false;
            dec_ps.allow_m3aj = false;
            dec_ps.allow_s = true;// If allow_s = true, the decomposition stops when the number of support <= 4
            dec_ps.allow_n = false;// If allow_n = true, stop decomposition when func is non-dsd
            for(auto i = 0; i < num_divs; ++ i)
            {
                children.push_back(sub_klut.create_pi());
                // children1.push_back(sub_klut1.create_pi());
                // children2.push_back(sub_klut2.create_pi());
            }
            
           // sub_klut.create_po( mockturtle::dsd_detail( sub_klut, rely_func, children, dec_ps ) );
            sub_klut.create_po( mockturtle::dc_dsd_detail( sub_klut, rely_func, children, dec_ps ) );
            // sub_klut1.create_po(mockturtle::dsd_detail(sub_klut1, rely_func1, children1, dec_ps));
            // sub_klut2.create_po(mockturtle::dsd_detail(sub_klut2, rely_func2, children2, dec_ps));

            // assert(sub_klut.num_pos() == 1);
            // assert(sub_klut.num_pis() == num_divs);

            sub_aig = mockturtle::node_resynthesis<mockturtle::aig_network>(sub_klut, resyn_aig);
            // sub_aig1 = mockturtle::node_resynthesis<mockturtle::aig_network>(sub_klut1, resyn_aig);    
            // sub_aig2 = mockturtle::node_resynthesis<mockturtle::aig_network>(sub_klut2, resyn_aig);    
        }

        // auto res_aig = sub_aig1.num_gates() < sub_aig2.num_gates() ? sub_aig1 : sub_aig2;
        // encode(_index_list, res_aig);
        
        encode(_index_list, sub_aig);

        // assert(_index_list.num_gates() == sub_aig.num_gates());
        // assert(_index_list.num_pis() == sub_aig.num_pis());
        // assert(_index_list.num_pos() == sub_aig.num_pos());

               

        if(_index_list.num_gates() > max_size)
        {
            return std::nullopt;
        }
        else
        {
            return _index_list;
        }
    }

public:
    stp_aig_resyn_decompose_stats _stp_resyn_decom_st;
    mockturtle::xag_index_list<true> _index_list;
};



}

