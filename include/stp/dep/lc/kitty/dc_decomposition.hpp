#pragma once
#include <cstdint>
#include <iostream>
#include <kitty/dc_truth_table_with_constraint_2.hpp>
#include <kitty/print.hpp>
#include <kitty/dc_tt_operations_2.hpp>
#include "kitty/verdict_dc_tt_equal_and_implies2.hpp"
#include "kitty/constructors.hpp"
#include "kitty/operations.hpp"

namespace kitty
{
enum class dc_top_decomposition
{
  none,
  and_,
  or_,
  lt_,
  le_,
  xor_
};

enum class dc_bottom_decomposition
{
  none,
  and_,
  or_,
  lt_,
  le_,
  xor_
};

inline dc_top_decomposition dc_is_top_decomposable( dc_truth_table& tt, uint32_t var_index, dc_truth_table* func = nullptr, bool allow_xor = true )
{
  //std::cout<<"==================================================进入dc_is_top_decomposable函数=================================================="<<std::endl;
  auto var = tt.construct();
  create_nth_var( var._self_tt, var_index );
  auto not_var = ~var;
  // std::cout<<"initial tt = ";kitty::print_dc_table(tt);std::cout<<", var = ";kitty::print_dc_table(var);std::cout<<", not_var = ";kitty::print_dc_table(not_var);std::cout<<std::endl;
  if ( verdict_implies_op( tt, var ) )
  {
    //std::cout<<"verdict_implies_op( tt , var ) = true, now tt = ";kitty::print_dc_table(tt);std::cout<<", var = ";kitty::print_dc_table(var);std::cout<<std::endl;
    if ( func )
    {
      *func = dc_cofactor1( tt, var_index );
    }
    //std::cout<<"*func = dc_cofactor1( tt, var_index ) = ";kitty::print_dc_table(*func);std::cout<<std::endl;
    //std::cout<<"return dc_top_decomposition::and_"<<std::endl;
    //std::cout<<"==================================================结束dc_is_top_decomposable函数=================================================="<<std::endl;
    return dc_top_decomposition::and_;
  }
  
  else if ( verdict_implies_op( var, tt ) )
  {
    //std::cout<<"verdict_implies_op( var , tt ) = true, now tt = ";kitty::print_dc_table(tt);std::cout<<", var = ";kitty::print_dc_table(var);std::cout<<std::endl;
    if ( func )
    {
      *func = dc_cofactor0( tt, var_index );
    }
    //std::cout<<"*func = dc_cofactor0( tt, var_index ) = ";kitty::print_dc_table(*func);std::cout<<std::endl;
    //std::cout<<"return dc_top_decomposition::or_"<<std::endl;
    //std::cout<<"==================================================结束dc_is_top_decomposable函数=================================================="<<std::endl;
    return dc_top_decomposition::or_;
  }
  
  else if ( verdict_implies_op( tt, not_var ) )
  {
    //std::cout<<"verdict_implies_op( tt , not_var ) = true, now tt = ";kitty::print_dc_table(tt);std::cout<<", not_var = ";kitty::print_dc_table(not_var);std::cout<<std::endl;
    if ( func )
    {
      *func = dc_cofactor0( tt, var_index );
    }
    //std::cout<<"*func = dc_cofactor0( tt, var_index ) = ";kitty::print_dc_table(*func);std::cout<<std::endl;
    //std::cout<<"return dc_top_decomposition::lt_"<<std::endl;
    //std::cout<<"==================================================结束dc_is_top_decomposable函数=================================================="<<std::endl;
    return dc_top_decomposition::lt_;
  }
  
  else if ( verdict_implies_op( not_var, tt ) )
  {
    // std::cout<<"verdict_implies_op( not_var , tt ) = true, now tt = ";kitty::print_dc_table(tt);std::cout<<", not_var = ";kitty::print_dc_table(not_var);std::cout<<std::endl;
    if ( func )
    {
      *func = dc_cofactor1( tt, var_index );
    }
    // std::cout<<"*func = dc_cofactor1( tt, var_index ) = ";kitty::print_dc_table(*func);std::cout<<std::endl;
    // std::cout<<"return dc_top_decomposition::le_"<<std::endl;
    // std::cout<<"==================================================结束dc_is_top_decomposable函数=================================================="<<std::endl;
    return dc_top_decomposition::le_;
  }
    
  /*
  if ( allow_xor )
  {
    std::cout<<"allow_xor = true, try top decompose by xor, now tt = ";kitty::print_dc_table(tt);std::cout<<", var_index = "<<var_index<<std::endl;
    auto co0 = dc_cofactor0( tt, var_index );
    std::cout<<"tt 对变量"<<var_index<<" 求负余子式：co0 = dc_cofactor0( tt  = ";kitty::print_dc_table(tt);std::cout<<", var_index = "<<var_index<<") = ";kitty::print_dc_table(co0);std::cout<<std::endl;
    auto co1 = dc_cofactor1( tt, var_index );
    std::cout<<"tt 对变量"<<var_index<<" 求正余子式：co1 = dc_cofactor1( tt  = ";kitty::print_dc_table(tt);std::cout<<", var_index = "<<var_index<<") = ";kitty::print_dc_table(co1);std::cout<<std::endl;
    auto not_co1 = ~co1;
    std::cout<<"co1 取反：not_co1 = ~co1 = ";kitty::print_dc_table(not_co1);std::cout<<std::endl;

    if ( verdict_implies_op(co0, not_co1) )
    {
      std::cout<<"const_verdict_implies_op( co0 , not_co1 ) = true, now co0 = ";kitty::print_dc_table(co0);std::cout<<", not_co1 = ";kitty::print_dc_table(not_co1);std::cout<<std::endl;
      if ( func )
      {
        *func = co0;
      }
      std::cout<<"*func = co0 = ";kitty::print_dc_table(*func);std::cout<<std::endl;
      std::cout<<"return dc_top_decomposition::xor_"<<std::endl;
      std::cout<<"==================================================结束dc_is_top_decomposable函数=================================================="<<std::endl;
      return dc_top_decomposition::xor_;
    }
  }
    */
  //std::cout<<"==================================================结束dc_is_top_decomposable函数=================================================="<<std::endl;
  return dc_top_decomposition::none;
}


inline dc_bottom_decomposition is_bottom_decomposable( dc_truth_table& tt, uint32_t var_index1, uint32_t var_index2, dc_truth_table* func = nullptr, bool allow_xor = true )
{
  // std::cout<<"==================================================进入dc_bottom_decomposition函数=================================================="<<std::endl;
  // std::cout<<"initial tt = ";kitty::print_dc_table(tt);std::cout<<", var_index1 = "<<var_index1<<", var_index2 = "<<var_index2<<std::endl;
  auto tt0 = dc_cofactor0( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求负余子式：tt0 = dc_cofactor0( tt  = ";kitty::print_dc_table(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_dc_table(tt0);std::cout<<std::endl;
  auto tt1 = dc_cofactor1( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求正余子式：tt1 = dc_cofactor1( tt  = ";kitty::print_dc_table(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_dc_table(tt1);std::cout<<std::endl;

  auto tt00 = dc_cofactor0( tt0, var_index2 );
  // std::cout<<"tt0 对变量"<<var_index2<<" 求负余子式：tt00 = dc_cofactor0( tt0  = ";kitty::print_dc_table(tt0);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_dc_table(tt00);std::cout<<std::endl;
  auto tt01 = dc_cofactor1( tt0, var_index2 );
  // std::cout<<"tt0 对变量"<<var_index2<<" 求正余子式：tt01 = dc_cofactor1( tt0  = ";kitty::print_dc_table(tt0);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_dc_table(tt01);std::cout<<std::endl;
  auto tt10 = dc_cofactor0( tt1, var_index2 );
  // std::cout<<"tt1 对变量"<<var_index2<<" 求负余子式：tt10 = dc_cofactor0( tt1  = ";kitty::print_dc_table(tt1);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_dc_table(tt10);std::cout<<std::endl;
  auto tt11 = dc_cofactor1( tt1, var_index2 );
  // std::cout<<"tt1 对变量"<<var_index2<<" 求正余子式：tt11 = dc_cofactor1( tt1  = ";kitty::print_dc_table(tt1);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_dc_table(tt11);std::cout<<std::endl;

  // std::cout<<"调用eq01 = verdict_equals_op( tt00 = ";kitty::print_dc_table(tt00);std::cout<<", tt01 = ";kitty::print_dc_table(tt01);std::cout<<")来对比两者是否相等"<<std::endl;
  const auto eq01 = verdict_equals_op( tt00, tt01 );
  // std::cout<<"eq01 = "<<eq01<<"now tt00 = ";kitty::print_dc_table(tt00);std::cout<<", tt01 = ";kitty::print_dc_table(tt01);std::cout<<std::endl;

  // std::cout<<"调用eq02 = verdict_equals_op( tt00 = ";kitty::print_dc_table(tt00);std::cout<<", tt10 = ";kitty::print_dc_table(tt10);std::cout<<")来对比两者是否相等"<<std::endl;
  const auto eq02 = verdict_equals_op( tt00, tt10 );
  // std::cout<<"eq02 = "<<eq02<<"now tt00 = ";kitty::print_dc_table(tt00);std::cout<<", tt10 = ";kitty::print_dc_table(tt10);std::cout<<std::endl;

  // std::cout<<"调用eq03 = verdict_equals_op( tt00 = ";kitty::print_dc_table(tt00);std::cout<<", tt11 = ";kitty::print_dc_table(tt11);std::cout<<")来对比两者是否相等"<<std::endl;
  const auto eq03 = verdict_equals_op( tt00, tt11 );
  // std::cout<<"eq03 = "<<eq03<<"now tt00 = ";kitty::print_dc_table(tt00);std::cout<<", tt11 = ";kitty::print_dc_table(tt11);std::cout<<std::endl;
  
  // std::cout<<"调用eq12 = verdict_equals_op( tt01 = ";kitty::print_dc_table(tt01);std::cout<<", tt10 = ";kitty::print_dc_table(tt10);std::cout<<")来对比两者是否相等"<<std::endl;
  const auto eq12 = verdict_equals_op( tt01, tt10 );
  // std::cout<<"eq12 = "<<eq12<<"now tt01 = ";kitty::print_dc_table(tt01);std::cout<<", tt10 = ";kitty::print_dc_table(tt10);std::cout<<std::endl;
  
  // std::cout<<"调用eq13 = verdict_equals_op( tt01 = ";kitty::print_dc_table(tt01);std::cout<<", tt11 = ";kitty::print_dc_table(tt11);std::cout<<")来对比两者是否相等"<<std::endl;
  const auto eq13 = verdict_equals_op( tt01, tt11 );
  // std::cout<<"eq13 = "<<eq13<<"now tt01 = ";kitty::print_dc_table(tt01);std::cout<<", tt11 = ";kitty::print_dc_table(tt11);std::cout<<std::endl;
  
  // std::cout<<"调用eq23 = verdict_equals_op( tt10 = ";kitty::print_dc_table(tt10);std::cout<<", tt11 = ";kitty::print_dc_table(tt11);std::cout<<")来对比两者是否相等"<<std::endl;
  const auto eq23 = verdict_equals_op( tt10, tt11 );
  // std::cout<<"eq23 = "<<eq23<<"now tt10 = ";kitty::print_dc_table(tt10);std::cout<<", tt11 = ";kitty::print_dc_table(tt11);std::cout<<std::endl;
  

  const auto num_pairs =
      static_cast<uint32_t>( eq01 ) +
      static_cast<uint32_t>( eq02 ) +
      static_cast<uint32_t>( eq03 ) +
      static_cast<uint32_t>( eq12 ) +
      static_cast<uint32_t>( eq13 ) +
      static_cast<uint32_t>( eq23 );
  // std::cout<<"num_pairs = eq01 + eq02 + eq03 + eq12 + eq13 + eq23 = "<<num_pairs<<std::endl;

  if ( num_pairs != 2u && num_pairs != 3 )
  {
    // std::cout<<"num_pairs != 2u && num_pairs != 3, return dc_bottom_decomposition::none"<<std::endl;
    // std::cout<<"==================================================结束dc_bottom_decomposition函数=================================================="<<std::endl;
    return dc_bottom_decomposition::none;
  }

  if ( !eq01 && !eq02 && !eq03 ) // 00 is different
  {
    if ( func )
    {
      *func = dc_mux_var( var_index1, tt11, tt00 );
    }
    // std::cout<<"eq01 = 0, eq02 = 0, eq03 = 0, *func = dc_mux_var( var_index1, tt11, tt00 ) = dc_mux_var( var_index1 = "<<var_index1<<", tt11 = ";kitty::print_dc_table(tt11);std::cout<<", tt00 = ";kitty::print_dc_table(tt00);std::cout<<") = ";kitty::print_dc_table(*func);std::cout<<", return dc_bottom_decomposition::or_"<<std::endl;
    // std::cout<<"==================================================结束dc_bottom_decomposition函数=================================================="<<std::endl;
    return dc_bottom_decomposition::or_;
  }
  else if ( !eq01 && !eq12 && !eq13 ) // 01 is different
  {
    if ( func )
    {
      *func = dc_mux_var( var_index1, tt01, tt10 );
    }
    // std::cout<<"eq01 = 0, eq12 = 0, eq13 = 0, *func = dc_mux_var( var_index1, tt01, tt10 ) = dc_mux_var( var_index1 = "<<var_index1<<", tt01 = ";kitty::print_dc_table(tt01);std::cout<<", tt10 = ";kitty::print_dc_table(tt10);std::cout<<") = ";kitty::print_dc_table(*func);std::cout<<", return dc_bottom_decomposition::lt_"<<std::endl;
    // std::cout<<"==================================================结束dc_bottom_decomposition函数=================================================="<<std::endl;
    return dc_bottom_decomposition::lt_;
  }
  else if ( !eq02 && !eq12 && !eq23 ) // 10 is different
  {
    if ( func )
    {
      *func = dc_mux_var( var_index1, tt01, tt10 );
    }
    // std::cout<<"eq02 = 0, eq12 = 0, eq23 = 0, *func = dc_mux_var( var_index1, tt01, tt10 ) = dc_mux_var( var_index1 = "<<var_index1<<", tt01 = ";kitty::print_dc_table(tt01);std::cout<<", tt10 = ";kitty::print_dc_table(tt10);std::cout<<") = ";kitty::print_dc_table(*func);std::cout<<", return dc_bottom_decomposition::le_"<<std::endl;
    // std::cout<<"==================================================结束dc_bottom_decomposition函数=================================================="<<std::endl;
    return dc_bottom_decomposition::le_;
  }
  else if ( !eq03 && !eq13 && !eq23 ) // 11 is different
  {
    if ( func )
    {
      *func = dc_mux_var( var_index1, tt11, tt00 );
    }
    // std::cout<<"eq03 = 0, eq13 = 0, eq23 = 0, *func = dc_mux_var( var_index1, tt11, tt00 ) = dc_mux_var( var_index1 = "<<var_index1<<", tt11 = ";kitty::print_dc_table(tt11);std::cout<<", tt00 = ";kitty::print_dc_table(tt00);std::cout<<") = ";kitty::print_dc_table(*func);std::cout<<", return dc_bottom_decomposition::and_"<<std::endl;
    // std::cout<<"==================================================结束dc_bottom_decomposition函数=================================================="<<std::endl;
    return dc_bottom_decomposition::and_;
  }
  else if ( allow_xor ) // XOR
  {
    if ( func )
    {
      *func = dc_mux_var( var_index1, tt01, tt00 );
    }
    // std::cout<<"allow_xor = true, *func = dc_mux_var( var_index1 = "<<var_index1<<", tt01 = ";kitty::print_dc_table(tt01);std::cout<<", tt00 = ";kitty::print_dc_table(tt00);std::cout<<" ) = ";kitty::print_dc_table(*func);std::cout<<std::endl;

    // std::cout<<"==================================================结束dc_bottom_decomposition函数=================================================="<<std::endl;
    return dc_bottom_decomposition::xor_;
  }

  // std::cout<<"return dc_bottom_decomposition::none"<<std::endl;
  // std::cout<<"==================================================结束dc_bottom_decomposition函数=================================================="<<std::endl;
  return dc_bottom_decomposition::none;
}

inline bool dc_bottom_xor_decomposition( const dc_truth_table& tt, uint32_t var_index1, uint32_t var_index2, dc_truth_table* func = nullptr )
{
  // std::cout<<"==================================================进入dc_bottom_xor_decomposition函数=================================================="<<std::endl;
  // std::cout<<"initial tt = ";kitty::print_dc_table(tt);std::cout<<", var_index1 = "<<var_index1<<", var_index2 = "<<var_index2<<std::endl;
  auto co0_var1 = dc_cofactor0( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求负余子式：co0_var1 = ";kitty::print_dc_table(co0_var1);std::cout<<std::endl;
  auto co1_var1 = dc_cofactor1( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求正余子式：co1_var1 = ";kitty::print_dc_table(co1_var1);std::cout<<std::endl;
  auto dif_var1 = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( co0_var1, co1_var1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求布尔微分：dif_var1 = ";kitty::print_dc_table(dif_var1);std::cout<<std::endl;
  
  auto co0_var2 = dc_cofactor0( tt, var_index2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求负余子式：co0_var2 = ";kitty::print_dc_table(co0_var2);std::cout<<std::endl;
  auto co1_var2 = dc_cofactor1( tt, var_index2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求正余子式：co1_var2 = ";kitty::print_dc_table(co1_var2);std::cout<<std::endl;
  auto dif_var2 = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( co0_var2, co1_var2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求布尔微分：dif_var2 = ";kitty::print_dc_table(dif_var2);std::cout<<std::endl;

  auto co11 = dc_cofactor1( dc_cofactor1( tt, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求正余子式后再对变量"<<var_index2<<"求正余子式：co11 = ";kitty::print_dc_table(co11);std::cout<<std::endl;
  auto co00 = dc_cofactor0( dc_cofactor0( tt, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式：co00 = ";kitty::print_dc_table(co00);std::cout<<std::endl;
  auto co01 = dc_cofactor1( dc_cofactor0( tt, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求正余子式：co01 = ";kitty::print_dc_table(co01);std::cout<<std::endl;
  auto co10 = dc_cofactor0( dc_cofactor1( tt, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求正余子式后再对变量"<<var_index2<<"求负余子式：co10 = ";kitty::print_dc_table(co10);std::cout<<std::endl;

  // std::cout<<"调用verdict_equals_op( dif_var1 = ";kitty::print_dc_table(dif_var1);std::cout<<", dif_var2 = ";kitty::print_dc_table(dif_var2);std::cout<<")来对比两者是否相等"<<std::endl;
  if ( kitty::verdict_equals_op( dif_var1, dif_var2 ) )
  {
    // std::cout<<"dif_var1 =";kitty::print_dc_table(dif_var1);std::cout<<", dif_var2 =";kitty::print_dc_table(dif_var2);std::cout<<", 两者相等"<<std::endl;
    if ( func )
    {
      kitty::dc_truth_table tt_1( dif_var1._self_tt.num_vars() );
      *func = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( kitty::dc_mux_var( var_index1, dif_var1, tt_1 ), co00 );
    }
    // std::cout<<"*func = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( kitty::dc_mux_var( var_index1, dif_var1, tt_1 ), co00 ) = ";kitty::print_dc_table(*func);std::cout<<std::endl;
    // std::cout<<"return true"<<std::endl;
    // std::cout<<"==================================================结束dc_bottom_xor_decomposition函数=================================================="<<std::endl;  
    return true;
  }

  // std::cout<<"dif_var1 =";kitty::print_dc_table(dif_var1);std::cout<<", dif_var2 =";kitty::print_dc_table(dif_var2);std::cout<<", 两者不相等"<<std::endl;
  // std::cout<<"return false"<<std::endl;
  // std::cout<<"==================================================结束dc_bottom_xor_decomposition函数=================================================="<<std::endl;
  return false;
}

inline bool dc_bottom_mux_decomposition( const dc_truth_table& tt, uint32_t sel, uint32_t var_index1, uint32_t var_index2, dc_truth_table* func = nullptr )
{
  // std::cout<<"==================================================进入dc_bottom_mux_decomposition函数=================================================="<<std::endl;
  // std::cout<<"initial tt = ";kitty::print_dc_table(tt);std::cout<<", sel = "<<sel<<", var_index1 = "<<var_index1<<", var_index2 = "<<var_index2<<std::endl;
  
  auto co0_var1 = dc_cofactor0( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求负余子式：co0_var1 = ";kitty::print_dc_table(co0_var1);std::cout<<std::endl;
  auto co1_var1 = dc_cofactor1( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求正余子式：co1_var1 = ";kitty::print_dc_table(co1_var1);std::cout<<std::endl;
  
  auto dif_var1 = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( co0_var1, co1_var1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求布尔微分：dif_var1 = ";kitty::print_dc_table(dif_var1);std::cout<<std::endl;

  auto co0_var2 = dc_cofactor0( tt, var_index2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求负余子式：co0_var2 = ";kitty::print_dc_table(co0_var2);std::cout<<std::endl;
  auto co1_var2 = dc_cofactor1( tt, var_index2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求正余子式：co1_var2 = ";kitty::print_dc_table(co1_var2);std::cout<<std::endl;
  
  auto dif_var2 = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( co0_var2, co1_var2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求布尔微分：dif_var2 = ";kitty::print_dc_table(dif_var2);std::cout<<std::endl;



  auto dif1_co0_var2 = dc_cofactor0( dif_var1, var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式：dif1_co0_var2 = ";kitty::print_dc_table(dif1_co0_var2);std::cout<<std::endl;
  auto dif1_co1_var2 = dc_cofactor1( dif_var1, var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求正余子式：dif1_co1_var2 = ";kitty::print_dc_table(dif1_co1_var2);std::cout<<std::endl;
  auto dif1_dif2 = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dif1_co0_var2, dif1_co1_var2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求布尔微分：dif1_dif2 = ";kitty::print_dc_table(dif1_dif2);std::cout<<std::endl;

  auto co1_dif1_sel = dc_cofactor1( dif_var1, sel );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<sel<<"求正余子式：co1_dif1_sel = ";kitty::print_dc_table(co1_dif1_sel);std::cout<<std::endl;
  auto co0_dif2_sel = dc_cofactor0( dif_var2, sel );
  // std::cout<<"tt 对变量"<<var_index2<<"求布尔微分后再对变量"<<sel<<"求负余子式：co0_dif2_sel = ";kitty::print_dc_table(co0_dif2_sel);std::cout<<std::endl;

  auto co0_var1_var2 = dc_cofactor0( dc_cofactor0( tt, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式：co0_var1_var2 = ";kitty::print_dc_table(co0_var1_var2);std::cout<<std::endl;
  auto co1_var1_var2 = dc_cofactor1( dc_cofactor1( tt, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求正余子式后再对变量"<<var_index2<<"求负正余子式：co1_var1_var2 = ";kitty::print_dc_table(co1_var1_var2);std::cout<<std::endl;

  auto dif0_sel = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dc_cofactor0( co0_var1_var2, sel ), dc_cofactor1( co0_var1_var2, sel ) );
  // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式后对变量"<<sel<<"求布尔微分：dif0_sel = ";kitty::print_dc_table(dif0_sel);std::cout<<std::endl;
  auto dif1_sel = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dc_cofactor0( co1_var1_var2, sel ), dc_cofactor1( co1_var1_var2, sel ) );
  // std::cout<<"tt 对变量"<<var_index1<<"求正余子式后再对变量"<<var_index2<<"求负正余子式后对变量"<<sel<<"求布尔微分：dif1_sel = ";kitty::print_dc_table(dif1_sel);std::cout<<std::endl;

  auto co0_dif1_sel = dc_cofactor0( dif_var1, sel );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<sel<<"求负余子式：co0_dif1_sel = ";kitty::print_dc_table(co0_dif1_sel);std::cout<<std::endl;

  // std::cout<<"调用verdict_equals_op( dif_var1 = ";kitty::print_dc_table(dif_var1);std::cout<<", dif_var2 = ";kitty::print_dc_table(dif_var2);std::cout<<")来对比两者是否相等"<<std::endl;
  if ( kitty::verdict_equals_op( dif_var1, dif_var2 ) )
  {
    // std::cout<<"dif_var1 =";kitty::print_dc_table(dif_var1);std::cout<<", dif_var2 =";kitty::print_dc_table(dif_var2);std::cout<<", 两者相等"<<std::endl;
    // std::cout<<"return false "<<std::endl;
    // std::cout<<"==================================================结束dc_bottom_mux_decomposition函数=================================================="<<std::endl;
    return false;
  }

  // std::cout<<"调用verdict_all_0_op( dif1_dif2 = ";kitty::print_dc_table(dif1_dif2);std::cout<<") && verdict_all_0_op( co1_dif1_sel = ";kitty::print_dc_table(co1_dif1_sel);std::cout<<") && verdict_all_0_op( co0_dif2_sel = ";kitty::print_dc_table(co0_dif2_sel);std::cout<<") && verdict_all_0_op( dif0_sel = ";kitty::print_dc_table(dif0_sel);std::cout<<") && verdict_all_0_op( dif1_sel = ";kitty::print_dc_table(dif1_sel);std::cout<<")来来判断它们是否都为全0"<<std::endl;
  if ( kitty::verdict_all_0_op( dif1_dif2 ) && kitty::verdict_all_0_op( co1_dif1_sel ) && kitty::verdict_all_0_op( co0_dif2_sel ) && kitty::verdict_all_0_op( dif0_sel ) && kitty::verdict_all_0_op( dif1_sel ) )
  {
    // std::cout<<"dif1_dif2 =";kitty::print_dc_table(dif1_dif2);std::cout<<", co1_dif1_sel =";kitty::print_dc_table(co1_dif1_sel);std::cout<<", co0_dif2_sel =";kitty::print_dc_table(co0_dif2_sel);std::cout<<", dif0_sel =";kitty::print_dc_table(dif0_sel);std::cout<<", dif1_sel =";kitty::print_dc_table(dif1_sel);std::cout<<", 它们都为全0"<<std::endl;
    if ( func )
    {
      auto co0_dif1_sel = dc_cofactor0( dif_var1, sel );
      // std::cout<<"tt对变量"<<var_index1<<"求布尔微分后再对变量"<<sel<<"求负余子式：co0_dif1_sel = ";kitty::print_dc_table(co0_dif1_sel);std::cout<<std::endl;
      kitty::dc_truth_table tt_1( co0_dif1_sel.num_vars() );
      *func = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dc_mux_var( sel, co0_dif1_sel, tt_1 ), co0_var1_var2 );
      // std::cout<<"*func = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dc_mux_var( sel, co0_dif1_sel, tt_1 ), co0_var1_var2 ) = ";kitty::print_dc_table(*func);std::cout<<std::endl;
    }
    // std::cout<<"return true"<<std::endl;
    // std::cout<<"==================================================结束dc_bottom_mux_decomposition函数=================================================="<<std::endl;
    return true;
  }
  // std::cout<<"return false"<<std::endl;
  // std::cout<<"==================================================结束dc_bottom_mux_decomposition函数=================================================="<<std::endl;
  return false;
}


inline int dc_maj_bottom_decomposition( const dc_truth_table& tt, uint32_t var_index1, uint32_t var_index2, uint32_t var_index3, dc_truth_table* func = nullptr )
{
  // std::cout<<"==================================================进入dc_maj_bottom_decomposition函数=================================================="<<std::endl;
  // std::cout<<"initial tt = ";kitty::print_dc_table(tt);std::cout<<", var_index1 = "<<var_index1<<", var_index2 = "<<var_index2<<", var_index3 = "<<var_index3<<std::endl;
  auto co0_var1 = dc_cofactor0( tt, var_index1 );
  auto co1_var1 = dc_cofactor1( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求负余子式：co0_var1 = ";kitty::print_dc_table(co0_var1);std::cout<<std::endl;
  // std::cout<<"tt 对变量"<<var_index1<<" 求正余子式：co1_var1 = ";kitty::print_dc_table(co1_var1);std::cout<<std::endl;
  auto dif_var1 = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( co0_var1, co1_var1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求布尔微分：dif_var1 = ";kitty::print_dc_table(dif_var1);std::cout<<std::endl;

  auto co0_var2 = dc_cofactor0( tt, var_index2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求负余子式：co0_var2 = ";kitty::print_dc_table(co0_var2);std::cout<<std::endl;
  auto co1_var2 = dc_cofactor1( tt, var_index2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求正余子式：co1_var2 = ";kitty::print_dc_table(co1_var2);std::cout<<std::endl;
  auto dif_var2 = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( co0_var2, co1_var2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求布尔微分：dif_var2 = ";kitty::print_dc_table(dif_var2);std::cout<<std::endl;

  auto co0_var3 = dc_cofactor0( tt, var_index3 );
  // std::cout<<"tt 对变量"<<var_index3<<" 求负余子式：co0_var3 = ";kitty::print_dc_table(co0_var3);std::cout<<std::endl;
  auto co1_var3 = dc_cofactor1( tt, var_index3 );
  // std::cout<<"tt 对变量"<<var_index3<<" 求正余子式：co1_var3 = ";kitty::print_dc_table(co1_var3);std::cout<<std::endl;
  auto dif_var3 = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( co0_var3, co1_var3 );
  // std::cout<<"tt 对变量"<<var_index3<<" 求布尔微分：dif_var3 = ";kitty::print_dc_table(dif_var3);std::cout<<std::endl;

  auto dif1_co0 = dc_cofactor0( dc_cofactor0( dif_var1, var_index2 ), var_index3 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式后再对变量"<<var_index3<<"求负余子式：dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<std::endl;
  auto dif2_co0 = dc_cofactor0( dc_cofactor0( dif_var2, var_index1 ), var_index3 );
  // std::cout<<"tt 对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index3<<"求负余子式：dif2_co0 = ";kitty::print_dc_table(dif2_co0);std::cout<<std::endl;
  auto dif3_co0 = dc_cofactor0( dc_cofactor0( dif_var3, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index3<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式：dif3_co0 = ";kitty::print_dc_table(dif3_co0);std::cout<<std::endl;

  // std::cout<<"调用isconst01 = verdict_all_0_op( dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<")来判断是否为全0"<<std::endl;
  auto isconst01 = verdict_all_0_op( dif1_co0 );
  // std::cout<<"isconst01 = "<<isconst01<<"为全0， now, dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<std::endl;

  // std::cout<<"调用isconst02 = verdict_all_0_op( dif2_co0 = ";kitty::print_dc_table(dif2_co0);std::cout<<")来判断是否为全0"<<std::endl;
  auto isconst02 = verdict_all_0_op( dif2_co0 );
  // std::cout<<"isconst02 = "<<isconst02<<"为全0， now, dif2_co0 = ";kitty::print_dc_table(dif2_co0);std::cout<<std::endl;

  // std::cout<<"调用isconst03 = verdict_all_0_op( dif3_co0 = ";kitty::print_dc_table(dif3_co0);std::cout<<")来判断是否为全0"<<std::endl;
  auto isconst03 = verdict_all_0_op( dif3_co0 );
  // std::cout<<"isconst03 = "<<isconst03<<"为全0， now, dif3_co0 = ";kitty::print_dc_table(dif3_co0);std::cout<<std::endl;

  auto num_pairs =
      static_cast<uint32_t>( isconst01 ) +
      static_cast<uint32_t>( isconst02 ) +
      static_cast<uint32_t>( isconst03 );
  // std::cout<<"num_pairs = isconst01 + isconst02 + isconst03 = "<<static_cast<uint32_t>( isconst01 )<<" + "<<static_cast<uint32_t>( isconst02 )<<" + "<<static_cast<uint32_t>( isconst03 )<<" = "<<num_pairs<<std::endl;


  // std::cout<<"调用verdict_equals_op( dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<", dif2_co0 = ";kitty::print_dc_table(dif2_co0);std::cout<<")来判断两者是否相等"<<std::endl;
  auto eq12 = verdict_equals_op( dif1_co0, dif2_co0 );
  // std::cout<<"eq12 = "<<eq12<<", now, dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<", dif2_co0 = ";kitty::print_dc_table(dif2_co0);std::cout<<std::endl;
  
  // std::cout<<"调用verdict_equals_op( dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<", dif3_co0 = ";kitty::print_dc_table(dif3_co0);std::cout<<")来判断两者是否相等"<<std::endl;
  auto eq13 = verdict_equals_op( dif1_co0, dif3_co0 );
  // std::cout<<"eq13 = "<<eq13<<", now, dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<", dif3_co0 = ";kitty::print_dc_table(dif3_co0);std::cout<<std::endl;
  
  // std::cout<<"调用verdict_equals_op( dif2_co0 = ";kitty::print_dc_table(dif2_co0);std::cout<<", dif3_co0 = ";kitty::print_dc_table(dif3_co0);std::cout<<")来判断两者是否相等"<<std::endl;
  auto eq23 = verdict_equals_op( dif2_co0, dif3_co0 );
  // std::cout<<"eq23 = "<<eq23<<", now, dif2_co0 = ";kitty::print_dc_table(dif2_co0);std::cout<<", dif3_co0 = ";kitty::print_dc_table(dif3_co0);std::cout<<std::endl;

  auto co0_var2_dif1 = dc_cofactor0( dif_var1, var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式：co0_var2_dif1 = ";kitty::print_dc_table(co0_var2_dif1);std::cout<<std::endl;
  auto co1_var2_dif1 = dc_cofactor1( dif_var1, var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求正余子式：co1_var2_dif1 = ";kitty::print_dc_table(co1_var2_dif1);std::cout<<std::endl;
  auto dif_var1_var2 = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( co0_var2_dif1, co1_var2_dif1 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求布尔微分：dif_var1_var2 = ";kitty::print_dc_table(dif_var1_var2);std::cout<<std::endl;

  auto co0_var3_dif1 = dc_cofactor0( dif_var1, var_index3 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index3<<"求负余子式：co0_var3_dif1 = ";kitty::print_dc_table(co0_var3_dif1);std::cout<<std::endl;
  auto co1_var3_dif1 = dc_cofactor1( dif_var1, var_index3 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index3<<"求正余子式：co1_var3_dif1 = ";kitty::print_dc_table(co1_var3_dif1);std::cout<<std::endl;
  auto dif_var1_var3 = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( co0_var3_dif1, co1_var3_dif1 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index3<<"求布尔微分：dif_var1_var3 = ";kitty::print_dc_table(dif_var1_var3);std::cout<<std::endl;

  auto co0_var3_dif2 = dc_cofactor0( dif_var2, var_index3 );
  // std::cout<<"tt 对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index3<<"求负余子式：co0_var3_dif2 = ";kitty::print_dc_table(co0_var3_dif2);std::cout<<std::endl;
  auto co1_var3_dif2 = dc_cofactor1( dif_var2, var_index3 );
  // std::cout<<"tt 对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index3<<"求正余子式：co1_var3_dif2 = ";kitty::print_dc_table(co1_var3_dif2);std::cout<<std::endl;
  auto dif_var2_var3 = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( co0_var3_dif2, co1_var3_dif2 );
  // std::cout<<"tt 对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index3<<"求布尔微分：dif_var2_var3 = ";kitty::print_dc_table(dif_var2_var3);std::cout<<std::endl;

  // condition 1:
  // std::cout<<"调用verdict_equals_op( dif_var1_var2 = ";kitty::print_dc_table(dif_var1_var2);std::cout<<", dif_var1_var3 = ";kitty::print_dc_table(dif_var1_var3);std::cout<<")来判断两者是否相等"<<std::endl;
  // std::cout<<"调用verdict_equals_op( dif_var1_var2 = ";kitty::print_dc_table(dif_var1_var2);std::cout<<", dif_var2_var3 = ";kitty::print_dc_table(dif_var2_var3);std::cout<<")来判断两者是否相等"<<std::endl;
  // std::cout<<"调用verdict_all_1_op( dif_var1_var2 = ";kitty::print_dc_table(dif_var1_var2);std::cout<<")来判断dif_var1_var2是否为全1"<<std::endl;
  if ( verdict_equals_op( dif_var1_var2, dif_var1_var3 ) && verdict_equals_op( dif_var1_var2, dif_var2_var3 ) && ( verdict_all_1_op(dif_var1_var2 ) ) )
  {
    // std::cout<<"以上三个判断全部为, now dif_var1_var2 = ";kitty::print_dc_table(dif_var1_var2);std::cout<<", dif_var1_var3 = ";kitty::print_dc_table(dif_var1_var3);std::cout<<", dif_var2_var3 = ";kitty::print_dc_table(dif_var2_var3);std::cout<<std::endl;
    // std::cout<<"调用verdict_all_0_op( dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<")来判断是否为全0"<<std::endl;
    // std::cout<<"调用verdict_all_0_op( dif2_co0 = ";kitty::print_dc_table(dif2_co0);std::cout<<")来判断是否为全0"<<std::endl;
    // std::cout<<"调用verdict_all_0_op( dif3_co0 = ";kitty::print_dc_table(dif3_co0);std::cout<<")来判断是否为全0"<<std::endl;
    if ( verdict_all_0_op( dif1_co0 ) && verdict_all_0_op( dif2_co0 ) && verdict_all_0_op( dif3_co0 ) )
    {
      // std::cout<<"以上三个判断全部为true， now, dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<", dif2_co0 = ";kitty::print_dc_table(dif2_co0);std::cout<<", dif3_co0 = ";kitty::print_dc_table(dif3_co0);std::cout<<std::endl;
      auto co0_var1_co0_var2 = dc_cofactor0( dc_cofactor0( tt, var_index1 ), var_index2 );
      // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式：co0_var1_co0_var2 = ";kitty::print_dc_table(co0_var1_co0_var2);std::cout<<std::endl;
      auto co0_var2_co1_var3_dif1 = dc_cofactor1( dc_cofactor0( dif_var1, var_index2 ), var_index3 );
      // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式后再对变量"<<var_index3<<"求正余子式：co0_var2_co1_var3_dif1 = ";kitty::print_dc_table(co0_var2_co1_var3_dif1);std::cout<<std::endl;
      kitty::dc_truth_table tt_1( co0_var2_co1_var3_dif1._self_tt.num_vars() );
      if ( func )
      {
        *func = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dc_mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 );
        // std::cout<<"*func = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dc_mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 ) = ";kitty::print_dc_table(*func);std::cout<<std::endl;
      }
      // std::cout<<"返回0"<<std::endl;
      // std::cout<<"==================================================结束dc_bottom_mux_decomposition函数=================================================="<<std::endl;
      return 0;
    }
    // std::cout<<"调用verdict_all_1_op( dif2_co0 = ";kitty::print_dc_table(dif2_co0);std::cout<<")来判断dif2_co0是否为全1"<<std::endl;
    if ( eq23 && isconst01 && ( verdict_all_1_op( dif2_co0 ) ) )
    {
      // std::cout<<"dif2_co0为全1 且 eq23为true 且 isconst01为true， now, dif2_co0 = ";kitty::print_dc_table(dif2_co0);std::cout<<", eq23 = "<<eq23<<", isconst01 = "<<isconst01<<std::endl;
      auto co0_var1_co0_var2 = dc_cofactor0( dc_cofactor0( tt, var_index2 ), var_index3 );
      // std::cout<<"tt 对变量"<<var_index2<<"求负余子式后再对变量"<<var_index3<<"求负余子式：co0_var1_co0_var2 = ";kitty::print_dc_table(co0_var1_co0_var2);std::cout<<std::endl;
      auto co0_var2_co1_var3_dif1 = dc_cofactor0( dc_cofactor1( dif_var1, var_index3 ), var_index2 );
      // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index3<<"求正余子式后再对变量"<<var_index2<<"求负余子式：co0_var2_co1_var3_dif1 = ";kitty::print_dc_table(co0_var2_co1_var3_dif1);std::cout<<std::endl;
      kitty::dc_truth_table tt_1( co0_var2_co1_var3_dif1.num_vars() );
      if ( func )
      {
        *func = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dc_mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 );
        // std::cout<<"*func = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dc_mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 ) = ";kitty::print_dc_table(*func);std::cout<<std::endl;
      }
      // std::cout<<"返回1"<<std::endl;
      // std::cout<<"==================================================结束dc_bottom_mux_decomposition函数=================================================="<<std::endl;
      return 1;
    }  
    // std::cout<<"调用verdict_all_0_op( dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<")来判断dif1_co0是否为全1"<<std::endl;
    if ( eq13 && isconst02 && ( verdict_all_1_op( dif1_co0 ) ) )
    {
      // std::cout<<"dif1_co0为全1 且 eq13为true 且 isconst02为true， now, dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<", eq13 = "<<eq13<<", isconst02 = "<<isconst02<<std::endl;
      auto co0_var1_co0_var2 = dc_cofactor0( dc_cofactor0( tt, var_index1 ), var_index3 );
      // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index3<<"求负余子式：co0_var1_co0_var2 = ";kitty::print_dc_table(co0_var1_co0_var2);std::cout<<std::endl;
      auto co0_var2_co1_var3_dif1 = dc_cofactor0( dc_cofactor1( dif_var2, var_index1 ), var_index3 );
      // std::cout<<"tt 对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index1<<"求正余子式后再对变量"<<var_index3<<"求负余子式：co0_var2_co1_var3_dif1 = ";kitty::print_dc_table(co0_var2_co1_var3_dif1);std::cout<<std::endl;
      kitty::dc_truth_table tt_1( co0_var2_co1_var3_dif1._self_tt.num_vars() );
      if ( func )
      {
        *func = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dc_mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 );
        // std::cout<<"*func = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dc_mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 ) = ";kitty::print_dc_table(*func);std::cout<<std::endl;
      }
      // std::cout<<"返回2"<<std::endl;
      // std::cout<<"==================================================结束dc_bottom_mux_decomposition函数=================================================="<<std::endl;
      return 2;
    }
    // std::cout<<"调用verdict_all_0_op( dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<")来判断dif1_co0是否为全1"<<std::endl;
    if ( eq12 && isconst03 && ( verdict_all_1_op( dif1_co0 ) ) )
    {
      // std::cout<<"dif1_co0为全1 且 eq12为true 且 isconst03为true， now, dif1_co0 = ";kitty::print_dc_table(dif1_co0);std::cout<<", eq12 = "<<eq12<<", isconst03 = "<<isconst03<<std::endl;
      auto co0_var1_co0_var2 = dc_cofactor0( dc_cofactor0( tt, var_index1 ), var_index2 );
      // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式：co0_var1_co0_var2 = ";kitty::print_dc_table(co0_var1_co0_var2);std::cout<<std::endl;
      auto co0_var2_co1_var3_dif1 = dc_cofactor0( dc_cofactor1( dif_var3, var_index1 ), var_index2 );
      // std::cout<<"tt 对变量"<<var_index3<<"求布尔微分后再对变量"<<var_index1<<"求正余子式后再对变量"<<var_index3<<"求负余子式：co0_var2_co1_var3_dif1 = ";kitty::print_dc_table(co0_var2_co1_var3_dif1);std::cout<<std::endl;
      kitty::dc_truth_table tt_1( co0_var2_co1_var3_dif1.num_vars() );
      if ( func )
      {
        *func = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dc_mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 );
        // std::cout<<"*func = kitty::dc_tt_binary_operation<kitty::xor_op, kitty::dc_xor_op>( dc_mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 ) = ";kitty::print_dc_table(*func);std::cout<<std::endl;
      }
      // std::cout<<"返回3"<<std::endl;
      // std::cout<<"==================================================结束dc_bottom_mux_decomposition函数=================================================="<<std::endl;
      return 3;
    }
  }
  // std::cout<<"返回return -1"<<std::endl;
  // std::cout<<"==================================================结束dc_bottom_mux_decomposition函数=================================================="<<std::endl;
  return -1;
}

inline bool dc_top_mux_decomposition( const dc_truth_table& tt, uint32_t var_index1, dc_truth_table* func_co0 = nullptr, dc_truth_table* func_co1 = nullptr )
{
  // std::cout<<"======================================================================开始dc_top_mux_decomposition函数======================================================================"<<std::endl;
  bool has_decomp = true;
  auto co0_var1 = dc_cofactor0( tt, var_index1 );
  auto co1_var1 = dc_cofactor1( tt, var_index1 );
  // std::cout<<"调用co0_var1 = dc_cofactor0( tt, var_index1 ), now co0_var1 = ";kitty::print_dc_table(co0_var1);std::cout<<std::endl;
  // std::cout<<"调用co1_var1 = dc_cofactor1( tt, var_index1 ), now co1_var1 = ";kitty::print_dc_table(co1_var1);std::cout<<std::endl;
  std::vector<uint8_t> support_co0;
  std::vector<uint8_t> support_co1;
  // std::cout<<"创建std::vector<uint8_t> support_co0和support_co1"<<std::endl;
  

  for ( auto s_sd = 0u; s_sd < co0_var1.num_vars(); ++s_sd )
  {
    // std::cout<<"遍历co0_var1的变量: s_sd = "<<static_cast<int>(s_sd)<<std::endl;
    if ( kitty::dc_has_var( co0_var1, s_sd ) )
    {
      support_co0.push_back( s_sd );
      // std::cout<<"dc_has_var( co0_var1, s_sd = "<<static_cast<int>(s_sd)<<" ) = true, 将s_sd = "<<static_cast<int>(s_sd)<<"添加到support_co0中, now support_co0 = {";for(auto s : support_co0){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    }
    // else
    // {
    //   std::cout<<"dc_has_var( co0_var1, s_sd = "<<static_cast<int>(s_sd)<<" ) = false, s_sd = "<<static_cast<int>(s_sd)<<"不在co0_var1中, 不添加到support_co0中"<<std::endl;
    // }
  }
  for ( auto s_sd = 0u; s_sd < co1_var1.num_vars(); ++s_sd )
  {
    // std::cout<<"遍历co1_var1的变量: s_sd = "<<static_cast<int>(s_sd)<<std::endl;
    if ( kitty::dc_has_var( co1_var1, s_sd ) )
    {
      support_co1.push_back( s_sd );
      // std::cout<<"dc_has_var( co1_var1, s_sd = "<<static_cast<int>(s_sd)<<" ) = true, 将s_sd = "<<static_cast<int>(s_sd)<<"添加到support_co1中, now support_co1 = {";for(auto s : support_co1){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    }
    // else
    // {
    //   std::cout<<"dc_has_var( co1_var1, s_sd = "<<static_cast<int>(s_sd)<<" ) = false, s_sd = "<<static_cast<int>(s_sd)<<"不在co1_var1中, 不添加到support_co1中"<<std::endl;
    // }
  }

  for ( auto i = 0u; i < support_co0.size(); ++i )
  {
    // std::cout<<"遍历support_co0的变量: i = "<<static_cast<int>(i)<<std::endl;
    if ( has_decomp == false )
    {
      // std::cout<<"has_decomp = false, 退出循环"<<std::endl;
      break;
    }
    for ( auto j = 0u; j < support_co1.size(); ++j )
    {
      // std::cout<<"遍历support_co1的变量: j = "<<static_cast<int>(j)<<std::endl;
      if ( support_co0[i] == support_co1[j] )
      {
        has_decomp = false;
        // std::cout<<"support_co0[i = "<<static_cast<int>(i)<<"] = "<<static_cast<int>(support_co0[i])<<" == support_co1[j = "<<static_cast<int>(j)<<"] = "<<static_cast<int>(support_co1[j])<<", has_decomp = false, 退出循环"<<std::endl;
        break;
      }
    }
  }
  if ( has_decomp )
  {
    // std::cout<<"has_decomp = true, 继续执行"<<std::endl;
    if ( func_co0 )
    {
      *func_co0 = co0_var1;
      // std::cout<<"调用*func_co0 = co0_var1, now *func_co0 = ";kitty::print_dc_table(*func_co0);std::cout<<std::endl;
    }
    if ( func_co1 )
    {
      *func_co1 = co1_var1;
      // std::cout<<"调用*func_co1 = co1_var1, now *func_co1 = ";kitty::print_dc_table(*func_co1);std::cout<<std::endl;
    }
    return true;
  }
  // std::cout<<"has_decomp = false, 返回false"<<std::endl;
  // std::cout<<"==================================================结束dc_top_mux_decomposition函数=================================================="<<std::endl;
  return false;
}

inline bool dc_maj_top_decomposition( const dc_truth_table& tt, uint32_t var_index, dc_truth_table* func_co0 = nullptr, dc_truth_table* func_co1 = nullptr )
{
  // std::cout<<"======================================================================开始dc_maj_top_decomposition函数======================================================================"<<std::endl;
  auto co0 = dc_cofactor0( tt, var_index );
  auto co1 = dc_cofactor1( tt, var_index );
  // std::cout<<"调用co0 = dc_cofactor0( tt, var_index ), now co0 = ";kitty::print_dc_table(co0);std::cout<<std::endl;
  // std::cout<<"调用co1 = dc_cofactor1( tt, var_index ), now co1 = ";kitty::print_dc_table(co1);std::cout<<std::endl;
  std::vector<uint8_t> support_co0;
  std::vector<uint8_t> support_co1;
  // std::cout<<"创建std::vector<uint8_t> support_co0和support_co1"<<std::endl;
  for ( auto s_sd = 0u; s_sd < co0.num_vars(); ++s_sd )
  {
    // std::cout<<"遍历co0的变量: s_sd = "<<static_cast<int>(s_sd)<<std::endl;
    if ( kitty::dc_has_var( co0, s_sd ) )
    {
      support_co0.push_back( s_sd );
      // std::cout<<"kitty::has_var( co0._self_tt, s_sd = "<<static_cast<int>(s_sd)<<" ) = true, 将s_sd = "<<static_cast<int>(s_sd)<<"添加到support_co0中, now support_co0 = {";for(auto s : support_co0){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    }
    // else
    // {
    //   std::cout<<"kitty::has_var( co0._self_tt, s_sd = "<<static_cast<int>(s_sd)<<" ) = false, s_sd = "<<static_cast<int>(s_sd)<<"不在co0中, 不添加到support_co0中"<<std::endl;
    // }
  }
  for ( auto s_sd = 0u; s_sd < co1.num_vars(); ++s_sd )
  {
    // std::cout<<"遍历co1的变量: s_sd = "<<static_cast<int>(s_sd)<<std::endl;
    if ( kitty::dc_has_var( co1, s_sd ) )
    {
      support_co1.push_back( s_sd );
      // std::cout<<"kitty::has_var( co1._self_tt, s_sd = "<<static_cast<int>(s_sd)<<" ) = true, 将s_sd = "<<static_cast<int>(s_sd)<<"添加到support_co1中, now support_co1 = {";for(auto s : support_co1){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    }
    // else
    // {
    //   std::cout<<"kitty::has_var( co1._self_tt, s_sd = "<<static_cast<int>(s_sd)<<" ) = false, s_sd = "<<static_cast<int>(s_sd)<<"不在co1中, 不添加到support_co1中"<<std::endl;
    // }
  }

  for ( auto i = 0u; i < support_co0.size(); ++i )
  {
    // std::cout<<"遍历support_co0的变量: i = "<<static_cast<int>(i)<<std::endl;
    for ( auto j = 0u; j < support_co0.size(); ++j )
    {
      // std::cout<<"遍历support_co0的变量: j = "<<static_cast<int>(j)<<std::endl;
      if ( support_co0[i] == support_co1[j] )
      {
        // std::cout<<"support_co0[i = "<<static_cast<int>(i)<<"] = "<<static_cast<int>(support_co0[i])<<" == support_co1[j = "<<static_cast<int>(j)<<"] = "<<static_cast<int>(support_co1[j])<<", 返回false"<<std::endl;
        // std::cout<<"==================================================结束dc_maj_top_decomposition函数=================================================="<<std::endl;
        return false;
      }
      // else
      // {
      //   std::cout<<"support_co0[i = "<<static_cast<int>(i)<<"] = "<<static_cast<int>(support_co0[i])<<" != support_co1[j = "<<static_cast<int>(j)<<"] = "<<static_cast<int>(support_co1[j])<<", 继续执行"<<std::endl;
      // }
    }
  }

  auto mid_and = kitty::dc_tt_binary_operation<and_op, dc_and_op>( co0, ~co1 ) ;
  // std::cout<<"调用mid_and = kitty::dc_tt_binary_operation<and_op, dc_and_op>( co0, ~co1 ), now mid_and = ";kitty::print_dc_table(mid_and);std::cout<<std::endl;
  if ( verdict_all_0_op( mid_and ) )
  {
    // std::cout<<"mid_and为全0, 继续执行"<<std::endl;
    if ( func_co0 )
    {
      *func_co0 = co0;
      // std::cout<<"调用*func_co0 = co0, now *func_co0 = ";kitty::print_dc_table(*func_co0);std::cout<<std::endl;
    }
    if ( func_co1 )
    {
      *func_co1 = co1;
      // std::cout<<"调用*func_co1 = co1, now *func_co1 = ";kitty::print_dc_table(*func_co1);std::cout<<std::endl;
    }
    // std::cout<<"返回true"<<std::endl;
    // std::cout<<"==================================================结束dc_maj_top_decomposition函数=================================================="<<std::endl;
    return true;
  }
  // std::cout<<"mid_and不为全0, 返回false"<<std::endl;
  // std::cout<<"==================================================结束dc_maj_top_decomposition函数=================================================="<<std::endl;
  return false;
}



}