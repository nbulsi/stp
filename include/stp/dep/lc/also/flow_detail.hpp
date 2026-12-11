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

#ifndef FLOW_DETAIL_HPP
#define FLOW_DETAIL_HPP

#include "decomp_func.hpp"
#include <kitty/operations.hpp>
#include <kitty/print.hpp>
#include <mockturtle/mockturtle.hpp>

namespace mockturtle
{
/* create truth table from hex  */
struct decomposition_flow_params
{
  bool allow_xor = true;
  bool allow_m3aj = true;
  bool allow_mux = true;
  bool allow_s = false;
  bool allow_n = false;
};

/* create truth table from hex  */
template<class Ntk>
void read_hex( std::string& hex_num, kitty::dynamic_truth_table& remainder, int& num, Ntk& ntk, std::vector<signal<Ntk>>& children )
{
  int var_num = 0;
  if ( hex_num.substr( 0, 2 ) == "0x" )
  {
    auto size = hex_num.substr( 2 ).size() << 2;
    while ( size >>= 1 )
    {
      ++var_num;
    }
    kitty::dynamic_truth_table tt( var_num );
    kitty::create_from_hex_string( tt, hex_num.substr( 2 ) );
    remainder = tt;
    num = var_num;
    for ( int j = 0; j < var_num; j++ )
    {
      children.push_back( ntk.create_pi() );
    }
  }
  else
  {
    auto size = hex_num.size() << 2;
    while ( size >>= 1 )
    {
      ++var_num;
    }
    kitty::dynamic_truth_table tt( var_num );
    kitty::create_from_hex_string( tt, hex_num );
    remainder = tt;
    num = var_num;
    for ( int j = 0; j < var_num; j++ )
    {
      children.push_back( ntk.create_pi() );
    }
  }
}

/* create truth table from binary  */
template<class Ntk>
void read_binary( std::string& binary, kitty::dynamic_truth_table& remainder, int& num, Ntk& ntk, std::vector<signal<Ntk>>& children )
{
  auto binary_num = binary.length();
  num = 0;
  while ( binary_num > 1 )
  {
    binary_num = binary_num >> 1;
    num++;
  }
  kitty::dynamic_truth_table tt( num );
  kitty::create_from_binary_string( tt, binary );
  remainder = tt;
  for ( int j = 0; j < num; j++ )
  {
    children.push_back( ntk.create_pi() );
  }
}

namespace detail
{
template<class Ntk>
class dsd_impl
{
public:
  dsd_impl( Ntk& ntk, kitty::dynamic_truth_table const& remainder, std::vector<signal<Ntk>> const& children, mockturtle::decomposition_flow_params& ps )
      : _ntk( ntk ),
        _remainder( remainder ),
        pis( children ),
        _ps( ps )
  {
    //std::cout<<"进入dsd_impl的构造函数, dsd类的成员变量pis初始化为children: pis = {";for(auto p : pis){std::cout<<p<<", ";}std::cout<<"}, 成员变量_remainder = ";kitty::print_binary(_remainder);std::cout<<std::endl;

    //std::cout<<"遍历_remainder的变量数: _remainder.num_vars() = "<<_remainder.num_vars()<<std::endl;
    for ( auto i = 0u; i < _remainder.num_vars(); ++i )
    {
      if ( kitty::has_var( _remainder, i ) )
      {
        support.push_back( i );
        //std::cout<<"_remainder中有变量i = "<<i<<", support.push_back( "<<i<<" )"<<std::endl;
      }
      // else
      // {
      //   std::cout<<"_remainder中没有变量i = "<<i<<", 不添加到support中"<<std::endl;
      // }
    }
    // std::cout<<"dsd_impl的构造函数结束, support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
  }

  signal<Ntk> run()
  {
    // std::cout<<"进入dsd_impl的run方法："<<std::endl;
    /* terminal cases */
    // std::cout<<"support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    for ( auto var : support )
    {
      // std::cout<<"\t遍历当前support中的var: var = "<<static_cast<int>(var)<<std::endl;
      if ( kitty::has_var( _remainder, var ) )
      {
        // std::cout<<"\t\tvar = "<<static_cast<int>(var)<<"在support中, 继续"<<std::endl;
        continue;
      }
      else
      {
        // std::cout<<"\t\tvar = "<<static_cast<int>(var)<<"不在support中, 删除support中的var"<<std::endl;
        support.erase( std::remove( support.begin(), support.end(), var ), support.end() );//高效删除support中值为var的元素
        // std::cout<<"删除后support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
      }
    }
    if ( kitty::is_const0( _remainder ) )
    {
      // std::cout<<"\t_remainder=";kitty::print_binary(_remainder);std::cout<<"是全0"<<std::endl;
      return _ntk.get_constant( false );
    }
    if ( kitty::is_const0( ~_remainder ) )
    {
      return _ntk.get_constant( true );
    }

    /* projection case */
    if ( support.size() < 1u )
    {
      // std::cout << "var is 0" << std::endl;
      // std::cout<<"\tsupport = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"},support.size() = "<<support.size()<<"<1u, assert( false )!!!!!!"<<std::endl;
      assert( false );
    }
    if ( support.size() == 1u )
    {
      // std::cout<<"\tsupport = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"},support.size() = "<<support.size()<<"==1u"<<std::endl;
      auto var = _remainder.construct();
      kitty::create_nth_var( var, support.front() );
      if ( _remainder == var )
      {
        // std::cout<<"\t_remainder=";kitty::print_binary(_remainder);std::cout<<"和var=";kitty::print_binary(var);std::cout<<"相等, 直接返回pis[support.front()] = pis["<<static_cast<int>(support.front())<<"] "<<std::endl;
        return pis[support.front()];
      }
      else
      {
        // std::cout<<"\t\t_remainder=";kitty::print_binary(_remainder);std::cout<<"和var=";kitty::print_binary(var);std::cout<<"不相等"<<std::endl;
        if ( _remainder != ~var )
        {
          fmt::print( "remainder = {}, vars = {}\n", kitty::to_binary( _remainder ), _remainder.num_vars() );
          assert( false );
        }
        assert( _remainder == ~var );
        // std::cout<<"\t\t返回_ntk.create_not( pis[support.front()] ) = _ntk.create_not( pis["<<static_cast<int>(support.front())<<"] )"<<std::endl;
        return _ntk.create_not( pis[support.front()] );
      }
    }

    /* decomposition stops when the number of variables <= 4 */
    if ( _ps.allow_s )
    {
      // std::cout<<"\tallow_s = true, supports = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
      if ( support.size() <= 4u )
      {
        // std::cout<<"\t\tsupport.size() = "<<support.size()<<"<=4u, stop decomposition"<<std::endl;
        std::vector<signal<Ntk>> new_pis_short;
        for ( auto var : support )
        {
          // std::cout<<"\t\t遍历support中的var: var = "<<static_cast<int>(var)<<std::endl;
          if ( kitty::has_var( _remainder, var ) )
          {
            // std::cout<<"\t\t\tvar = "<<static_cast<int>(var)<<"在_remainder._self_tt中, 将pis["<<static_cast<int>(var)<<"] = "<<pis[var]<<"添加到new_pis_short"<<std::endl;
            new_pis_short.push_back( pis[var] );
          }
          // std::cout<<"\t\t\tnew_pis_short = {";for(auto p : new_pis_short){std::cout<<p<<", ";}std::cout<<"}"<<std::endl;
        }
        
        // std::cout<<"\t\t调用prime_large = _remainder"<<std::endl;
        auto prime_large = _remainder;
        // std::cout<<"\t\tafter prime_large = _remainder, prime_large = ";kitty::print_binary(prime_large);std::cout<<std::endl;

        // std::cout<<"\t\t调用prime_large = kitty::min_base_inplace( ";kitty::print_binary(prime_large);std::cout<<")"<<std::endl;
        kitty::min_base_inplace( prime_large );
        // std::cout<<"\t\tafter kitty::min_base_inplace, prime_large = ";kitty::print_binary(prime_large);std::cout<<std::endl;

        // std::cout<<"\t\t调用prime = kitty::shrink_to( prime_large = ";kitty::print_binary(prime_large);std::cout<<", static_cast<unsigned int>( new_pis_short.size() ) = "<<static_cast<unsigned int>( new_pis_short.size() )<<")"<<std::endl;
        auto prime = kitty::shrink_to( prime_large, static_cast<unsigned int>( new_pis_short.size() ) );
        // std::cout<<"\t\tafter kitty::shrink_to, prime = ";kitty::print_binary(prime);std::cout<<std::endl;
        
        // std::cout<<"\t\t返回_ntk.create_node( new_pis_short = {";for(auto p : new_pis_short){std::cout<<p<<", ";}std::cout<<"}, prime = ";kitty::print_binary(prime);std::cout<<")"<<std::endl;
        return _ntk.create_node( new_pis_short, prime );
      }
    }

    /* try top decomposition */
    // std::cout<<"\ttry top decomposition,support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    for ( auto var : support )
    {
      // std::cout<<"\t遍历当前support中的var: var = "<<static_cast<int>(var)<<std::endl;
      // std::cout<<"\t\t调用kitty::is_top_decomposable( _remainder = ";kitty::print_binary(_remainder);std::cout<<", var = "<<static_cast<int>(var);std::cout<<", &_remainder, _ps.allow_xor("<<_ps.allow_xor<<") )"<<std::endl;
      if ( auto res = kitty::is_top_decomposable( _remainder, var, &_remainder, _ps.allow_xor );
           res != kitty::top_decomposition::none )
      {
        /* remove var from support, pis do not change */
        // std::cout<<"\t\tafter kitty::is_top_decomposable, support.erase( std::remove( support.begin(), support.end(), "<<static_cast<int>(var)<<" ), support.end() )"<<std::endl;
        
        // std::cout<<"\t\t删除support中的var = "<<static_cast<int>(var)<<std::endl;
        support.erase( std::remove( support.begin(), support.end(), var ), support.end() );
        // std::cout<<"\t\t递归调用 right = run()"<<std::endl;
        const auto right = run();
        // std::cout<<"\t\tafter run(), right = "<<right<<std::endl;
        switch ( res )
        {
        default:
          assert( false );
        case kitty::top_decomposition::and_:
        {
          auto res_now = _ntk.create_and( pis[var], right );
          // std::cout<<"res 是 and_型, 返回_ntk.create_and( pis[var], right ) = _ntk.create_and( pis["<<static_cast<int>(var)<<"] = "<<pis[var]<<", "<<right<<" ) = "<<res_now<<std::endl;
          
          return res_now;
        }
        case kitty::top_decomposition::or_:
        {
          auto res_now = _ntk.create_or( pis[var], right );
          // std::cout<<"res 是 or_型, 返回_ntk.create_or( pis[var], right ) = _ntk.create_or( pis["<<static_cast<int>(var)<<"] = "<<pis[var]<<", "<<right<<" ) = "<<res_now<<std::endl;
          return res_now;
        }
        case kitty::top_decomposition::lt_:
        {
          auto res_now = _ntk.create_lt( pis[var], right );
          // std::cout<<"res 是 lt_型, 返回_ntk.create_lt( pis[var], right ) = _ntk.create_lt( pis["<<static_cast<int>(var)<<"] = "<<pis[var]<<", "<<right<<" ) = "<<res_now<<std::endl;
          return res_now;
        }
        case kitty::top_decomposition::le_:
        {
          auto res_now = _ntk.create_le( pis[var], right );
          // std::cout<<"res 是 le_型, 返回_ntk.create_le( pis[var], right ) = _ntk.create_le( pis["<<static_cast<int>(var)<<"] = "<<pis[var]<<", "<<right<<" ) = "<<res_now<<std::endl;
          return res_now;
        }
        case kitty::top_decomposition::xor_:
        {
          auto res_now = _ntk.create_xor( pis[var], right );
          // std::cout<<"res 是 xor_型, 返回_ntk.create_xor( pis[var], right ) = _ntk.create_xor( pis["<<static_cast<int>(var)<<"] = "<<pis[var]<<", "<<right<<" ) = "<<res_now<<std::endl;
          return res_now;
        }
          
        }
      }
    }

    /* try bottom decomposition */
    // std::cout<<"\ttry bottom decomposition,support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    for ( auto j = 1u; j < support.size(); ++j )
    {
      // std::cout<<"\t遍历当前support中的j: j = "<<static_cast<int>(j)<<std::endl;
      for ( auto i = 0u; i < j; ++i )
      {
        // std::cout<<"\t\t\t遍历support中的i < "<<j<<": i = "<<i<<", 调用kitty::is_bottom_decomposable( _remainder = ";kitty::print_binary(_remainder);std::cout<<", support[i] = "<<static_cast<int>(support[i]);std::cout<<", support[j] = "<<static_cast<int>(support[j]);std::cout<<", &_remainder, false )"<<std::endl;
        if ( auto res = kitty::is_bottom_decomposable( _remainder, support[i], support[j], &_remainder, false ); res != kitty::bottom_decomposition::none )
        {
          // std::cout<<"\t\t\tafter try bottom decomposition, _remainder = ";kitty::print_binary(_remainder);std::cout<<std::endl;
          switch ( res )
          {
          default:
            assert( false );
          case kitty::bottom_decomposition::and_:
          {
            // std::cout<<"\t\t\tres 是 and_型, pis[support[i="<<static_cast<int>(i)<<"]] = _ntk.create_and( pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_and( "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
            pis[support[i]] = _ntk.create_and( pis[support[i]], pis[support[j]] );
            // std::cout<<"\t\t\tafter create_and, pis[support[i="<<static_cast<int>(i)<<"]] = "<<pis[support[i]]<<std::endl;
            break;
          }
          case kitty::bottom_decomposition::or_:
          {
            // std::cout<<"\t\t\tres 是 or_型, pis[support[i="<<static_cast<int>(i)<<"]] = _ntk.create_or( pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_or( "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
            pis[support[i]] = _ntk.create_or( pis[support[i]], pis[support[j]] );
            // std::cout<<"\t\t\tafter create_or, pis[support[i="<<static_cast<int>(i)<<"]] = "<<pis[support[i]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
            break;
          }
          case kitty::bottom_decomposition::lt_:
          {
            // std::cout<<"\t\t\tres 是 lt_型, pis[support[i="<<static_cast<int>(i)<<"]] = _ntk.create_lt( pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_lt( "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
            pis[support[i]] = _ntk.create_lt( pis[support[i]], pis[support[j]] );
            // std::cout<<"\t\t\tafter create_lt, pis[support[i="<<static_cast<int>(i)<<"]] = "<<pis[support[i]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
            break;
          }
          case kitty::bottom_decomposition::le_:
          {
            // std::cout<<"\t\t\tres 是 le_型, pis[support[i="<<static_cast<int>(i)<<"]] = _ntk.create_le( pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_le( "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
            pis[support[i]] = _ntk.create_le( pis[support[i]], pis[support[j]] );
            // std::cout<<"\t\t\tafter create_le, pis[support[i="<<static_cast<int>(i)<<"]] = "<<pis[support[i]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
            break;
          }
          case kitty::bottom_decomposition::xor_:
          {
            // std::cout<<"\t\t\tres 是 xor_型, pis[support[i="<<static_cast<int>(i)<<"]] = _ntk.create_xor( pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_xor( "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
            pis[support[i]] = _ntk.create_xor( pis[support[i]], pis[support[j]] );
            // std::cout<<"\t\t\tafter create_xor, pis[support[i="<<static_cast<int>(i)<<"]] = "<<pis[support[i]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
            break;
          }
          }
          support.erase( support.begin() + j );
          return run();
        }
      }
    }

    /* try bottom xor decomposition */
    // std::cout<<"\ttry bottom xor decomposition,support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    for ( auto j = 1u; j < support.size(); ++j )
    {
      // std::cout<<"\t\t遍历support中的j: j = "<<static_cast<int>(j)<<std::endl;
      for ( auto i = 0u; i < j; ++i )
      {
        // std::cout<<"\t\t\t遍历support中的i < "<<j<<": i = "<<i<<", 调用bottom_xor_decomposition( _remainder = ";kitty::print_binary(_remainder);std::cout<<", support[i] = "<<static_cast<int>(support[i]);std::cout<<", support[j] = "<<static_cast<int>(support[j]);std::cout<<", &_remainder )"<<std::endl;
        if ( bottom_xor_decomposition( _remainder, support[i], support[j], &_remainder ) )
        {
          // std::cout<<"\t\t\tafter try bottom xor decomposition, _reaminder = ";kitty::print_binary(_remainder);std::cout<<std::endl;
          // std::cout<<"\t\t\tpis[support[i="<<static_cast<int>(i)<<"]] = _ntk.create_xor( pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_xor( "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
          pis[support[i]] = _ntk.create_xor( pis[support[i]], pis[support[j]] );
          // std::cout<<"\t\t\tafter create_xor, pis[support[i="<<static_cast<int>(i)<<"]] = "<<pis[support[i]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
          
          // std::cout<<"\t\t\t删除support中的j = "<<j<<std::endl;
          support.erase( support.begin() + j );
          // std::cout<<"\t\t\tafter support.erase( support.begin() + j ), support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
          // std::cout<<"\t\t\t递归调用run()"<<std::endl;
          return run();
        }
      }
    }

    /* try bottom mux decomposition the method from V . Callegaro, F. S. Marranghello, M. G. Martins, R. P . Ribas and A. I. Reis, “Bottom-up disjoint-support decomposition based on cofactor and boolean difference analysis,” In ICCAD, pp. 680–687, 2015.*/
    if ( _ps.allow_mux )
    {
      for ( auto j = 0u; j < support.size(); ++j )
      {
        for ( auto i = 0u; i < support.size(); ++i )
        {
          for ( auto k = 0u; k < support.size(); ++k )
          {
            if ( ( j == i ) | ( j == k ) | ( i == k ) )
            {
              continue;
            }
            if ( bottom_mux_decomposition( _remainder, support[j], support[i], support[k], &_remainder ) )
            {
              pis[support[j]] = _ntk.create_ite( pis[support[j]], pis[support[k]], pis[support[i]] );
              if ( k > i )
              {
                support.erase( support.begin() + k );
                support.erase( support.begin() + i );
              }
              else
              {
                support.erase( support.begin() + i );
                support.erase( support.begin() + k );
              }
              return run();
            }
          }
        }
      }
    }

    /* try bottom maj decomposition */
    if ( _ps.allow_m3aj )
    {
      for ( auto j = 2u; j < support.size(); ++j )
      {
        for ( auto i = 1u; i < j; ++i )
        {
          for ( auto k = 0u; k < i; ++k )
          {
            auto stats = maj_bottom_decomposition( _remainder, support[k], support[i], support[j], &_remainder );
            if ( stats != -1 )
            {
              if ( stats == 0 )
              {
                pis[support[k]] = _ntk.create_maj( pis[support[k]], pis[support[i]], pis[support[j]] );
                support.erase( support.begin() + j );
                support.erase( support.begin() + i );
                return run();
              }
              else if ( stats == 1 )
              {
                pis[support[k]] = _ntk.create_maj( _ntk.create_not( pis[support[k]] ), pis[support[i]], pis[support[j]] );
                support.erase( support.begin() + j );
                support.erase( support.begin() + i );
                return run();
              }
              else if ( stats == 2 )
              {
                pis[support[k]] = _ntk.create_maj( pis[support[k]], _ntk.create_not( pis[support[i]] ), pis[support[j]] );
                support.erase( support.begin() + j );
                support.erase( support.begin() + i );
                return run();
              }
              else if ( stats == 3 )
              {
                pis[support[k]] = _ntk.create_maj( pis[support[k]], pis[support[i]], _ntk.create_not( pis[support[j]] ) );
                support.erase( support.begin() + j );
                support.erase( support.begin() + i );
                return run();
              }
            }
          }
        }
      }
    }

    /* can't dsd anymore*/

    if ( _ps.allow_n )
    {
      /* non-dsd part is not operated */
      // std::cout<<"\tallow_n = true, stop decomposition when func is non-dsd,support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
      std::vector<signal<Ntk>> new_pis;
      for ( auto var : support )
      {
        // std::cout<<"\t\t遍历support中的var: var = "<<static_cast<int>(var)<<std::endl;
        // std::cout<<"\t\t\tnew_pis.push_back( pis[var] = "<<pis[var]<<" ) = "<<std::endl;
        new_pis.push_back( pis[var] );
        // std::cout<<"\t\t\tafter new_pis.push_back( pis[var] ), new_pis = ";for(auto p : new_pis){std::cout<<p<<", ";}std::cout<<std::endl;
      }
      // std::cout<<"\t\t\t调用prime_large = _remainder"<<std::endl;
      auto prime_large = _remainder;
      // std::cout<<"\t\t\tafter prime_large = _remainder, prime_large = ";kitty::print_binary(prime_large);std::cout<<std::endl;

      // std::cout<<"\t\t\t调用kitty::min_base_inplace( prime_large )"<<std::endl;
      kitty::min_base_inplace( prime_large );
      // std::cout<<"\t\t\tafter kitty::min_base_inplace( prime_large ), prime_large = ";kitty::print_binary(prime_large);std::cout<<std::endl;

      // std::cout<<"\t\t\t调用prime = kitty::shrink_to( prime_large, static_cast<unsigned int>( support.size() ) )"<<std::endl;
      auto prime = kitty::shrink_to( prime_large, static_cast<unsigned int>( support.size() ) );
      // std::cout<<"\t\t\tafter prime = kitty::shrink_to( prime_large, static_cast<unsigned int>( support.size() ) ), prime = ";kitty::print_binary(prime);std::cout<<std::endl;
      // std::cout<<"\t\t\t调用_ntk.create_node( new_pis, prime )"<<std::endl;
      return _ntk.create_node( new_pis, prime );
    }
    else
    {
      /* find min support var */
      auto var_min = support[0u];
      for ( auto var : support )
      {
        const auto co00 = cofactor0( _remainder, var );
        const auto co11 = cofactor1( _remainder, var );
        s_co0 = 0;
        s_co1 = 0;
        for ( auto s_sd = 0u; s_sd < co00.num_vars(); ++s_sd )
        {
          if ( kitty::has_var( co00, s_sd ) )
          {
            s_co0 += 1;
          }
        }
        for ( auto s_sd = 0u; s_sd < co11.num_vars(); ++s_sd )
        {
          if ( kitty::has_var( co11, s_sd ) )
          {
            s_co1 += 1;
          }
        }
        int add = s_co0 + s_co1;
        if ( add < s_num )
        {
          s_num = add;
          var_min = var;
        }
      }

      /* try top mux decomposition */
      kitty::dynamic_truth_table func_mux;
      if ( _ps.allow_mux )
      {
        if ( top_mux_decomposition( _remainder, var_min, &_remainder, &func_mux ) )
        {
          support.erase( std::remove( support.begin(), support.end(), var_min ), support.end() );

          std::vector<uint8_t> support_cp_mux;
          std::vector<signal<Ntk>> pis_cp_mux;
          support_cp_mux.assign( support.begin(), support.end() );
          pis_cp_mux.assign( pis.begin(), pis.end() );

          const auto run_co0 = run();

          _remainder = func_mux;

          support.assign( support_cp_mux.begin(), support_cp_mux.end() );
          pis.assign( pis_cp_mux.begin(), pis_cp_mux.end() );

          const auto run_co1 = run();
          return _ntk.create_ite( pis[var_min], run_co1, run_co0 );
        }
      }

      /* try top maj decomposition the method from  Z. Chu, M. Soeken, Y . Xia, L. Wang and G. De Micheli, “Advanced functional decomposition using majority and its applications,” IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems, vol. 39, no. 8, pp. 1621–1634, 2019. */
      if ( _ps.allow_m3aj )
      {
        kitty::dynamic_truth_table func_maj;
        if ( maj_top_decomposition( _remainder, var_min, &_remainder, &func_maj ) )
        {
          support.erase( std::remove( support.begin(), support.end(), var_min ), support.end() );

          std::vector<uint8_t> support_cp_maj;
          std::vector<signal<Ntk>> pis_cp_maj;
          support_cp_maj.assign( support.begin(), support.end() );
          pis_cp_maj.assign( pis.begin(), pis.end() );

          const auto right = run();

          _remainder = func_maj;

          support.assign( support_cp_maj.begin(), support_cp_maj.end() );
          pis.assign( pis_cp_maj.begin(), pis_cp_maj.end() );

          const auto center = run();
          return _ntk.create_maj( pis[var_min], center, right );
        }
      }

      /* do shannon decomposition */
      const auto co0 = cofactor0( _remainder, var_min );
      const auto co1 = cofactor1( _remainder, var_min );
      support.erase( std::remove( support.begin(), support.end(), var_min ), support.end() );

      std::vector<uint8_t> support_cp;
      std::vector<signal<Ntk>> pis_cp;

      support_cp.assign( support.begin(), support.end() );
      pis_cp.assign( pis.begin(), pis.end() );

      _remainder = co0;
      const auto left = run();

      pis.assign( pis_cp.begin(), pis_cp.end() );
      support.assign( support_cp.begin(), support_cp.end() );

      _remainder = co1;
      const auto right = run();

      return _ntk.create_ite( pis[var_min], right, left );
    }
  }

private:
  int ps = 0;
  int stats;
  Ntk& _ntk;
  kitty::dynamic_truth_table _remainder;
  std::vector<uint8_t> support;
  std::vector<signal<Ntk>> pis;
  mockturtle::decomposition_flow_params const& _ps;
  int s_co0;
  int s_co1;
  int s_num = 50;
};

} // namespace detail

template<class Ntk>
signal<Ntk> dsd_detail( Ntk& ntk, kitty::dynamic_truth_table const& remainder, std::vector<signal<Ntk>> const& children, mockturtle::decomposition_flow_params& ps )
{
  static_assert( is_network_type_v<Ntk>, "Ntk is not a network type" );
  static_assert( has_create_not_v<Ntk>, "Ntk does not implement the create_not method" );
  static_assert( has_create_and_v<Ntk>, "Ntk does not implement the create_and method" );
  static_assert( has_create_or_v<Ntk>, "Ntk does not implement the create_or method" );
  static_assert( has_create_lt_v<Ntk>, "Ntk does not implement the create_lt method" );
  static_assert( has_create_le_v<Ntk>, "Ntk does not implement the create_le method" );
  static_assert( has_create_xor_v<Ntk>, "Ntk does not implement the create_xor method" );
  static_assert( has_create_maj_v<Ntk>, "Ntk does not implement the create_maj method" );
  static_assert( has_create_ite_v<Ntk>, "Ntk does not implement the create_ite method" );
  //std::cout<<"detail::dsd_impl<mockturtle::klut_network> impl( sub_klut, remainder = \"10110010010100110110111010010001\", children, ps );"<<std::endl;
  detail::dsd_impl<Ntk> impl( ntk, remainder, children, ps );
  
  //std::cout<<"call impl.run()"<<std::endl;
  return impl.run();
  
}
} // namespace mockturtle

#endif
