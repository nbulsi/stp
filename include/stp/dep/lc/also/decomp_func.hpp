
/* also: Advanced Logic Synthesis and Optimization tool
 * Copyright (C) 2019- Ningbo University, Ningbo, China 
 * 
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without
 * restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following
 * conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 *
 * @author: Chengyu Ma
 * @author: Zhufei Chu
 */

#pragma once

#include "mockturtle/mockturtle.hpp"
#include <kitty/print.hpp>

template<class TT>
bool maj_top_decomposition( const TT& tt, uint32_t var_index, TT* func_co0 = nullptr, TT* func_co1 = nullptr )
{
  static_assert( kitty::is_complete_truth_table<TT>::value, "Can only be applied on complete truth tables." );
  const auto co0 = cofactor0( tt, var_index );
  const auto co1 = cofactor1( tt, var_index );
  std::vector<uint8_t> support_co0;
  std::vector<uint8_t> support_co1;
  for ( auto s_sd = 0u; s_sd < co0.num_vars(); ++s_sd )
  {
    if ( kitty::has_var( co0, s_sd ) )
    {
      support_co0.push_back( s_sd );
    }
  }
  for ( auto s_sd = 0u; s_sd < co1.num_vars(); ++s_sd )
  {
    if ( kitty::has_var( co1, s_sd ) )
    {
      support_co1.push_back( s_sd );
    }
  }

  for ( auto i = 0u; i < support_co0.size(); ++i )
  {
    for ( auto j = 0u; j < support_co0.size(); ++j )
    {
      if ( support_co0[i] == support_co1[j] )
      {
        return false;
      }
    }
  }

  if ( is_const0( binary_and( co0, ~co1 ) ) )
  {
    if ( func_co0 )
    {
      *func_co0 = co0;
    }
    if ( func_co1 )
    {
      *func_co1 = co1;
    }
    return true;
  }
  return false;
}

template<class TT>
int maj_bottom_decomposition( const TT& tt, uint32_t var_index1, uint32_t var_index2, uint32_t var_index3, TT* func = nullptr )
{
  // std::cout<<"==================================================进入maj_bottom_decomposition函数=================================================="<<std::endl;
  static_assert( kitty::is_complete_truth_table<TT>::value, "Can only be applied on complete truth tables." );

  const auto co0_var1 = cofactor0( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求负余子式: co0_var1 = cofactor0( tt  = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co0_var1);std::cout<<std::endl;
  const auto co1_var1 = cofactor1( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求正余子式: co1_var1 = cofactor1( tt  = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co1_var1);std::cout<<std::endl;
  const auto dif_var1 = kitty::binary_xor( co0_var1, co1_var1 );
  // std::cout<<"tt对变量"<<var_index1<<" 求布尔微分: dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<std::endl;

  const auto co0_var2 = cofactor0( tt, var_index2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求负余子式: co0_var2 = cofactor0( tt  = ";kitty::print_binary(tt);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(co0_var2);std::cout<<std::endl;
  const auto co1_var2 = cofactor1( tt, var_index2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求正余子式: co1_var2 = cofactor1( tt  = ";kitty::print_binary(tt);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(co1_var2);std::cout<<std::endl;
  const auto dif_var2 = kitty::binary_xor( co0_var2, co1_var2 );
  // std::cout<<"tt对变量"<<var_index2<<" 求布尔微分: dif_var2 = ";kitty::print_binary(dif_var2);std::cout<<std::endl;

  const auto co0_var3 = cofactor0( tt, var_index3 );
  // std::cout<<"tt 对变量"<<var_index3<<" 求负余子式: co0_var3 = cofactor0( tt  = ";kitty::print_binary(tt);std::cout<<", var_index3 = "<<var_index3<<") = ";kitty::print_binary(co0_var3);std::cout<<std::endl;
  const auto co1_var3 = cofactor1( tt, var_index3 );
  // std::cout<<"tt 对变量"<<var_index3<<" 求正余子式: co1_var3 = cofactor1( tt  = ";kitty::print_binary(tt);std::cout<<", var_index3 = "<<var_index3<<") = ";kitty::print_binary(co1_var3);std::cout<<std::endl;
  const auto dif_var3 = kitty::binary_xor( co0_var3, co1_var3 );
  // std::cout<<"tt对变量"<<var_index3<<" 求布尔微分: dif_var3 = ";kitty::print_binary(dif_var3);std::cout<<std::endl;

  const auto dif1_co0 = cofactor0( cofactor0( dif_var1, var_index2 ), var_index3 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式后再对变量"<<var_index3<<"求负余子式: dif1_co0 = cofactor0( cofactor0( dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(dif1_co0);std::cout<<std::endl;
  const auto dif2_co0 = cofactor0( cofactor0( dif_var2, var_index1 ), var_index3 );
  // std::cout<<"tt 对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index3<<"求负余子式: dif2_co0 = cofactor0( cofactor0( dif_var2 = ";kitty::print_binary(dif_var2);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(dif2_co0);std::cout<<std::endl;
  const auto dif3_co0 = cofactor0( cofactor0( dif_var3, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index3<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式: dif3_co0 = cofactor0( cofactor0( dif_var3 = ";kitty::print_binary(dif_var3);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(dif3_co0);std::cout<<std::endl;

  const auto isconst01 = is_const0( dif1_co0 );
  // std::cout<<"dif1_co0 = ";kitty::print_binary(dif1_co0);std::cout<<", is_const0( dif1_co0 ) = "<<isconst01<<std::endl;
  const auto isconst02 = is_const0( dif2_co0 );
  // std::cout<<"dif2_co0 = ";kitty::print_binary(dif2_co0);std::cout<<", is_const0( dif2_co0 ) = "<<isconst02<<std::endl;
  const auto isconst03 = is_const0( dif3_co0 );
  // std::cout<<"dif3_co0 = ";kitty::print_binary(dif3_co0);std::cout<<", is_const0( dif3_co0 ) = "<<isconst03<<std::endl;

  const auto num_pairs =
      static_cast<uint32_t>( isconst01 ) +
      static_cast<uint32_t>( isconst02 ) +
      static_cast<uint32_t>( isconst03 );
  // std::cout<<"num_pairs = static_cast<uint32_t>( isconst01 ) + static_cast<uint32_t>( isconst02 ) + static_cast<uint32_t>( isconst03 ) = "<<num_pairs<<std::endl;

  const auto eq12 = equal( dif1_co0, dif2_co0 );
  // std::cout<<"eq12 = equal( dif1_co0, dif2_co0 ) = "<<eq12<<std::endl;
  const auto eq13 = equal( dif1_co0, dif3_co0 );
  // std::cout<<"eq13 = equal( dif1_co0, dif3_co0 ) = "<<eq13<<std::endl;
  const auto eq23 = equal( dif2_co0, dif3_co0 );
  // std::cout<<"eq23 = equal( dif2_co0, dif3_co0 ) = "<<eq23<<std::endl;

  const auto co0_var2_dif1 = cofactor0( dif_var1, var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式: co0_var2_dif1 = cofactor0( dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(co0_var2_dif1);std::cout<<std::endl;
  const auto co1_var2_dif1 = cofactor1( dif_var1, var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求正余子式: co1_var2_dif1 = cofactor1( dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(co1_var2_dif1);std::cout<<std::endl;
  const auto dif_var1_var2 = kitty::binary_xor( co0_var2_dif1, co1_var2_dif1 );
  // std::cout<<"tt对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求布尔微分: dif_var1_var2 = ";kitty::print_binary(dif_var1_var2);std::cout<<std::endl;

  const auto co0_var3_dif1 = cofactor0( dif_var1, var_index3 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index3<<"求负余子式: co0_var3_dif1 = cofactor0( dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", var_index3 = "<<var_index3<<") = ";kitty::print_binary(co0_var3_dif1);std::cout<<std::endl;
  const auto co1_var3_dif1 = cofactor1( dif_var1, var_index3 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index3<<"求正余子式: co1_var3_dif1 = cofactor1( dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", var_index3 = "<<var_index3<<") = ";kitty::print_binary(co1_var3_dif1);std::cout<<std::endl;
  const auto dif_var1_var3 = kitty::binary_xor( co0_var3_dif1, co1_var3_dif1 );
  // std::cout<<"tt对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index3<<"求布尔微分: dif_var1_var3 = ";kitty::print_binary(dif_var1_var3);std::cout<<std::endl;

  const auto co0_var3_dif2 = cofactor0( dif_var2, var_index3 );
  // std::cout<<"tt 对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index3<<"求负余子式: co0_var3_dif2 = cofactor0( dif_var2 = ";kitty::print_binary(dif_var2);std::cout<<", var_index3 = "<<var_index3<<") = ";kitty::print_binary(co0_var3_dif2);std::cout<<std::endl;
  const auto co1_var3_dif2 = cofactor1( dif_var2, var_index3 );
  // std::cout<<"tt 对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index3<<"求正余子式: co1_var3_dif2 = cofactor1( dif_var2 = ";kitty::print_binary(dif_var2);std::cout<<", var_index3 = "<<var_index3<<") = ";kitty::print_binary(co1_var3_dif2);std::cout<<std::endl;
  const auto dif_var2_var3 = kitty::binary_xor( co0_var3_dif2, co1_var3_dif2 );
  // std::cout<<"tt对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index3<<"求布尔微分: dif_var2_var3 = ";kitty::print_binary(dif_var2_var3);std::cout<<std::endl;

  // condition 1:
  if ( equal( dif_var1_var2, dif_var1_var3 ) && equal( dif_var1_var2, dif_var2_var3 ) && ( is_const0( ~dif_var1_var2 ) ) )
  {
    // std::cout<<"tt对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求布尔微分 和 tt对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index3<<"求布尔微分【相等】 且 tt对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求布尔微分的结果为【全1】"<<std::endl;
    if ( is_const0( dif1_co0 ) && is_const0( dif2_co0 ) && is_const0( dif3_co0 ) )
    {
      // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式后再对变量"<<var_index3<<"求负余子式: dif1_co0 =";kitty::print_binary(dif1_co0);std::cout<<"为全0 且 "<<std::endl;
      // std::cout<<"tt 对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index3<<"求负余子式: dif2_co0 =";kitty::print_binary(dif2_co0);std::cout<<"为全0 且 "<<std::endl;
      // std::cout<<"tt 对变量"<<var_index3<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式: dif3_co0 =";kitty::print_binary(dif3_co0);std::cout<<"为全0"<<std::endl;
      auto co0_var1_co0_var2 = cofactor0( cofactor0( tt, var_index1 ), var_index2 );
      // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式: co0_var1_co0_var2 = cofactor0( cofactor0( tt = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co0_var1_co0_var2);std::cout<<std::endl;
      auto co0_var2_co1_var3_dif1 = cofactor1( cofactor0( dif_var1, var_index2 ), var_index3 );
      // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式后再对变量"<<var_index3<<"求正余子式: co0_var2_co1_var3_dif1 = cofactor1( cofactor0( dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(co0_var2_co1_var3_dif1);std::cout<<std::endl;
      kitty::dynamic_truth_table tt_1( co0_var2_co1_var3_dif1.num_vars() );
      if ( func )
      {
        *func = kitty::binary_xor( mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 );
        // std::cout<<"*func = kitty::binary_xor( mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 ) = "<<" kitty::binary_xor( mux_var( var_index1 = "<<var_index1<<", co0_var2_co1_var3_dif1 = ";kitty::print_binary(co0_var2_co1_var3_dif1);std::cout<<", tt_1 = ";kitty::print_binary(tt_1);std::cout<<"), co0_var1_co0_var2 = ";kitty::print_binary(co0_var1_co0_var2);std::cout<<") = kitty::binary_xor( ";kitty::print_binary(kitty::mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ));std::cout<<", ";kitty::print_binary(co0_var1_co0_var2);std::cout<<") = ";kitty::print_binary(*func);std::cout<<std::endl;
        // std::cout<<"return 0"<<std::endl;
        // std::cout<<"==================================================结束maj_bottom_decomposition函数=================================================="<<std::endl;
      }
      return 0;
    }
    if ( eq23 && isconst01 && ( is_const0( ~dif2_co0 ) ) )
    {
      // std::cout<<"tt对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index3<<"求负余子式: dif2_co0 和 tt对变量"<<var_index3<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式: dif3_co0 【相等】 且 "<<std::endl;
      // std::cout<<"tt对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式后再对变量"<<var_index3<<"求负余子式结果为【全0】 且"<<std::endl;
      // std::cout<<"tt对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index3<<"求负余子式结果为【全1】"<<std::endl;
      auto co0_var1_co0_var2 = cofactor0( cofactor0( tt, var_index2 ), var_index3 );
      // std::cout<<"tt 对变量"<<var_index2<<"求负余子式后再对变量"<<var_index3<<"求负余子式: co0_var1_co0_var2 = cofactor0( cofactor0( tt = ";kitty::print_binary(tt);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(co0_var1_co0_var2);std::cout<<std::endl;
      auto co0_var2_co1_var3_dif1 = cofactor0( cofactor1( dif_var1, var_index3 ), var_index2 );
      // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index3<<"求正余子式后再对变量"<<var_index2<<"求负余子式: co0_var2_co1_var3_dif1 = cofactor0( cofactor1( dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", var_index3 = "<<var_index3<<") = ";kitty::print_binary(co0_var2_co1_var3_dif1);std::cout<<std::endl;
      kitty::dynamic_truth_table tt_1( co0_var2_co1_var3_dif1.num_vars() );
      if ( func )
      {
        *func = kitty::binary_xor( mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 );
        // std::cout<<"*func = kitty::binary_xor( mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 ) = "<<" kitty::binary_xor( mux_var( var_index1 = "<<var_index1<<", co0_var2_co1_var3_dif1 = ";kitty::print_binary(co0_var2_co1_var3_dif1);std::cout<<", tt_1 = ";kitty::print_binary(tt_1);std::cout<<"), co0_var1_co0_var2 = ";kitty::print_binary(co0_var1_co0_var2);std::cout<<") = kitty::binary_xor( ";kitty::print_binary(kitty::mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ));std::cout<<", ";kitty::print_binary(co0_var1_co0_var2);std::cout<<") = ";kitty::print_binary(*func);std::cout<<std::endl;
        // std::cout<<"return 1"<<std::endl;
        // std::cout<<"==================================================结束maj_bottom_decomposition函数=================================================="<<std::endl;
      }
      return 1;
    }  
    if ( eq13 && isconst02 && ( is_const0( ~dif1_co0 ) ) )
    {
      // std::cout<<"tt对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式后再对变量"<<var_index3<<"求负余子式: dif1_co0 和 tt对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index3<<"求负余子式: dif3_co0 【相等】 且 "<<std::endl;
      // std::cout<<"tt对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index3<<"求负余子式结果为【全0】 且"<<std::endl;
      // std::cout<<"tt对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式后再对变量"<<var_index3<<"求负余子式结果为【全1】"<<std::endl;
      auto co0_var1_co0_var2 = cofactor0( cofactor0( tt, var_index1 ), var_index3 );
      // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index3<<"求负余子式: co0_var1_co0_var2 = cofactor0( cofactor0( tt = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co0_var1_co0_var2);std::cout<<std::endl;
      auto co0_var2_co1_var3_dif1 = cofactor0( cofactor1( dif_var2, var_index1 ), var_index3 );
      // std::cout<<"tt 对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index1<<"求正余子式后再对变量"<<var_index3<<"求负余子式: co0_var2_co1_var3_dif1 = cofactor0( cofactor1( dif_var2 = ";kitty::print_binary(dif_var2);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co0_var2_co1_var3_dif1);std::cout<<std::endl;
      kitty::dynamic_truth_table tt_1( co0_var2_co1_var3_dif1.num_vars() );
      if ( func )
      {
        *func = kitty::binary_xor( mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 );
        // std::cout<<"*func = kitty::binary_xor( mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 ) = "<<" kitty::binary_xor( mux_var( var_index1 = "<<var_index1<<", co0_var2_co1_var3_dif1 = ";kitty::print_binary(co0_var2_co1_var3_dif1);std::cout<<", tt_1 = ";kitty::print_binary(tt_1);std::cout<<"), co0_var1_co0_var2 = ";kitty::print_binary(co0_var1_co0_var2);std::cout<<") = kitty::binary_xor( ";kitty::print_binary(kitty::mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ));std::cout<<", ";kitty::print_binary(co0_var1_co0_var2);std::cout<<") = ";kitty::print_binary(*func);std::cout<<std::endl;
        // std::cout<<"return 2"<<std::endl;
        // std::cout<<"==================================================结束maj_bottom_decomposition函数=================================================="<<std::endl;
      }
      return 2;
    }
    if ( eq12 && isconst03 && ( is_const0( ~dif1_co0 ) ) )
    {
      // std::cout<<"tt对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式后再对变量"<<var_index3<<"求负余子式: dif1_co0 和 tt对变量"<<var_index2<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index3<<"求负余子式: dif3_co0 【相等】 且 "<<std::endl;
      // std::cout<<"tt对变量"<<var_index3<<"求布尔微分后再对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式结果为【全0】 且"<<std::endl;
      // std::cout<<"tt对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式后再对变量"<<var_index3<<"求负余子式结果为【全1】"<<std::endl;
      auto co0_var1_co0_var2 = cofactor0( cofactor0( tt, var_index1 ), var_index2 );
      // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式: co0_var1_co0_var2 = cofactor0( cofactor0( tt = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co0_var1_co0_var2);std::cout<<std::endl;
      auto co0_var2_co1_var3_dif1 = cofactor0( cofactor1( dif_var3, var_index1 ), var_index2 );
      // std::cout<<"tt 对变量"<<var_index3<<"求布尔微分后再对变量"<<var_index1<<"求正余子式后再对变量"<<var_index2<<"求负余子式: co0_var2_co1_var3_dif1 = cofactor0( cofactor1( dif_var3 = ";kitty::print_binary(dif_var3);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co0_var2_co1_var3_dif1);std::cout<<std::endl;
      kitty::dynamic_truth_table tt_1( co0_var2_co1_var3_dif1.num_vars() );
      if ( func )
      {
        *func = kitty::binary_xor( mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 );
        // std::cout<<"*func = kitty::binary_xor( mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ), co0_var1_co0_var2 ) = "<<" kitty::binary_xor( mux_var( var_index1 = "<<var_index1<<", co0_var2_co1_var3_dif1 = ";kitty::print_binary(co0_var2_co1_var3_dif1);std::cout<<", tt_1 = ";kitty::print_binary(tt_1);std::cout<<"), co0_var1_co0_var2 = ";kitty::print_binary(co0_var1_co0_var2);std::cout<<") = kitty::binary_xor( ";kitty::print_binary(kitty::mux_var( var_index1, co0_var2_co1_var3_dif1, tt_1 ));std::cout<<", ";kitty::print_binary(co0_var1_co0_var2);std::cout<<") = ";kitty::print_binary(*func);std::cout<<std::endl;
        // std::cout<<"return 3"<<std::endl;
        // std::cout<<"==================================================结束maj_bottom_decomposition函数=================================================="<<std::endl;
      }
      return 3;
    }
  }
  // std::cout<<"return -1"<<std::endl;
  // std::cout<<"==================================================结束maj_bottom_decomposition函数=================================================="<<std::endl;
  return -1;
}

template<class TT>
bool bottom_mux_decomposition( const TT& tt, uint32_t sel, uint32_t var_index1, uint32_t var_index2, TT* func = nullptr )
{
  // std::cout<<"==========================================开始bottom_mux_decomposition函数=========================================="<<std::endl;
  static_assert( kitty::is_complete_truth_table<TT>::value, "Can only be applied on complete truth tables." );
  const auto co0_var1 = cofactor0( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求负余子式：co0_var1 = cofactor0( tt = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co0_var1);std::cout<<std::endl;
  const auto co1_var1 = cofactor1( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求正余子式：co1_var1 = cofactor1( tt = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co1_var1);std::cout<<std::endl;
  const auto dif_var1 = kitty::binary_xor( co0_var1, co1_var1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求布尔微分：dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<std::endl;

  const auto co0_var2 = cofactor0( tt, var_index2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求负余子式：co0_var2 = cofactor0( tt = ";kitty::print_binary(tt);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(co0_var2);std::cout<<std::endl;
  const auto co1_var2 = cofactor1( tt, var_index2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求正余子式：co1_var2 = cofactor1( tt = ";kitty::print_binary(tt);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(co1_var2);std::cout<<std::endl;
  const auto dif_var2 = kitty::binary_xor( co0_var2, co1_var2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求布尔微分：dif_var2 = ";kitty::print_binary(dif_var2);std::cout<<std::endl;

  const auto dif1_co0_var2 = cofactor0( dif_var1, var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求负余子式：dif1_co0_var2 = cofactor0( dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(dif1_co0_var2);std::cout<<std::endl;
  const auto dif1_co1_var2 = cofactor1( dif_var1, var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求正余子式：dif1_co1_var2 = cofactor1( dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(dif1_co1_var2);std::cout<<std::endl;
  const auto dif1_dif2 = kitty::binary_xor( dif1_co0_var2, dif1_co1_var2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求布尔微分：dif1_dif2 = ";kitty::print_binary(dif1_dif2);std::cout<<std::endl;

  const auto co1_dif1_sel = cofactor1( dif_var1, sel );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<sel<<"求正余子式：co1_dif1_sel = cofactor1( dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", sel = "<<sel<<") = ";kitty::print_binary(co1_dif1_sel);std::cout<<std::endl;
  const auto co0_dif2_sel = cofactor0( dif_var2, sel );
  // std::cout<<"tt 对变量"<<var_index2<<"求布尔微分后再对变量"<<sel<<"求负余子式：co0_dif2_sel = cofactor0( dif_var2 = ";kitty::print_binary(dif_var2);std::cout<<", sel = "<<sel<<") = ";kitty::print_binary(co0_dif2_sel);std::cout<<std::endl;

  const auto co0_var1_var2 = cofactor0( cofactor0( tt, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式：co0_var1_var2 = cofactor0( cofactor0( tt = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co0_var1_var2);std::cout<<std::endl;
  const auto co1_var1_var2 = cofactor1( cofactor1( tt, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求正余子式后再对变量"<<var_index2<<"求正余子式：co1_var1_var2 = cofactor1( cofactor1( tt = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co1_var1_var2);std::cout<<std::endl;
  
  const auto dif0_sel = kitty::binary_xor( cofactor0( co0_var1_var2, sel ), cofactor1( co0_var1_var2, sel ) );
  // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式后对变量"<<sel<<"求布尔微分：dif0_sel = ";kitty::print_binary(dif0_sel);std::cout<<std::endl;
  const auto dif1_sel = kitty::binary_xor( cofactor0( co1_var1_var2, sel ), cofactor1( co1_var1_var2, sel ) );
  // std::cout<<"tt 对变量"<<var_index1<<"求正余子式后再对变量"<<var_index2<<"求正余子式后对变量"<<sel<<"求布尔微分：dif1_sel = ";kitty::print_binary(dif1_sel);std::cout<<std::endl;
  
  const auto co0_dif1_sel = cofactor0( dif_var1, sel );
  // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<sel<<"求负余子式：co0_dif1_sel = cofactor0( dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", sel = "<<sel<<") = ";kitty::print_binary(co0_dif1_sel);std::cout<<std::endl;
  
  if ( equal( dif_var1, dif_var2 ) )
  {
    // std::cout<<"dif_var1 和 dif_var2 相等， return false"<<std::endl;
    // std::cout<<"==================================================结束bottom_mux_decomposition函数=================================================="<<std::endl;
    return false;
  }

  if ( is_const0( dif1_dif2 ) & is_const0( co1_dif1_sel ) & is_const0( co0_dif2_sel ) & is_const0( dif0_sel ) & is_const0( dif1_sel ) )
  {
    // std::cout<<"dif1_dif2(tt对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求布尔微分) 和 co1_dif1_sel(tt对变量"<<var_index1<<"求布尔微分后再对变量"<<sel<<"求正余子式) 和 co0_dif2_sel(tt对变量"<<var_index2<<"求布尔微分后再对变量"<<sel<<"求负余子式) 和 dif0_sel(tt对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式后对变量"<<sel<<"求布尔微分) 和 dif1_sel(tt对变量"<<var_index1<<"求正余子式后再对变量"<<var_index2<<"求正余子式后对变量"<<sel<<"求布尔微分) 都为全0, return true"<<std::endl;
    if ( func )
    {
      const auto co0_dif1_sel = cofactor0( dif_var1, sel );
      // std::cout<<"tt 对变量"<<var_index1<<"求布尔微分后再对变量"<<sel<<"求负余子式: co0_dif1_sel = cofactor0( dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", sel = "<<sel<<") = ";kitty::print_binary(co0_dif1_sel);std::cout<<std::endl;
      kitty::dynamic_truth_table tt_1( co0_dif1_sel.num_vars() );
      *func = kitty::binary_xor( mux_var( sel, co0_dif1_sel, tt_1 ), co0_var1_var2 );
      // std::cout<<"*func = kitty::binary_xor( mux_var( sel, co0_dif1_sel, tt_1 ), co0_var1_var2 ) = "<<" kitty::binary_xor( mux_var( sel = "<<sel<<", co0_dif1_sel = ";kitty::print_binary(co0_dif1_sel);std::cout<<", tt_1 = ";kitty::print_binary(tt_1);std::cout<<"), co0_var1_var2 = ";kitty::print_binary(co0_var1_var2);std::cout<<") = kitty::binary_xor( ";kitty::print_binary(kitty::mux_var( sel, co0_dif1_sel, tt_1 ));std::cout<<", ";kitty::print_binary(co0_var1_var2);std::cout<<") = ";kitty::print_binary(*func);std::cout<<std::endl;
      // std::cout<<"return true"<<std::endl;
      // std::cout<<"==================================================结束bottom_mux_decomposition函数=================================================="<<std::endl;
    }
    return true;
  }
  // std::cout<<"dif1_dif2(tt对变量"<<var_index1<<"求布尔微分后再对变量"<<var_index2<<"求布尔微分) 和 co1_dif1_sel(tt对变量"<<var_index1<<"求布尔微分后再对变量"<<sel<<"求正余子式) 和 co0_dif2_sel(tt对变量"<<var_index2<<"求布尔微分后再对变量"<<sel<<"求负余子式) 和 dif0_sel(tt对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式后对变量"<<sel<<"求布尔微分) 和 dif1_sel(tt对变量"<<var_index1<<"求正余子式后再对变量"<<var_index2<<"求正余子式后对变量"<<sel<<"求布尔微分) 不全为全0, return false"<<std::endl;
  // std::cout<<"==================================================结束bottom_mux_decomposition函数=================================================="<<std::endl;
  return false;
}

template<class TT>
bool top_mux_decomposition( const TT& tt, uint32_t var_index1, TT* func_co0 = nullptr, TT* func_co1 = nullptr )
{
  static_assert( kitty::is_complete_truth_table<TT>::value, "Can only be applied on complete truth tables." );
  bool has_decomp = true;
  const auto co0_var1 = cofactor0( tt, var_index1 );
  const auto co1_var1 = cofactor1( tt, var_index1 );
  std::vector<uint8_t> support_co0;
  std::vector<uint8_t> support_co1;
  for ( auto s_sd = 0u; s_sd < co0_var1.num_vars(); ++s_sd )
  {
    if ( kitty::has_var( co0_var1, s_sd ) )
    {
      support_co0.push_back( s_sd );
    }
  }
  for ( auto s_sd = 0u; s_sd < co1_var1.num_vars(); ++s_sd )
  {
    if ( kitty::has_var( co1_var1, s_sd ) )
    {
      support_co1.push_back( s_sd );
    }
  }

  for ( auto i = 0u; i < support_co0.size(); ++i )
  {
    if ( has_decomp == false )
    {
      break;
    }
    for ( auto j = 0u; j < support_co0.size(); ++j )
    {
      if ( support_co0[i] == support_co1[j] )
      {
        has_decomp = false;
        break;
      }
    }
  }
  if ( has_decomp )
  {
    if ( func_co0 )
    {
      *func_co0 = co0_var1;
    }
    if ( func_co1 )
    {
      *func_co1 = co1_var1;
    }
    return true;
  }
  return false;
}

template<class TT>
bool bottom_xor_decomposition( const TT& tt, uint32_t var_index1, uint32_t var_index2, TT* func = nullptr )
{
  // std::cout<<"==================================================进入bottom_xor_decomposition函数=================================================="<<std::endl;
  static_assert( kitty::is_complete_truth_table<TT>::value, "Can only be applied on complete truth tables." );
  const auto co0_var1 = cofactor0( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求负余子式: co0_var1 = cofactor0( tt  = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co0_var1);std::cout<<std::endl;
  const auto co1_var1 = cofactor1( tt, var_index1 );
  // std::cout<<"tt 对变量"<<var_index1<<" 求正余子式: co1_var1 = cofactor1( tt  = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co1_var1);std::cout<<std::endl;
  const auto dif_var1 = kitty::binary_xor( co0_var1, co1_var1 );
  // std::cout<<"tt对变量"<<var_index1<<" 求布尔微分: dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<std::endl;

  const auto co0_var2 = cofactor0( tt, var_index2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求负余子式: co0_var2 = cofactor0( tt  = ";kitty::print_binary(tt);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(co0_var2);std::cout<<std::endl;
  const auto co1_var2 = cofactor1( tt, var_index2 );
  // std::cout<<"tt 对变量"<<var_index2<<" 求正余子式: co1_var2 = cofactor1( tt  = ";kitty::print_binary(tt);std::cout<<", var_index2 = "<<var_index2<<") = ";kitty::print_binary(co1_var2);std::cout<<std::endl;
  const auto dif_var2 = kitty::binary_xor( co0_var2, co1_var2 );
  // std::cout<<"tt对变量"<<var_index2<<" 求布尔微分: dif_var2 = ";kitty::print_binary(dif_var2);std::cout<<std::endl;

  const auto co11 = cofactor1( cofactor1( tt, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求正余子式后再对变量"<<var_index2<<"求正余子式: co11 = cofactor1( cofactor1( tt  = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co11);std::cout<<std::endl;
  const auto co00 = cofactor0( cofactor0( tt, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求负余子式: co00 = cofactor0( cofactor0( tt  = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co00);std::cout<<std::endl;
  const auto co01 = cofactor1( cofactor0( tt, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求负余子式后再对变量"<<var_index2<<"求正余子式: co01 = cofactor1( cofactor0( tt  = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co01);std::cout<<std::endl;
  const auto co10 = cofactor0( cofactor1( tt, var_index1 ), var_index2 );
  // std::cout<<"tt 对变量"<<var_index1<<"求正余子式后再对变量"<<var_index2<<"求负余子式: co10 = cofactor0( cofactor1( tt  = ";kitty::print_binary(tt);std::cout<<", var_index1 = "<<var_index1<<") = ";kitty::print_binary(co10);std::cout<<std::endl;

  if ( equal( dif_var1, dif_var2 ) )
  {
    // std::cout<<"equal( dif_var1, dif_var2 ) = true, 即tt对变量"<<var_index1<<"求布尔微分和tt对变量"<<var_index2<<"求布尔微分相等"<<std::endl;
    if ( func )
    {
      kitty::dynamic_truth_table tt_1( dif_var1.num_vars() );
      *func = kitty::binary_xor( kitty::mux_var( var_index1, dif_var1, tt_1 ), co00 );
      // std::cout<<"*func = kitty::binary_xor( kitty::mux_var( var_index1, dif_var1, tt_1 ), co00 ) = "<<" kitty::binary_xor( kitty::mux_var( var_index1 = "<<var_index1<<", dif_var1 = ";kitty::print_binary(dif_var1);std::cout<<", tt_1 = ";kitty::print_binary(tt_1);std::cout<<"), co00 = ";kitty::print_binary(co00);std::cout<<") = kitty::binary_xor( ";kitty::print_binary(kitty::mux_var( var_index1, dif_var1, tt_1 ));std::cout<<", ";kitty::print_binary(co00);std::cout<<") = ";kitty::print_binary(*func);std::cout<<std::endl;
      // std::cout<<"return true"<<std::endl;
      // std::cout<<"==================================================结束bottom_xor_decomposition函数=================================================="<<std::endl;
    }
    return true;
  }

  // std::cout<<"return false"<<std::endl;
  // std::cout<<"==================================================结束bottom_xor_decomposition函数=================================================="<<std::endl;
  return false;
}
