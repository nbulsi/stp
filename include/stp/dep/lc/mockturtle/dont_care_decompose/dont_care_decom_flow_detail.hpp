#pragma once
#include <cstdlib>
#include <iostream>
#include <kitty/constructors.hpp>
#include <kitty/dynamic_truth_table.hpp>
#include <kitty/operations.hpp>
#include <kitty/print.hpp>
#include "kitty/dc_decomposition.hpp"
#include <mockturtle/dont_care_decompose/simplify_tt_with_dc.hpp>
#include <mockturtle/dont_care_decompose/dont_care_decomp_func.hpp>
#include <kitty/dc_tt_operations_2.hpp>
#include <kitty/verdict_dc_tt_equal_and_implies2.hpp>
#include <mockturtle/mockturtle.hpp>
#include <kitty/dc_truth_table_with_constraint_2.hpp>
#include <also/flow_detail.hpp>

namespace mockturtle
{
struct dc_decomposition_flow_params
{
  bool allow_xor = false;
  bool allow_m3aj = false;
  bool allow_mux = false;
  bool allow_s = true;
  bool allow_n = false;
};

/* create truth table from hex  */
template<class Ntk>
void read_hex( std::string& hex_num, kitty::dc_truth_table& remainder, int& num, Ntk& ntk, std::vector<signal<Ntk>>& children )
{
  int var_num = 0;
  if ( hex_num.substr( 0, 2 ) == "0x" )
  {//hex_num.substr(2): 截取字符串从索引 2 开始的子串（去掉开头的0x）。
    auto size = hex_num.substr( 2 ).size() << 2;// 左移 2 位（等价于乘以 4）,也就是计算十六进制字符串对应的二进制位数
    // size >>= 1: 复合赋值运算符, 等价于 size = size >> 1（右移 1 位, 等价于除以 2 并向下取整）。
    while ( size >>= 1 )
    {
      ++var_num;//根据一个十六进制数计算该数对应的真值表的变量数
    }

    kitty::dc_truth_table tt( var_num );// 创建指定变量数量的带约束真值表: _self_tt 初始化为指定变量数的全0真值表; _dc 初始化为相同变量数的全0真值表（表示没有无关项）
    kitty::create_from_hex_string( tt._self_tt, hex_num.substr( 2 ) );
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
    kitty::dc_truth_table tt( var_num );// 创建指定变量数量的带约束真值表: _self_tt 初始化为指定变量数的全0真值表; _dc 初始化为相同变量数的全0真值表（表示没有无关项）
    kitty::create_from_hex_string( tt._self_tt, hex_num );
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
void read_binary( std::string& binary, kitty::dc_truth_table& remainder, int& num, Ntk& ntk, std::vector<signal<Ntk>>& children )
{
  auto binary_num = binary.length();
  num = 0;
  while ( binary_num > 1 )
  {
    binary_num = binary_num >> 1;// 把binary_num右移1位（等价于除以2并向下取整）
    num++;
  }
  kitty::dc_truth_table tt( num );
  kitty::create_from_binary_string( tt._self_tt, binary );
  remainder = tt;
  for ( int j = 0; j < num; j++ )
  {
    children.push_back( ntk.create_pi() );
  }
}

namespace detail 
{
template<class Ntk>
class dc_dsd_impl
{
public:
  dc_dsd_impl( Ntk& ntk, kitty::dc_truth_table const& remainder, std::vector<signal<Ntk>> const& children, mockturtle::dc_decomposition_flow_params& ps )
      : _ntk( ntk ),
        _remainder( remainder ),
        pis( children ),
        _ps( ps )
  {
    /*! 检查出_remainder中的虚变量，并将实变量写入support中，再次过程中可能会为_remainder的一些无关项进行赋值*/
    // std::cout<<"进入dc_dsd_impl的构造函数, dsd类的成员变量pis初始化为children: pis = {";for(auto p : pis){std::cout<<p<<", ";}std::cout<<"}"<<std::endl;
    // std::cout<<"遍历_remainder._self_tt的变量数: _remainder._self_tt.num_vars() = "<<_remainder._self_tt.num_vars()<<std::endl;
    for ( auto i = 0u; i < _remainder._self_tt.num_vars(); ++i )
    {
      // std::cout<<"i = "<<i<<", ";
      if ( kitty::dc_has_var( _remainder, i ) )// has_var函数检查给定真值表 tt 对应的布尔函数，是否依赖于第 var_index 个变量，即第var_index个变量分别赋值为1和0是真值表是否不同。
      {
        support.push_back( i );
        // std::cout<<"_remainder._self_tt中有变量i = "<<i<<", support.push_back( "<<i<<" )"<<std::endl;
      }
    }


    /*! 排除掉_remainder中的虚变量使得_remainder的变量数和support的大小一致*/
    // assert(support.size() <= _remainder._self_tt.num_vars() && "在dc_dsd_impl的构造函数中发生错误, support.size()不小于_remainder的变量数");
    if(support.size() < _remainder._self_tt.num_vars())
    {
      // std::cout<<"support.size() = "<<support.size()<<" < _remainder._self_tt.num_vars() = "<<_remainder._self_tt.num_vars()<<", 执行if块"<<std::endl;
      // std::cout<<"创建std::vector<signal<Ntk>>类型的变量new_pis_short"<<std::endl;
      std::vector<signal<Ntk>> new_pis_short;
      // std::cout<<"遍历support中的变量: support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
      for(auto var : support)
      {
        new_pis_short.push_back( pis[var] );
        // std::cout<<"将pis[var = "<<static_cast<int>(var)<<"] = "<<pis[var]<<"添加到new_pis_short"<<std::endl;
      }
      // std::cout<<"now new_pis_short = {";for(auto p : new_pis_short){std::cout<<p<<", ";}std::cout<<"}"<<std::endl;
      auto prime = _remainder;
      // std::cout<<"调用prime = _remainder, now prime = ";kitty::print_dc_table(prime);std::cout<<std::endl;
      kitty::dc_min_base_inplace( prime );
      // std::cout<<"调用kitty::dc_min_base_inplace( prime ), now prime = ";kitty::print_dc_table(prime);std::cout<<std::endl;
      // std::cout<<"prime = ";kitty::print_dc_table(prime);std::cout<<", new_pis_short.size() = "<<new_pis_short.size()<<std::endl;
      _remainder = kitty::dc_shrink_to( prime, static_cast<unsigned int>( new_pis_short.size() ) );
      // std::cout<<"调用_remainder = kitty::dc_shrink_to( prime, static_cast<unsigned int>( new_pis_short.size() ) ), now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
      // std::cout<<"=========================================================离开if块================================================================"<<std::endl;
    }
    

    /*! 若变量数<=4，则直接调用simplify_with_dc对无关项进行化简*/
    if(_remainder._self_tt.num_vars() <= 4 && support.size() > 0 && !is_const0(_remainder._dc)){

      auto _remainder_cp = _remainder;
      auto prime = simplify_with_dc(_remainder_cp);
      // assert((prime &  ~_remainder._dc) == _remainder._self_tt && "simplify_with_dc函数错误");
  
      _remainder._self_tt = prime;
      _remainder._dc = kitty::dynamic_truth_table(_remainder._self_tt.num_vars());
      // std::cout<<"_remainder._self_tt.num_vars() = "<<_remainder._self_tt.num_vars()<<" <= 4, 调用_remainder._self_tt = simplify_with_dc( _remainder ), now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
      
    }
    
    // std::cout<<"dc_dsd_impl的构造函数结束, support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}, pis = {";for(auto p : pis){std::cout<<p<<", ";}std::cout<<"}, _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
  }

  signal<Ntk> oridinate_run()
  {
    // std::cout<<"==================================================================进入oridinate_run方法================================================================"<<std::endl;
    mockturtle::decomposition_flow_params new_ps;
    new_ps.allow_xor = _ps.allow_xor;
    new_ps.allow_m3aj = _ps.allow_m3aj;
    new_ps.allow_mux = _ps.allow_mux;
    new_ps.allow_s = _ps.allow_s;
    new_ps.allow_n = _ps.allow_n;
    
    // std::cout<<"now support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    // std::cout<<"now pis = {";for(auto p : pis){std::cout<<p<<", ";}std::cout<<"}"<<std::endl;
    // std::cout<<"now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
    
    std::vector<signal<Ntk>> new_pis;
    for(size_t i = 0; i <support.size(); i++){
      new_pis.push_back( pis[support[i]] );
    }
    for(auto pi : pis){
      if(std::find(new_pis.begin(), new_pis.end(), pi) == new_pis.end()){
        new_pis.push_back( pi );
      }
    }


    // std::cout<<"创建detail::dsd_impl<Ntk>类型的变量impl: detail::dsd_impl<Ntk> impl( _ntk, _remainder._self_tt, new_pis, new_ps )"<<std::endl;
    detail::dsd_impl<Ntk> impl( _ntk, _remainder._self_tt, new_pis, new_ps );

    // std::cout<<"调用impl.run()"<<std::endl;
    auto res = impl.run();
    // std::cout<<"返回res = "<<res<<std::endl;
    // std::cout<<"==================================================================离开oridinate_run方法================================================================"<<std::endl;
    return res;
  }

  signal<Ntk> run()
  {
    // std::cout<<"进入dc_dsd_impl的run方法";std::cout<<"now support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}, pis = {";for(auto p : pis){std::cout<<p<<", ";}std::cout<<"}, _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;

    /*! projection case */
    if ( support.size() < 1u )
    {
      // assert(_remainder._self_tt._num_vars == 0 && "在run()方法的开始处, support.size() = 0 但 _remainder 的长度不是1");
      if(is_const0(_remainder._self_tt)){
        std::cout<<"support.size()为 0 且 _remainder._self_tt为全0, 返回_ntk.get_constant( false )"<<std::endl;
        return _ntk.get_constant( false );
      }
      else{
        std::cout<<"support.size()为 0 且 _remainder._self_tt不为全0, 返回_ntk.get_constant( true )"<<std::endl;
        return _ntk.get_constant( true );
      }
    }

    if(is_const0(_remainder._dc)){
      // std::cout<<"_remainder._dc是全0, 返回oridinate_run()"<<std::endl;
      return oridinate_run();
    }

    /*! 排除掉support中_remainder中的虚变量*/
    std::vector<uint8_t> need_remove_in_support;
    for ( size_t i = 0; i < support.size(); ++i )
    {
      // std::cout<<"\t遍历当前support中的第i个变量: i = "<<i<<", support[i] = "<<static_cast<int>(support[i])<<std::endl;
      if ( kitty::dc_has_var( _remainder, i ) )
      {
        // std::cout<<"\t\tsupport中的第i个变量: i = "<<i<<", support[i] = "<<static_cast<int>(support[i])<<"在_remainder._self_tt中, 继续"<<std::endl;
        continue;
      }
      else
      {

        // std::cout<<"\t\tsupport中的第i个变量: i = "<<i<<"不在_remainder._self_tt的变量中, 添加到need_remove_in_support中"<<std::endl;
        need_remove_in_support.push_back( support[i] );
      }
    }
    for(auto var : need_remove_in_support)
    {
      // std::cout<<"\t遍历need_remove_in_support中的变量: var = "<<static_cast<uint8_t>(var)<<std::endl;
      // std::cout<<"\t\t删除support中的var = "<<static_cast<uint8_t>(var)<<std::endl;
      support.erase( std::remove( support.begin(), support.end(), static_cast<uint8_t>(var) ), support.end() );
      // std::cout<<"\t\tafter support.erase( std::remove( support.begin(), support.end(), static_cast<uint8_t>(var) ), support.end() ), support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    }
    // std::cout<<"\tnow support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;

    /*! 删除掉_remainder中的虚变量使得_remainder的变量数和support的大小一致*/
    if(_remainder._self_tt.num_vars() > support.size()){
      auto prime_large = _remainder;
      // std::cout<<"\t\t调用prime_large = _remainder, now prime_large = ";kitty::print_dc_table(prime_large);std::cout<<std::endl;

      kitty::dc_min_base_inplace( prime_large );
      // std::cout<<"\t\t调用kitty::dc_min_base_inplace( prime_large ), now prime_large = ";kitty::print_dc_table(prime_large);std::cout<<std::endl;

      // std::cout<<"prime_large = ";kitty::print_dc_table(prime_large);std::cout<<", support.size() = "<<support.size()<<std::endl;
      _remainder = kitty::dc_shrink_to( prime_large, static_cast<unsigned int>( support.size() ) );
      // std::cout<<"\t\t调用_remainder = kitty::dc_shrink_to( prime_large, static_cast<unsigned int>( support.size() ) ), now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;

    }

    
    if ( kitty::verdict_all_0_op( _remainder ) )// 是否是全0
    {
      // std::cout<<"\t_remainder=";kitty::print_dc_table(_remainder);std::cout<<"是全0"<<std::endl;
      return _ntk.get_constant( false );
    }

    if ( kitty::verdict_all_1_op( _remainder ) )// 是否是全1
    {
      // std::cout<<"\t_remainder=";kitty::print_dc_table(_remainder);std::cout<<"是全1"<<std::endl;
      return _ntk.get_constant( true );
    }


    if ( support.size() == 1u )
    {
      // std::cout<<"\tsupport = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"},support.size() = "<<support.size()<<"==1u"<<std::endl;
      auto var = _remainder.construct();//创建一个变量数和_remainder相同的真值表并返回, 其中_self_tt和_dc初始化为全0真值表
      kitty::create_nth_var( var._self_tt, 0 );
      if ( kitty::verdict_equals_op(_remainder,var) )
      {
        // std::cout<<"\t\t_remainder=";kitty::print_dc_table(_remainder);std::cout<<"和var=";kitty::print_dc_table(var);std::cout<<"相等, 直接返回pis[support.front()] = pis["<<static_cast<int>(support.front())<<"] = "<<pis[support.front()]<<std::endl;
        //abort();
        return pis[support.front()];
      }
      else
      {
        // std::cout<<"\t\t_remainder=";kitty::print_dc_table(_remainder);std::cout<<"和var=";kitty::print_dc_table(var);std::cout<<"不相等"<<std::endl;
        if ( const_verdict_negate_op(_remainder, var) == false )
        {
          fmt::print( "remainder = {}, vars = {}\n", kitty::to_binary( _remainder._self_tt ), _remainder.num_vars() );
          // assert( false && "const_verdict_negate_op(_remainder, var) == false, dont_care_decom_flow_detail.hpp line 298");
        }
        // std::cout<<"\t\t返回_ntk.create_not( pis[support.front()] ) = _ntk.create_not( pis["<<static_cast<int>(support.front())<<"] ) = ntk.create_not( "<<pis[support.front()]<<" ) "<<std::endl;
        return _ntk.create_not( pis[support.front()] );
      }
    }

    if ( support.size() == 0u )
    {
      if(is_const0(_remainder._self_tt)){
        // std::cout<<"support.size()为 0 且 _remainder._self_tt为全0, 返回_ntk.get_constant( false )"<<std::endl;
        return _ntk.get_constant( false );
      }
      else{
        // std::cout<<"support.size()为 0 且 _remainder._self_tt不为全0, 返回_ntk.get_constant( true )"<<std::endl;
        return _ntk.get_constant( true );
      }
    }

    /*! decomposition stops when the number of variables <= 4 */
    if ( _ps.allow_s )
    {
      // std::cout<<"\tallow_s = true, supports = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;

      if ( kitty::verdict_all_0_op( _remainder ) )// 是否是全0
      {
        // std::cout<<"\t_remainder=";kitty::print_dc_table(_remainder);std::cout<<"是全0"<<std::endl;
        return _ntk.get_constant( false );
      }

      if ( kitty::verdict_all_1_op( _remainder ) )// 是否是全1
      {
        // std::cout<<"\t_remainder=";kitty::print_dc_table(_remainder);std::cout<<"是全1"<<std::endl;
        return _ntk.get_constant( true );
      }

      if ( support.size() <= 4u )
      {
        // std::cout<<"\t\tsupport.size() = "<<support.size()<<"<=4u, stop decomposition"<<std::endl;
        std::vector<signal<Ntk>> new_pis_short;
        for ( size_t i = 0; i < support.size(); ++i )
        {
            // std::cout<<"\t\t\tsupport中的第i个变量: i = "<<i<<", support[i] = "<<static_cast<int>(support[i])<<", 将pis[support["<<i<<"]] = "<<static_cast<int>(pis[support[i]])<<"添加到new_pis_short"<<std::endl;
            new_pis_short.push_back( pis[support[i]] );
          // std::cout<<"\t\t\tnew_pis_short = {";for(auto p : new_pis_short){std::cout<<p<<", ";}std::cout<<"}"<<std::endl;
        }
        
        auto _remainder_cp = _remainder;
        auto prime = simplify_with_dc(_remainder_cp);
        // assert((prime &  ~_remainder._dc) == _remainder._self_tt && "simplify_with_dc函数错误");
        // std::cout<<"\t\t调用prime = simplify_with_dc( _remainder ), now prime = ";kitty::print_binary(prime);std::cout<<std::endl;

        auto res = _ntk.create_node( new_pis_short, prime );
        // std::cout<<"\t\t返回_ntk.create_node( new_pis_short = ";for(auto p : new_pis_short){std::cout<<p<<", ";}std::cout<<", prime = ";kitty::print_binary(prime);std::cout<<" ) = "<<res<<std::endl;

        // std::vector<kitty::dynamic_truth_table> xs;
        // _ntk.foreach_fanin( _ntk.get_node( res ), 
        //                     [&]( auto const& f, auto i ) {
        //                       xs.emplace_back(new_pis_short.size());
        //                       kitty::create_nth_var( xs[i], static_cast<unsigned int>(i) );
        //                       std::cout<<"xs["<<i<<"] = ";kitty::print_binary(xs[i]);std::cout<<std::endl;
        //                     } );
        // const auto sim_res = _ntk.compute( _ntk.get_node( res ), xs.begin(), xs.end() );
        // std::cout<<"\t\tres = ";kitty::print_binary(sim_res);std::cout<<std::endl;

        return res;
      }
    }

  
    /*! try top decomposition */
    // std::cout<<"\ttry top decomposition,support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    for ( size_t i = 0; i < support.size(); ++i )
    { 
      // std::cout<<"\t遍历support中的第i个变量: i = "<<i<<", support[i] = "<<static_cast<int>(support[i])<<std::endl;
      // std::cout<<"\t\t调用kitty::dc_is_top_decomposable( _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", i = "<<i;std::cout<<", &_remainder, _ps.allow_xor("<<_ps.allow_xor<<") )"<<std::endl;
      if ( auto res = kitty::dc_is_top_decomposable( _remainder, i, &_remainder, false );
           res != kitty::dc_top_decomposition::none )
      {

        // std::cout<<"\t\tafter kitty::dc_is_top_decomposable, _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
        auto left = pis[support[i]];
        // std::cout<<"\t\tleft = pis[support[i = "<<i<<"]] = "<<" = "<<left<<std::endl;
        auto delete_var = support[i];
        // std::cout<<"\t\tdelete_var = support[i] = "<<static_cast<int>(support[i])<<std::endl;
        // std::cout<<"\t\t删除support中的第i个变量: i = "<<i<<", delete_var = "<<static_cast<int>(delete_var)<<std::endl;
        support.erase( std::remove( support.begin(), support.end(), delete_var ), support.end() );

        auto prime_large_tmp = _remainder;
        // std::cout<<"\t\t调用prime_large_tmp = _remainder, now prime_large_tmp = ";kitty::print_dc_table(prime_large_tmp);std::cout<<std::endl;

        kitty::dc_min_base_inplace( prime_large_tmp );
        // std::cout<<"\t\t调用kitty::dc_min_base_inplace( prime_large_tmp ), now prime_large_tmp = ";kitty::print_dc_table(prime_large_tmp);std::cout<<std::endl;

        // std::cout<<"prime_large = ";kitty::print_dc_table(prime_large_tmp);std::cout<<", support.size() = "<<support.size()<<std::endl;
        _remainder = kitty::dc_shrink_to( prime_large_tmp, static_cast<unsigned int>( support.size() ) );
        // std::cout<<"\t\t调用_remainder = kitty::dc_shrink_to( prime_large, static_cast<unsigned int>( support.size() ) ), now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;


        // std::cout<<"\t\t递归调用 right = run()"<<std::endl;
        const auto right = run();
        // std::cout<<"\t\tafter run(), right = "<<right<<std::endl;
        switch ( res )
        {
          default:
            //assert( false );
          case kitty::dc_top_decomposition::and_:
          {
            // std::cout<<"!!!!!!has dc top decomposition now pis = {";for(auto p : pis){std::cout<<p<<", ";}std::cout<<"}"<<std::endl;
            auto res_now = _ntk.create_and( left, right );
            // std::cout<<"res 是 dc_and_型, 返回_ntk.create_and( left = "<<left<<", right = "<<right<<" ) = "<<res_now<<std::endl;
            //abort();
            return res_now;
          }
          
          case kitty::dc_top_decomposition::or_:
          {
            auto res_now = _ntk.create_or( left, right );
            // std::cout<<"\t\t!!!!!!has dc top decomposition res 是 or_型, 返回_ntk.create_or( pis[support[i]] = "<<pis[support[i]]<<", right = "<<right<<" ) = "<<res_now<<std::endl;
            return res_now;
          }
          
          
          case kitty::dc_top_decomposition::lt_:
          {
            auto res_now = _ntk.create_lt( left, right );
            // std::cout<<"\t\tres 是 lt_型, 返回_ntk.create_lt( pis[support[i]] = "<<pis[support[i]]<<", right = "<<right<<" ) = "<<res_now<<std::endl;
            return res_now; 
          }
          case kitty::dc_top_decomposition::le_:
          {
            auto res_now = _ntk.create_le( left, right );
            // std::cout<<"\t\tres 是 le_型, 返回_ntk.create_le( pis[support[i]] = "<<pis[support[i]]<<", right = "<<right<<" ) = "<<res_now<<std::endl;
            return res_now;
          }
            
          
          case kitty::dc_top_decomposition::xor_:
          {
            auto res_now = _ntk.create_xor( pis[support[i]], right );
            // std::cout<<"\t\tres 是 xor_型, 返回_ntk.create_xor( pis[support[i]] = "<<pis[support[i]]<<", right = "<<right<<" ) = "<<res_now<<std::endl;
            return res_now;
          }
        }
      }
    }
    

    // auto _remainder_cp = _remainder;
    // auto prime = simplify_with_dc(_remainder_cp);
    // assert((prime &  ~_remainder._dc) == _remainder._self_tt && "simplify_with_dc函数错误");

    // _remainder._self_tt = prime;
    // _remainder._dc = kitty::dynamic_truth_table(_remainder._self_tt.num_vars());
    // return oridinate_run();
    

    /*! try bottom decomposition */
    // std::cout<<"\ttry bottom decomposition,support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    for ( auto j = 1u; j < support.size(); ++j )
    {
      // std::cout<<"\t\t遍历support中的j: j = "<<j<<std::endl;
      for ( auto i = 0u; i < j; ++i )
      {
        // std::cout<<"\t\t\t遍历support中的i < "<<j<<": i = "<<i<<", 调用kitty::is_bottom_decomposable( _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", support[i] = "<<static_cast<int>(support[i]);std::cout<<", support[j] = "<<static_cast<int>(support[j]);std::cout<<", &_remainder, false )"<<std::endl;
        if ( auto res = kitty::is_bottom_decomposable( _remainder, i, j, &_remainder, false ); res != kitty::dc_bottom_decomposition::none )
        {
          // std::cout<<"\t\t\tafter try bottom decomposition, _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
          switch ( res )
          {
            default:
              //assert( false );
            case kitty::dc_bottom_decomposition::and_:
            {
              // std::cout<<"\t\t\tres 是 dc_bottom_and_型, pis[support[i="<<static_cast<int>(i)<<"]] = _ntk.create_and( pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_and( "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
              pis[support[i]] = _ntk.create_and( pis[support[i]], pis[support[j]] );
              // std::cout<<"\t\t\tafter create_and, pis[support[i="<<static_cast<int>(i)<<"]] = "<<pis[support[i]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
              break;
            }
            case kitty::dc_bottom_decomposition::or_:
            {
              // std::cout<<"\t\t\tres 是 dc_bottom_or_型, pis[support[i="<<static_cast<int>(i)<<"]] = _ntk.create_or( pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_or( "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
              pis[support[i]] = _ntk.create_or( pis[support[i]], pis[support[j]] );
              break;
            }
            case kitty::dc_bottom_decomposition::lt_:
            {
              // std::cout<<"\t\t\tres 是 dc_bottom_lt_型, pis[support[i="<<static_cast<int>(i)<<"]] = _ntk.create_lt( pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_lt( "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
              pis[support[i]] = _ntk.create_lt( pis[support[i]], pis[support[j]] );
              // std::cout<<"\t\t\tafter create_lt, pis[support[i="<<static_cast<int>(i)<<"]] = "<<pis[support[i]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
              break;
            }
            case kitty::dc_bottom_decomposition::le_:
            {
              // std::cout<<"\t\t\tres 是 dc_bottom_le_型, pis[support[i="<<static_cast<int>(i)<<"]] = _ntk.create_le( pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_le( "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
              pis[support[i]] = _ntk.create_le( pis[support[i]], pis[support[j]] );
              // std::cout<<"\t\t\tafter create_le, pis[support[i="<<static_cast<int>(i)<<"]] = "<<pis[support[i]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
              break;         
            }
            case kitty::dc_bottom_decomposition::xor_:
            {
              // std::cout<<"\t\t\tres 是 dc_bottom_xor_型, pis[support[i="<<static_cast<int>(i)<<"]] = _ntk.create_xor( pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_xor( "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
              pis[support[i]] = _ntk.create_xor( pis[support[i]], pis[support[j]] );
              // std::cout<<"\t\t\tafter create_xor, pis[support[i="<<static_cast<int>(i)<<"]] = "<<pis[support[i]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
              break;
            }
            
          }

          assert(const_dc_has_var(_remainder, i) && "错误, _remainder中没有变量i, in line 619");
          assert(~const_dc_has_var(_remainder, j) && "错误, _remainder中有变量j, in line 620");

          std::vector<uint8_t> support_remainder;
          for ( auto k = 0u; k < _remainder._self_tt.num_vars(); ++k )
          {
            // std::cout<<"k = "<<k<<", ";
            if ( kitty::dc_has_var( _remainder, k ) )
            {
              support_remainder.push_back( support[k] );
              // std::cout<<"_remainder中有变量k = "<<k<<", support_remainder.push_back( support[k = "<<k<<" ] = "<<static_cast<unsigned int>(support[k])<<")"<<std::endl;
            }
            // else
            // {
            //   std::cout<<"_remainder中没有变量k = "<<k<<", support[k = "<<k<<" ] = "<<static_cast<unsigned int>(support[k])<<"不添加到support_remainder中"<<std::endl;
            //   std::cout<<"now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
            // }
          }
          // std::cout<<"now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", support_remainder = {";for(auto var : support_remainder){std::cout<<static_cast<unsigned int>(var)<<", ";}std::cout<<"}"<<std::endl;

          support.assign(support_remainder.begin(), support_remainder.end());

          auto prime_remainder = _remainder;
          // std::cout<<"\t\t调用prime_remainder = _remainder, now prime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<std::endl;
          kitty::dc_min_base_inplace( prime_remainder );
          // std::cout<<"\t\t调用kitty::dc_min_base_inplace( prime_remainder ), now prime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<std::endl;
          // std::cout<<"\t\tprime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<", support_remainder.size() = "<<support_remainder.size()<<std::endl;
          _remainder = kitty::dc_shrink_to( prime_remainder, static_cast<unsigned int>( support_remainder.size() ) );
          // std::cout<<"\t\t调用_remainder = kitty::dc_shrink_to( prime_remainder, static_cast<unsigned int>( support_remainder.size() ) ), now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;      
          // std::cout<<"\t\t\t递归调用run()"<<std::endl;
          //abort();
          return run();
        }
      }
    }  

    /*! try bottom xor decomposition 
    std::cout<<"\ttry bottom xor decomposition,support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
    assert(support.size() == _remainder._self_tt.num_vars() && "support.size() != _remainder._self_tt.num_vars() in line 657");
    for ( auto j = 1u; j < support.size(); ++j )
    {
      std::cout<<"\t\t遍历support中的j: j = "<<j<<std::endl;
      for ( auto i = 0u; i < j; ++i )
      {
        std::cout<<"\t\t\t遍历support中的i < "<<j<<": i = "<<i<<", 调用dc_bottom_xor_decomposition( _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", support[i] = "<<static_cast<int>(support[i]);std::cout<<", support[j] = "<<static_cast<int>(support[j]);std::cout<<", &_remainder )"<<std::endl;
        if ( dc_bottom_xor_decomposition( _remainder, i, j, &_remainder ) )
        {
          std::cout<<"\t\t\thas dc_bottom_xor_, after try bottom xor decomposition, _reaminder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
          std::cout<<"\t\t\tpis[support[i="<<static_cast<int>(i)<<"]] = _ntk.create_xor( pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_xor( "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
          pis[support[i]] = _ntk.create_xor( pis[support[i]], pis[support[j]] );
          std::cout<<"\t\t\tafter create_xor, pis[support[i="<<static_cast<int>(i)<<"]] = "<<pis[support[i]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
          std::vector<kitty::dynamic_truth_table> xs;
          _ntk.foreach_fanin( _ntk.get_node( pis[support[i]] ), 
                              [&]( auto const& f, auto i ) {
                                xs.emplace_back(pis.size());
                                kitty::create_nth_var( xs[i], static_cast<unsigned int>(i) );
                                std::cout<<"xs["<<i<<"] = ";kitty::print_binary(xs[i]);std::cout<<std::endl;
                              } );
          const auto pis_support_i_tt = _ntk.compute( _ntk.get_node( pis[support[i]] ), xs.begin(), xs.end() );
          std::cout<<"\t\t\tpis[support[i]]_tt = ";kitty::print_binary(pis_support_i_tt);std::cout<<std::endl;


          //assert(const_dc_has_var(_remainder, i) && "错误, _remainder中没有变量i, in line 680");
          //assert(~const_dc_has_var(_remainder, j) && "错误, _remainder中有变量j, in line 681");

          std::vector<uint8_t> support_remainder;
          for ( auto k = 0u; k < _remainder._self_tt.num_vars(); ++k )
          {
            std::cout<<"k = "<<k<<", ";
            if ( kitty::dc_has_var( _remainder, k ) )
            {
              support_remainder.push_back( support[k] );
              std::cout<<"_remainder中有变量k = "<<k<<", support_remainder.push_back( support[k = "<<k<<" ] = "<<static_cast<unsigned int>(support[k])<<")"<<std::endl;
            }
            else
            {
              std::cout<<"_remainder中没有变量k = "<<k<<", support[k = "<<k<<" ] = "<<static_cast<unsigned int>(support[k])<<"不添加到support_remainder中"<<std::endl;
              std::cout<<"now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
            }
          }
          std::cout<<"now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", support_remainder = {";for(auto var : support_remainder){std::cout<<static_cast<unsigned int>(var)<<", ";}std::cout<<"}"<<std::endl;

          support.assign(support_remainder.begin(), support_remainder.end());

          auto prime_remainder = _remainder;
          std::cout<<"\t\t调用prime_remainder = _remainder, now prime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<std::endl;
          kitty::dc_min_base_inplace( prime_remainder );
          std::cout<<"\t\t调用kitty::dc_min_base_inplace( prime_remainder ), now prime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<std::endl;
          std::cout<<"\t\tprime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<", support_remainder.size() = "<<support_remainder.size()<<std::endl;
          _remainder = kitty::dc_shrink_to( prime_remainder, static_cast<unsigned int>( support_remainder.size() ) );
          std::cout<<"\t\t调用_remainder = kitty::dc_shrink_to( prime_remainder, static_cast<unsigned int>( support_remainder.size() ) ), now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;      
          std::cout<<"\t\t\t递归调用run()"<<std::endl;
          return run();
        }
      }
    }
    */
    

    /*! try bottom mux decomposition the method from V . Callegaro, F. S. Marranghello, M. G. Martins, R. P . Ribas and A. I. Reis, “Bottom-up disjoint-support decomposition based on cofactor and boolean difference analysis,” In ICCAD, pp. 680–687, 2015.*/
    if ( false )
    {
      // std::cout<<"\tallow_mux = true,try bottom mux decomposition,support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
      // std::cout<<"\t\tsupport.size() = "<<support.size()<<std::endl;
      // assert(support.size() == _remainder._self_tt.num_vars() && "support.size() != _remainder._self_tt.num_vars() in line 722");
      for ( auto j = 0u; j < support.size(); ++j )
      {
        // std::cout<<"\t\t遍历support中的j: j = "<<j<<std::endl;
        for ( auto i = 0u; i < support.size(); ++i )
        {
          // std::cout<<"\t\t\t遍历support中的i: i = "<<i<<std::endl;
          for ( auto k = 0u; k < support.size(); ++k )
          {
            // std::cout<<"\t\t\t\t遍历support中的k: k = "<<k<<std::endl;
            if ( ( j == i ) | ( j == k ) | ( i == k ) )
            {
              // std::cout<<"\t\t\t\t\ti,j,k 三者中有两个相等, 跳过这种情况"<<std::endl;
              continue;
            }
            // std::cout<<"\t\t\t\t\t调用dc_bottom_mux_decomposition( _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", support[j] = "<<static_cast<int>(support[j]);std::cout<<", support[i] = "<<static_cast<int>(support[i]);std::cout<<", support[k] = "<<static_cast<int>(support[k]);std::cout<<", &_remainder )"<<std::endl;
            if ( dc_bottom_mux_decomposition( _remainder, j, i, k, &_remainder ) )
            {
              // std::cout<<"\t\t\t\t\taftrer dc_bottom_mux_decomposition, _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
              pis[support[j]] = _ntk.create_ite( pis[support[j]], pis[support[k]], pis[support[i]] );
              // std::cout<<"\t\t\t\t\tafter create_ite, pis[support[j]] = "<<static_cast<int>(support[j])<<", "<<"support.erase( support.begin() + k )"<<std::endl;
              // std::vector<kitty::dynamic_truth_table> xs;
              // _ntk.foreach_fanin( _ntk.get_node( pis[support[j]] ), 
              //                     [&]( auto const& f, auto i ) {
              //                       xs.emplace_back(pis.size());
              //                       kitty::create_nth_var( xs[i], static_cast<unsigned int>(i) );
              //                       std::cout<<"xs["<<i<<"] = ";kitty::print_binary(xs[i]);std::cout<<std::endl;
              //                     } );
              // const auto pis_support_j_tt = _ntk.compute( _ntk.get_node( pis[support[j]] ), xs.begin(), xs.end() );

              // assert(const_dc_has_var(_remainder, j) && "错误, _remainder中没有变量j, in line 619");
              // assert(~const_dc_has_var(_remainder, k) && "错误, _remainder中有变量k, in line 620");
              // assert(~const_dc_has_var(_remainder, i) && "错误, _remainder中有变量i, in line 620");
              
              std::vector<uint8_t> support_remainder;
              for ( auto r = 0u; r < _remainder._self_tt.num_vars(); ++r )
              {
                // std::cout<<"r = "<<r<<", ";
                if ( kitty::dc_has_var( _remainder, r ) )
                {
                  support_remainder.push_back( support[r] );
                  // std::cout<<"_remainder中有变量r = "<<r<<", support_remainder.push_back( support[r = "<<r<<" ] = "<<static_cast<unsigned int>(support[r])<<")"<<std::endl;
                }
                // else
                // {
                //   std::cout<<"_remainder中没有变量r = "<<r<<", support[k = "<<r<<" ] = "<<static_cast<unsigned int>(support[r])<<"不添加到support_remainder中"<<std::endl;
                //   std::cout<<"now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
                // }
              }
              // std::cout<<"now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", support_remainder = {";for(auto var : support_remainder){std::cout<<static_cast<unsigned int>(var)<<", ";}std::cout<<"}"<<std::endl;

              support.assign(support_remainder.begin(), support_remainder.end());

              
              auto prime_remainder = _remainder;
              // std::cout<<"\t\t调用prime_remainder = _remainder, now prime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<std::endl;
              kitty::dc_min_base_inplace( prime_remainder );
              // std::cout<<"\t\t调用kitty::dc_min_base_inplace( prime_remainder ), now prime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<std::endl;
              // std::cout<<"\t\tprime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<", support_remainder.size() = "<<support_remainder.size()<<std::endl;
              _remainder = kitty::dc_shrink_to( prime_remainder, static_cast<unsigned int>( support_remainder.size() ) );
              // std::cout<<"\t\t调用_remainder = kitty::dc_shrink_to( prime_remainder, static_cast<unsigned int>( support_remainder.size() ) ), now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;      
              // std::cout<<"\t\t\t递归调用run()"<<std::endl;

              // std::cout<<"\t\t\t\t\t递归调用run()"<<std::endl;
              return run();
            }
          }
        }
      }
    }

    /*! try bottom maj decomposition */
    if ( false )
    {
      // std::cout<<"\tallow_m3aj = true,try bottom maj decomposition,support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
      // std::cout<<"\t\tsupport.size() = "<<support.size()<<std::endl;
      for ( auto j = 2u; j < support.size(); ++j )
      {
        // std::cout<<"\t\t遍历support中的j: j = "<<j<<std::endl;
        for ( auto i = 1u; i < j; ++i )
        {
          // std::cout<<"\t\t\t遍历support中的i < "<<j<<": i = "<<i<<std::endl;
          for ( auto k = 0u; k < i; ++k )
          {
            // std::cout<<"\t\t\t\t遍历support中的k: k = "<<k<<std::endl;
            // std::cout<<"\t\t\t\t\t调用dc_maj_bottom_decomposition( _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", support[k] = "<<static_cast<int>(support[k]);std::cout<<", support[i] = "<<static_cast<int>(support[i]);std::cout<<", support[j] = "<<static_cast<int>(support[j]);std::cout<<", &_remainder )"<<std::endl;
            auto stats = dc_maj_bottom_decomposition( _remainder, k, i, j, &_remainder );
            // std::cout<<"\t\t\t\t\tafter dc_maj_bottom_decomposition, _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", stats = "<<stats<<std::endl;
            if ( stats != -1 )
            {
              if ( stats == 0 )
              {
                // std::cout<<"\t\t\t\t\tstats = 0, pis[support[k="<<static_cast<int>(k)<<"]] = _ntk.create_maj( pis[support[k="<<static_cast<int>(k)<<"]], pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_maj( "<<pis[support[k]]<<", "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
                pis[support[k]] = _ntk.create_maj( pis[support[k]], pis[support[i]], pis[support[j]] );
                // std::cout<<"\t\t\t\t\tafter create_maj, pis[support[k="<<static_cast<int>(k)<<"]] = "<<pis[support[k]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
                support.erase( support.begin() + j );
                support.erase( support.begin() + i );
                // std::cout<<"\t\t\t\t\t删除support中的j = "<<j<<", i = "<<i<<", now support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
                // std::cout<<"\t\t\t\t\t递归调用run()"<<std::endl;
                return run();
              }
              else if ( stats == 1 )
              {
                // std::cout<<"\t\t\t\t\tstats = 1, pis[support[k="<<static_cast<int>(k)<<"]] = _ntk.create_maj( _ntk.create_not( pis[support[k="<<static_cast<int>(k)<<"]] ), pis[support[i="<<static_cast<int>(i)<<"]], pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_maj( "<<_ntk.create_not( pis[support[k]] )<<", "<<pis[support[i]]<<", "<<pis[support[j]]<<" )"<<std::endl;
                pis[support[k]] = _ntk.create_maj( _ntk.create_not( pis[support[k]] ), pis[support[i]], pis[support[j]] );
                // std::cout<<"\t\t\t\t\tafter create_maj, pis[support[k="<<static_cast<int>(k)<<"]] = "<<pis[support[k]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
                support.erase( support.begin() + j );
                support.erase( support.begin() + i );
                // std::cout<<"\t\t\t\t\t删除support中的j = "<<j<<", i = "<<i<<", now support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
                // std::cout<<"\t\t\t\t\t递归调用run()"<<std::endl;
                return run();
              }
              else if ( stats == 2 )
              {
                // std::cout<<"\t\t\t\t\tstats = 2, pis[support[k="<<static_cast<int>(k)<<"]] = _ntk.create_maj( pis[support[k="<<static_cast<int>(k)<<"]], _ntk.create_not( pis[support[i="<<static_cast<int>(i)<<"]] ), pis[support[j="<<static_cast<int>(j)<<"]] ) = _ntk.create_maj( "<<pis[support[k]]<<", "<<_ntk.create_not( pis[support[i]] )<<", "<<pis[support[j]]<<" )"<<std::endl;
                pis[support[k]] = _ntk.create_maj( pis[support[k]], _ntk.create_not( pis[support[i]] ), pis[support[j]] );
                // std::cout<<"\t\t\t\t\tafter create_maj, pis[support[k="<<static_cast<int>(k)<<"]] = "<<pis[support[k]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
                support.erase( support.begin() + j );
                support.erase( support.begin() + i );
                // std::cout<<"\t\t\t\t\t删除support中的j = "<<j<<", i = "<<i<<", now support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
                // std::cout<<"\t\t\t\t\t递归调用run()"<<std::endl;
                return run();
              }
              else if ( stats == 3 )
              {
                // std::cout<<"\t\t\t\t\tstats = 3, pis[support[k="<<static_cast<int>(k)<<"]] = _ntk.create_maj( pis[support[k="<<static_cast<int>(k)<<"]], pis[support[i="<<static_cast<int>(i)<<"]], _ntk.create_not( pis[support[j="<<static_cast<int>(j)<<"]] ) ) = _ntk.create_maj( "<<pis[support[k]]<<", "<<pis[support[i]]<<", "<<_ntk.create_not( pis[support[j]] )<<" )"<<std::endl;
                pis[support[k]] = _ntk.create_maj( pis[support[k]], pis[support[i]], _ntk.create_not( pis[support[j]] ) );
                // std::cout<<"\t\t\t\t\tafter create_maj, pis[support[k="<<static_cast<int>(k)<<"]] = "<<pis[support[k]]<<", "<<"support.erase( support.begin() + j )"<<std::endl;
                support.erase( support.begin() + j );
                support.erase( support.begin() + i );
                // std::cout<<"\t\t\t\t\t删除support中的j = "<<j<<", i = "<<i<<", now support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
                // std::cout<<"\t\t\t\t\t递归调用run()"<<std::endl;
                return run();
              }
            }
          }
        }
      }
    }

    /*! can't dsd anymore*/

    if ( _ps.allow_n )// if _ps.allow_n = true , stop decomposition when func is non-dsd
    {

      // std::cout<<"\tallow_n = true, stop decomposition when func is non-dsd,support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
      std::vector<signal<Ntk>> new_pis;
      for ( auto var : support )
      {
        // std::cout<<"\t\t遍历support中的var: var = "<<static_cast<int>(var)<<std::endl;
        // std::cout<<"\t\t\tnew_pis.push_back( pis[var] = "<<pis[var]<<" ) = "<<std::endl;
        new_pis.push_back( pis[var] );
        // std::cout<<"\t\t\tafter new_pis.push_back( pis[var] ), new_pis = ";for(auto p : new_pis){std::cout<<p<<", ";}std::cout<<std::endl;
      }
      // std::cout<<"\t\t\t调用simplify_with_dc( _remainder = ";kitty::print_dc_table(_remainder);std::cout<<")"<<std::endl;
      auto prime_large = simplify_with_dc(_remainder);
      // std::cout<<"\t\t\tafter simplify_with_dc, prime_large = ";kitty::print_binary(prime_large);std::cout<<std::endl;
      
      // std::cout<<"\t\t\t调用kitty::min_base_inplace( prime_large )"<<std::endl;
      kitty::min_base_inplace( prime_large );
      // std::cout<<"\t\t\tafter kitty::min_base_inplace( prime_large ), prime_large = ";kitty::print_binary(prime_large);std::cout<<std::endl;

      // std::cout<<"\t\t\t调用kitty::shrink_to( prime_large, static_cast<unsigned int>( support.size() ) )"<<std::endl;
      auto prime = kitty::shrink_to( prime_large, static_cast<unsigned int>( support.size() ) );
      // std::cout<<"\t\t\tafter kitty::shrink_to( prime_large, static_cast<unsigned int>( support.size() ) ), prime = ";kitty::print_binary(prime);std::cout<<std::endl;
      // std::cout<<"\t\t\t调用_ntk.create_node( new_pis, prime )"<<std::endl;
      auto result = _ntk.create_node( new_pis, prime );
      // std::cout<<"\t\t\tresult = _ntk.create_node( new_pis, prime ) = "<<result<<", return result"<<std::endl;
      return result;
    }
    else
    {
      // std::cout<<"\tallow_n = false, continue decomposition, support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}, _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
      // assert(support.size() == _remainder._self_tt.num_vars() && "before shannon decomposition, support.size() != _remainder._self_tt.num_vars()");
      // std::cout<<"==============================================================开始寻找var_min=============================================================="<<std::endl;
      auto var_min = 0;
      // std::cout<<"\t\tvar_min =0 "<<std::endl;
      for ( size_t i = 0; i < support.size(); ++i )
      {
        // std::cout<<"\t\t遍历support中的第i个变量: i = "<<i<<", support[i] = "<<static_cast<int>(support[i])<<std::endl;
        // std::cout<<"\t\t\t调用 co00 = dc_cofactor0( _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", i = "<<i;std::cout<<")"<<std::endl;
        auto co00 = dc_cofactor0( _remainder, i );
        // std::cout<<"\t\t\tco00 = ";kitty::print_dc_table(co00);std::cout<<std::endl;
        // std::cout<<"\t\t\t调用 co11 = dc_cofactor1( _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", i = "<<i;std::cout<<")"<<std::endl;
        auto co11 = dc_cofactor1( _remainder, i );
        // std::cout<<"\t\t\tco11 = ";kitty::print_dc_table(co11);std::cout<<std::endl;
        s_co0 = 0;
        s_co1 = 0;
        // std::cout<<"\t\t\t将成员变量s_co0和s_co1初始化为0"<<std::endl;

        // std::cout<<"\t\t\t\t用s_sd遍历co00中的变量数: co00._self_tt.num_vars() = "<<co00._self_tt.num_vars()<<std::endl;
        for ( auto s_sd = 0u; s_sd < co00._self_tt.num_vars(); ++s_sd )
        {
          // std::cout<<"\t\t\t\t\t变量s_sd = "<<s_sd<<", 调用kitty::const_dc_has_var( co00, s_sd )"<<std::endl;
          if ( kitty::dc_has_var( co00, s_sd ) )
          {
            s_co0 += 1;
            // std::cout<<"\t\t\t\t\t\tkitty::const_dc_has_var( co00, s_sd ) == true, s_co0 += 1, now s_co0 = "<<s_co0<<std::endl;
          }
          // else{
          //   std::cout<<"\t\t\t\t\t\tkitty::const_dc_has_var( co00, s_sd ) == false, 不添加到s_co0中"<<std::endl;
          // }
        }
        // std::cout<<"\t\t\t\t用s_sd遍历co11中的变量数: co11._self_tt.num_vars() = "<<co11._self_tt.num_vars()<<std::endl;
        for ( auto s_sd = 0u; s_sd < co11._self_tt.num_vars(); ++s_sd )
        {
          // std::cout<<"\t\t\t\t\t变量s_sd = "<<s_sd<<", 调用kitty::dc_has_var( co11, s_sd )"<<std::endl;
          if ( kitty::dc_has_var( co11, s_sd ) )
          {
            s_co1 += 1;
            // std::cout<<"\t\t\t\t\t\tkitty::const_dc_has_var( co11, s_sd ) == true, s_co1 += 1, now s_co1 = "<<s_co1<<std::endl;
          }
          // else{
          //   std::cout<<"\t\t\t\t\t\tkitty::const_dc_has_var( co11, s_sd ) == false, 不添加到s_co1中"<<std::endl;
          // }
        }
        // std::cout<<"\t\t\t\ts_co0 = "<<s_co0<<", s_co1 = "<<s_co1<<std::endl;
        int add = s_co0 + s_co1;
        // std::cout<<"\t\t\t\tadd = s_co0 + s_co1 = "<<add<<std::endl;
        if ( add < s_num )
        {
          // std::cout<<"\t\t\t\t\tadd < s_num, s_num = add = "<<add<<std::endl;
          s_num = add;
          var_min = i;
          // std::cout<<"\t\t\t\t\tvar_min = i = "<<i<<std::endl;
        }
      }


      // new top_mux_decomposition
      kitty::dc_truth_table func_mux;
      if ( false )
      {
        // std::cout<<"\tallow_mux = true, try top mux decomposition, var_min = "<<static_cast<int>(var_min)<<"support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
        // std::cout<<"\t\t调用 dc_top_mux_decomposition( _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", var_min = "<<static_cast<int>(var_min);std::cout<<", &_remainder, &func_mux )"<<std::endl;
        if ( dc_top_mux_decomposition( _remainder, var_min, &_remainder, &func_mux ) )
        {
          auto sel = pis[support[var_min]];
          std::vector<uint8_t> support_remainder;
          for ( auto i = 0u; i < _remainder._self_tt.num_vars(); ++i )
          {
            // std::cout<<"i = "<<i<<", ";
            if ( kitty::dc_has_var( _remainder, i ) )
            {
              support_remainder.push_back( support[i] );
              // std::cout<<"_remainder中有变量i = "<<i<<", support_remainder.push_back( support[i = "<<i<<" ] = "<<static_cast<unsigned int>(support[i])<<")"<<std::endl;
            }
            // else
            // {
            //   std::cout<<"_remainder中没有变量i = "<<i<<", support[i = "<<i<<" ] = "<<static_cast<unsigned int>(support[i])<<"不添加到support_remainder中"<<std::endl;
            //   std::cout<<"now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
            // }
          }

          std::vector<uint8_t> support_func_mux;
          for ( auto i = 0u; i < func_mux._self_tt.num_vars(); ++i )
          {
            // std::cout<<"i = "<<i<<", ";
            if ( kitty::dc_has_var( func_mux, i ) )
            {
              support_func_mux.push_back( support[i] );
              // std::cout<<"func_mux中有变量i = "<<i<<", support_func_mux.push_back( support[i = "<<i<<" ] = "<<static_cast<unsigned int>(support[i])<<")"<<std::endl;
            }
            // else
            // {
            //   std::cout<<"func_mux中没有变量i = "<<i<<", support[i = "<<i<<" ] = "<<static_cast<unsigned int>(support[i])<<"不添加到support_func_mux中"<<std::endl;
            //   std::cout<<"now func_mux = ";kitty::print_dc_table(func_mux);std::cout<<std::endl;
            // }
          }
          // std::cout<<"now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", support_remainder = {";for(auto var : support_remainder){std::cout<<static_cast<unsigned int>(var)<<", ";}std::cout<<"}"<<std::endl;
          // std::cout<<"now func_mux = ";kitty::print_dc_table(func_mux);std::cout<<", support_func_mux = {";for(auto var : support_func_mux){std::cout<<static_cast<unsigned int>(var)<<", ";}std::cout<<"}"<<std::endl;

          auto prime_remainder = _remainder;
          // std::cout<<"\t\t调用prime_remainder = _remainder, now prime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<std::endl;
          kitty::dc_min_base_inplace( prime_remainder );
          // std::cout<<"\t\t调用kitty::dc_min_base_inplace( prime_remainder ), now prime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<std::endl;
          // std::cout<<"\t\tprime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<", support_remainder.size() = "<<support_remainder.size()<<std::endl;
          _remainder = kitty::dc_shrink_to( prime_remainder, static_cast<unsigned int>( support_remainder.size() ) );
          // std::cout<<"\t\t调用_remainder = kitty::dc_shrink_to( prime_remainder, static_cast<unsigned int>( support.size() ) ), now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;

          auto prime_func_mux = func_mux;
          // std::cout<<"\t\t调用prime_func_mux = func_mux, now prime_func_mux = ";kitty::print_dc_table(prime_func_mux);std::cout<<std::endl;
          kitty::dc_min_base_inplace( prime_func_mux );
          // std::cout<<"\t\t调用kitty::dc_min_base_inplace( prime_func_mux ), now prime_func_mux = ";kitty::print_dc_table(prime_func_mux);std::cout<<std::endl;
          // std::cout<<"\t\tprime_func_mux = ";kitty::print_dc_table(prime_func_mux);std::cout<<", support_func_mux.size() = "<<support_func_mux.size()<<std::endl;
          func_mux = kitty::dc_shrink_to( prime_func_mux, static_cast<unsigned int>( support_func_mux.size() ) );
          // std::cout<<"\t\t调用func_mux = kitty::dc_shrink_to( prime_func_mux, static_cast<unsigned int>( support.size() ) ), now func_mux = ";kitty::print_dc_table(func_mux);std::cout<<std::endl;

          
          std::vector<signal<Ntk>> pis_cp;
          support.assign( support_remainder.begin(), support_remainder.end() );
          // std::cout<<"将support_remainder复制到support中"<<std::endl;
          pis_cp.assign( pis.begin(), pis.end() );// std::cout<<"\t\t创建pis_cp并将现在的pis复制到pis_cp中"<<std::endl;
          // std::cout<<"\t\tnow support_remainder = {";for(auto s : support_remainder){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
          // std::cout<<"\t\tnow pis_cp = {";for(auto p : pis_cp){std::cout<<p<<", ";}std::cout<<"}"<<std::endl;

          const auto run_remainder = run();
          // std::cout<<"\t\t递归调用run_remainder = run(), now run_remainder = "<<run_remainder<<std::endl;
          
          support.assign( support_func_mux.begin(), support_func_mux.end() );
          pis.assign( pis_cp.begin(), pis_cp.end() );
          // std::cout<<"\t\t将support_func_mux赋值给support"<<std::endl;
          // std::cout<<"\t\tnow support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
          // std::cout<<"\t\tnow pis = {";for(auto p : pis){std::cout<<p<<", ";}std::cout<<"}"<<std::endl;

          _remainder = func_mux;
          // std::cout<<"\t\t调用_remainder = func_mux, now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
          // std::cout<<"\t\t递归调用run_co1 = run()"<<std::endl;
          const auto run_func_mux = run();
          // std::cout<<"\t\tafter run_func_mux = run(), run_func_mux = "<<run_func_mux<<std::endl;

          // std::cout<<"\t\t返回_ntk.create_ite( sel = "<<sel<<", run_func_mux = "<<run_func_mux<<", run_remainder = "<<run_remainder<<" )"<<std::endl;
          return _ntk.create_ite( sel, run_func_mux, run_remainder );
        }
      }

      // auto _remainder_cp = _remainder;
      // auto prime = simplify_with_dc(_remainder_cp);
      // assert((prime &  ~_remainder._dc) == _remainder._self_tt && "simplify_with_dc函数错误");

      // _remainder._self_tt = prime;
      // _remainder._dc = kitty::dynamic_truth_table(_remainder._self_tt.num_vars());
      // return oridinate_run();

      // new top_maj_decomposition
      kitty::dc_truth_table func_maj;
      if ( false )
      {
        // std::cout<<"\tallow_maj = true, try maj top decomposition, var_min = "<<static_cast<int>(var_min)<<"support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
        // std::cout<<"\t\t调用dc_maj_top_decomposition( _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", var_min = "<<static_cast<int>(var_min);std::cout<<", &_remainder, &func_maj )"<<std::endl;
        if ( dc_maj_top_decomposition( _remainder, var_min, &_remainder, &func_maj ) )
        {
          const auto left = pis[support[var_min]];
          std::vector<uint8_t> support_remainder;
          for ( auto i = 0u; i < _remainder._self_tt.num_vars(); ++i )
          {
            // std::cout<<"i = "<<i<<", ";
            if ( kitty::dc_has_var( _remainder, i ) )
            {
              support_remainder.push_back( support[i] );
              // std::cout<<"_remainder中有变量i = "<<i<<", support_remainder.push_back( support[i = "<<i<<" ] = "<<static_cast<unsigned int>(support[i])<<")"<<std::endl;
            }
            // else
            // {
            //   std::cout<<"_remainder中没有变量i = "<<i<<", support[i = "<<i<<" ] = "<<static_cast<unsigned int>(support[i])<<"不添加到support_remainder中"<<std::endl;
            //   std::cout<<"now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
            // }
          }

          std::vector<uint8_t> support_func_maj;
          for ( auto i = 0u; i < func_maj._self_tt.num_vars(); ++i )
          {
            // std::cout<<"i = "<<i<<", ";
            if ( kitty::dc_has_var( func_maj, i ) )
            {
              support_func_maj.push_back( support[i] );
              // std::cout<<"func_maj中有变量i = "<<i<<", support_func_maj.push_back( support[i = "<<i<<" ] = "<<static_cast<unsigned int>(support[i])<<")"<<std::endl;
            }
            // else
            // {
            //   std::cout<<"func_maj中没有变量i = "<<i<<", support[i = "<<i<<" ] = "<<static_cast<unsigned int>(support[i])<<"不添加到support_func_maj中"<<std::endl;
            //   std::cout<<"now func_maj = ";kitty::print_dc_table(func_maj);std::cout<<std::endl;
            // }
          }
          // std::cout<<"now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", support_remainder = {";for(auto var : support_remainder){std::cout<<static_cast<unsigned int>(var)<<", ";}std::cout<<"}"<<std::endl;
          // std::cout<<"now func_maj = ";kitty::print_dc_table(func_maj);std::cout<<", support_func_maj = {";for(auto var : support_func_maj){std::cout<<static_cast<unsigned int>(var)<<", ";}std::cout<<"}"<<std::endl;

          auto prime_remainder = _remainder;
          // std::cout<<"\t\t调用prime_remainder = _remainder, now prime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<std::endl;
          kitty::dc_min_base_inplace( prime_remainder );
          // std::cout<<"\t\t调用kitty::dc_min_base_inplace( prime_remainder ), now prime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<std::endl;
          // std::cout<<"\t\tprime_remainder = ";kitty::print_dc_table(prime_remainder);std::cout<<", support_remainder.size() = "<<support_remainder.size()<<std::endl;
          _remainder = kitty::dc_shrink_to( prime_remainder, static_cast<unsigned int>( support_remainder.size() ) );
          // std::cout<<"\t\t调用_remainder = kitty::dc_shrink_to( prime_remainder, static_cast<unsigned int>( support_remainder.size() ) ), now _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;

          auto prime_func_maj = func_maj;
          // std::cout<<"\t\t调用prime_func_maj = func_maj, now prime_func_maj = ";kitty::print_dc_table(prime_func_maj);std::cout<<std::endl;
          kitty::dc_min_base_inplace( prime_func_maj );
          // std::cout<<"\t\t调用kitty::dc_min_base_inplace( prime_func_maj ), now prime_func_maj = ";kitty::print_dc_table(prime_func_maj);std::cout<<std::endl;
          // std::cout<<"\t\tprime_func_maj = ";kitty::print_dc_table(prime_func_maj);std::cout<<", support_func_maj.size() = "<<support_func_maj.size()<<std::endl;
          func_maj = kitty::dc_shrink_to( prime_func_maj, static_cast<unsigned int>( support_func_maj.size() ) );
          // std::cout<<"\t\t调用func_maj = kitty::dc_shrink_to( prime_func_maj, static_cast<unsigned int>( support_func_maj.size() ) ), now func_maj = ";kitty::print_dc_table(func_maj);std::cout<<std::endl;

          
          std::vector<signal<Ntk>> pis_cp;
          support.assign( support_remainder.begin(), support_remainder.end() );
          // std::cout<<"将support_remainder复制到support中"<<std::endl;
          pis_cp.assign( pis.begin(), pis.end() );// std::cout<<"\t\t创建pis_cp并将现在的pis复制到pis_cp中"<<std::endl;
          // std::cout<<"\t\tnow support_remainder = {";for(auto s : support_remainder){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
          // std::cout<<"\t\tnow pis_cp = {";for(auto p : pis_cp){std::cout<<p<<", ";}std::cout<<"}"<<std::endl;

          // std::cout<<"\t\t递归调用right = run()"<<std::endl;
          const auto right = run();
          // std::cout<<"\t\tafter run(), right = "<<right<<std::endl;


          support.assign( support_func_maj.begin(), support_func_maj.end() );
          pis.assign( pis_cp.begin(), pis_cp.end() );
          _remainder = func_maj;

          const auto center = run();
          return _ntk.create_maj( left, center, right );
        }
      }



      /*! 香农分解*/
      auto sel = pis[support[var_min]];
      // std::cout<<"sel = pis[support[var_min = "<<static_cast<int>(var_min)<<"]] = "<<sel<<", support[var_min] = "<<static_cast<int>(support[var_min])<<std::endl;
      // std::cout<<"\ttry shannon decomposition, now var_min = "<<static_cast<int>(var_min)<<"support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
      // std::cout<<"\tnow _remainder = ";kitty::print_dc_table(_remainder);std::cout<<std::endl;
      auto co0 = dc_cofactor0( _remainder, var_min );
      // std::cout<<"\t\t调用dc_cofactor0( _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", var_min = "<<static_cast<int>(var_min);std::cout<<"), co0 = ";kitty::print_dc_table(co0);std::cout<<std::endl;
      auto co1 = dc_cofactor1( _remainder, var_min );
      // std::cout<<"\t\t调用dc_cofactor1( _remainder = ";kitty::print_dc_table(_remainder);std::cout<<", var_min = "<<static_cast<int>(var_min);std::cout<<"), co1 = ";kitty::print_dc_table(co1);std::cout<<std::endl;
      

      std::vector<uint8_t> support_co0;
      for ( auto i = 0u; i < co0._self_tt.num_vars(); ++i )
      {
        // std::cout<<"i = "<<i<<", ";
        if ( kitty::dc_has_var( co0, i ) )
        {
          support_co0.push_back( support[i] );
          // std::cout<<"co0中有变量i = "<<i<<", support_co0.push_back( support[i = "<<i<<" ] = "<<static_cast<unsigned int>(support[i])<<")"<<std::endl;
        }
        // else
        // {
        //   std::cout<<"co0中没有变量i = "<<i<<", support[i = "<<i<<" ] = "<<static_cast<unsigned int>(support[i])<<"不添加到support_co0中"<<std::endl;
        //   std::cout<<"now co0 = ";kitty::print_dc_table(co0);std::cout<<std::endl;
        // }
      }

      std::vector<uint8_t> support_co1;
      for ( auto i = 0u; i < co1._self_tt.num_vars(); ++i )
      {
        // std::cout<<"i = "<<i<<", ";
        if ( kitty::dc_has_var( co1, i ) )
        {
          support_co1.push_back( support[i] );
          // std::cout<<"co1中有变量i = "<<i<<", support_co1.push_back( support[i = "<<i<<" ] = "<<static_cast<unsigned int>(support[i])<<")"<<std::endl;
        }
        // else
        // {
        //   std::cout<<"co1中没有变量i = "<<i<<", support[i = "<<i<<" ] = "<<static_cast<unsigned int>(support[i])<<"不添加到support_co1中"<<std::endl;
        //   std::cout<<"now co1 = ";kitty::print_dc_table(co1);std::cout<<std::endl;
        // }
      }
      // std::cout<<"now co0 = ";kitty::print_dc_table(co0);std::cout<<", support_co0 = {";for(auto var : support_co0){std::cout<<static_cast<unsigned int>(var)<<", ";}std::cout<<"}"<<std::endl;
      // std::cout<<"now co1 = ";kitty::print_dc_table(co1);std::cout<<", support_co0 = {";for(auto var : support_co1){std::cout<<static_cast<unsigned int>(var)<<", ";}std::cout<<"}"<<std::endl;

      auto prime0 = co0;
      // std::cout<<"\t\t调用prime0 = co0, now prime0 = ";kitty::print_dc_table(prime0);std::cout<<std::endl;
      kitty::dc_min_base_inplace( prime0 );
      // std::cout<<"\t\t调用kitty::dc_min_base_inplace( prime0 ), now prime0 = ";kitty::print_dc_table(prime0);std::cout<<std::endl;
      // std::cout<<"\t\tprime0 = ";kitty::print_dc_table(prime0);std::cout<<", support_co0.size() = "<<support_co0.size()<<std::endl;
      co0 = kitty::dc_shrink_to( prime0, static_cast<unsigned int>( support_co0.size() ) );
      // std::cout<<"\t\t调用co0 = kitty::dc_shrink_to( prime0, static_cast<unsigned int>( support_co0.size() ) ), now co0 = ";kitty::print_dc_table(co0);std::cout<<std::endl;


      auto prime1 = co1;
      // std::cout<<"\t\t调用prime1 = co1, now prime1 = ";kitty::print_dc_table(prime1);std::cout<<std::endl;
      kitty::dc_min_base_inplace( prime1 );
      // std::cout<<"\t\t调用kitty::dc_min_base_inplace( prime1 ), now prime1 = ";kitty::print_dc_table(prime1);std::cout<<std::endl;
      // std::cout<<"\t\tprime1 = ";kitty::print_dc_table(prime1);std::cout<<", support_co1.size() = "<<support_co1.size()<<std::endl;
      co1 = kitty::dc_shrink_to( prime1, static_cast<unsigned int>( support_co1.size() ) );
      // std::cout<<"\t\t调用co1 = kitty::dc_shrink_to( prime1, static_cast<unsigned int>( support_co1.size() ) ), now co1 = ";kitty::print_dc_table(co1);std::cout<<std::endl;


      std::vector<uint8_t> support_cp;
      std::vector<signal<Ntk>> pis_cp;
      // std::cout<<"创建std::vector<uint8_t>类型的变量support_cp和std::vector<signal<Ntk>>类型的变量pis_cp"<<std::endl;

      support.assign( support_co0.begin(), support_co0.end() );
      pis_cp.assign( pis.begin(), pis.end() );
      // std::cout<<"\t\t调用support_cp.assign( support_co0.begin(), support_co0.end() )和pis_cp.assign( pis.begin(), pis.end() )"<<std::endl;
      // std::cout<<"\t\tnow support_cp = {";for(auto s : support_cp){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;
      // std::cout<<"\t\tnow pis_cp = {";for(auto p : pis_cp){std::cout<<p<<", ";}std::cout<<"}"<<std::endl;

      _remainder = co0;
      // std::cout<<"\t\t调用_remainder = co0, now _remainder = ";kitty::print_dc_table(co0);std::cout<<std::endl;
      // std::cout<<"\t\t递归调用left = run()"<<std::endl;
      const auto left = run();
      // std::cout<<"\t\tafter run(), left = "<<left<<std::endl;

      pis.assign( pis_cp.begin(), pis_cp.end() );
      support.assign( support_co1.begin(), support_co1.end() );
      // std::cout<<"\t\t调用pis.assign( pis_cp.begin(), pis_cp.end() )和support.assign( support_co1.begin(), support_co1.end() )"<<std::endl;
      // std::cout<<"\t\tnow pis = {";for(auto p : pis){std::cout<<p<<", ";}std::cout<<"}"<<std::endl;
      // std::cout<<"\t\tnow support = {";for(auto s : support){std::cout<<static_cast<int>(s)<<", ";}std::cout<<"}"<<std::endl;

      _remainder = co1;
      // std::cout<<"\t\t调用_remainder = co1, now _remainder = ";kitty::print_dc_table(co1);std::cout<<std::endl;
      // std::cout<<"\t\t递归调用right = run()"<<std::endl;
      const auto right = run();
      // std::cout<<"\t\tafter run(), right = "<<right<<std::endl;

      // std::cout<<"\t\t返回_ntk.create_ite( sel = "<<sel<<", right = "<<right<<", left = "<<left<<" )"<<std::endl;
      return _ntk.create_ite( sel, right, left );
    }
    

  }

private:
  int ps = 0;
  int stats;
  Ntk& _ntk;
  kitty::dc_truth_table _remainder;
  std::vector<uint8_t> support;
  std::vector<signal<Ntk>> pis;
  mockturtle::dc_decomposition_flow_params const& _ps;
  int s_co0;
  int s_co1;
  int s_num = 50;

};

};


template<class Ntk>
signal<Ntk> dc_dsd_detail( Ntk& ntk, kitty::dc_truth_table const& remainder, std::vector<signal<Ntk>> const& children, mockturtle::dc_decomposition_flow_params& ps )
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

  detail::dc_dsd_impl<Ntk> impl( ntk, remainder, children, ps );
  
  //std::cout<<"call impl.run()"<<std::endl;
  return impl.run();
  
}

}