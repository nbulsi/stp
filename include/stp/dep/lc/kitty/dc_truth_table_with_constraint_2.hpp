#pragma once

#include <cstdint>
#include <iostream>
#include <kitty/print.hpp>
#include <vector>
#include <numeric>
#include <functional>
#include <unordered_map>
#include <algorithm>
#include <stdexcept>

#include <kitty/dynamic_truth_table.hpp>
#include <kitty/detail/constants.hpp>
#include <kitty/traits.hpp>

namespace kitty {

/*!
 * \brief 带约束条件的动态真值表类
 * 
 * 这个类扩展了动态真值表，增加了以下功能：
 * - 支持"无关项"(don't care)条件
 * - 支持位之间的等价约束关系
 * - 支持约束集合的并集和交集运算
 */

struct dc_truth_table {
    // ---------- 构造与基础访问 ----------
    
    /*! 
     * \brief 默认构造函数
     * 
     * 创建一个0变量的带约束真值表，真值表和无关项表都初始化为0变量
     */
    dc_truth_table() : _self_tt(dynamic_truth_table(0)), _dc( dynamic_truth_table(0) ) {}

    /*!
     * \brief 根据变量数量构造
     * \param num_vars 变量数量
     * 
     * 创建指定变量数量的带约束真值表：
     * - _self_tt 初始化为指定变量数的全0真值表
     * - _dc 初始化为相同变量数的全0真值表（表示没有无关项）
     * - 初始化约束数据结构
     */
    explicit dc_truth_table( int num_vars )
        : _self_tt(dynamic_truth_table(num_vars)),
          _dc( dynamic_truth_table(num_vars) ) {
    }
 
    /*!
     * \brief 根据变量数量和无关项表构造
     * \param num_vars 变量数量
     * \param dc 无关项表（dynamic_truth_table类型）
     * 
     * 创建指定变量数量的带约束全0真值表，并使用给定的无关项表
     */
    explicit dc_truth_table( int num_vars, dynamic_truth_table dc )
        : _self_tt(dynamic_truth_table(num_vars)),
          _dc( std::move(dc) ) {
    }

     /*!
     * \brief 根据真值表和无关项表构造
     * \param tt 真值表
     * \param dc 无关项表
     * 
     * 使用给定的真值表和无关项表创建带约束真值表
     */
    explicit dc_truth_table(kitty::dynamic_truth_table tt, kitty::dynamic_truth_table dc)
        :_self_tt(std::move(tt)),
        _dc( std::move(dc) ){
    }

    /*!
     * \brief 从动态真值表构造（不含无关项）
     * \param tt 动态真值表
     * 
     * 从现有的动态真值表创建带约束真值表，无关项表初始化为全0
     */
    explicit dc_truth_table(const kitty::dynamic_truth_table& tt)
        : _self_tt(tt),
          _dc(tt.num_vars()) {  // 无关项表初始化为相同大小的全0表
    }

    // 拷贝构造
    dc_truth_table( const dc_truth_table& other )
        : _self_tt(other._self_tt),
          _dc( other._dc ){}

    // 移动构造
    dc_truth_table( dc_truth_table&& other ) noexcept
        : _self_tt(std::move(other._self_tt)),
          _dc( std::move(other._dc) ) {}

    // 赋值
    dc_truth_table& operator=( const dc_truth_table& other ) {
        if ( this == &other ) return *this;
        _self_tt = other._self_tt;
        _dc = other._dc;
        _self_tt.mask_bits();
        _dc.mask_bits();
        return *this;
    }

    dc_truth_table& operator=( dc_truth_table&& other ) noexcept {
        if ( this == &other ) return *this;
        _self_tt = std::move(other._self_tt);
        _dc = std::move(other._dc);
        return *this;
    }


    inline dc_truth_table construct_without_dc() const { return dc_truth_table( _self_tt._num_vars ); }
    inline dc_truth_table construct_with_same_dc() const { return dc_truth_table( _self_tt._num_vars, _dc ); }
    inline dc_truth_table construct(dynamic_truth_table dc) const { return dc_truth_table( _self_tt._num_vars , std::move(dc) ); }
    inline dc_truth_table construct() const {return dc_truth_table( _self_tt._num_vars );}

    inline auto num_vars() const noexcept { return _self_tt.num_vars(); }
    inline auto num_blocks() const noexcept { return _self_tt._bits.size(); }
    inline auto num_bits() const noexcept { return uint64_t(1) << _self_tt.num_vars(); }

    inline auto self_begin() noexcept { return _self_tt._bits.begin(); }
    inline auto self_end() noexcept { return _self_tt._bits.end(); }
    inline auto self_begin() const noexcept { return _self_tt._bits.begin(); }
    inline auto self_end() const noexcept { return _self_tt._bits.end(); }
    inline auto self_rbegin() noexcept { return _self_tt._bits.rbegin(); }
    inline auto self_rend() noexcept { return _self_tt._bits.rend(); }
    inline auto self_cbegin() const noexcept { return _self_tt._bits.cbegin(); }
    inline auto self_cend() const noexcept { return _self_tt._bits.cend(); }
    inline auto self_crbegin() const noexcept { return _self_tt._bits.crbegin(); }
    inline auto self_crend() const noexcept { return _self_tt._bits.crend(); }

    inline auto dc_begin() noexcept { return _dc._bits.begin(); }
    inline auto dc_end() noexcept { return _dc._bits.end(); }
    inline auto dc_begin() const noexcept { return _dc._bits.begin(); }
    inline auto dc_end() const noexcept { return _dc._bits.end(); }
    inline auto dc_rbegin() noexcept { return _dc._bits.rbegin(); }
    inline auto dc_rend() noexcept { return _dc._bits.rend(); }
    inline auto dc_cbegin() const noexcept { return _dc._bits.cbegin(); }
    inline auto dc_cend() const noexcept { return _dc._bits.cend(); }
    inline auto dc_crbegin() const noexcept { return _dc._bits.crbegin(); }
    inline auto dc_crend() const noexcept { return _dc._bits.crend(); }

public:
    
    dynamic_truth_table _self_tt;
    dynamic_truth_table _dc;
};

template<>
struct is_truth_table<kitty::dc_truth_table> : std::true_type {};

/**
 * @brief 打印带有无关项的真值表
 * 规则：
 * _self_tt=0, _dc=0 -> '0'
 * _self_tt=1, _dc=0 -> '1'
 * _self_tt=0, _dc=1 -> '-'
 * _self_tt=1, _dc=1 -> 报错 (Invalid)
 */
void print_dc_table(const dc_truth_table& tt, std::ostream& os = std::cout) {
    uint64_t total_bits = tt.num_bits();
    if (total_bits == 0) {
        os << "(empty)" << std::endl;
        return;
    }

    std::string result = "";
    result.reserve(total_bits);

    // 访问底层的 std::vector<uint64_t>
    const auto& self_bits = tt._self_tt._bits;
    const auto& dc_bits = tt._dc._bits;

    // 从最高位打印到最低位 (Standard MSB -> LSB order)
    for (int64_t i = static_cast<int64_t>(total_bits) - 1; i >= 0; --i) {
        size_t word_idx = i / 64;
        size_t bit_offset = i % 64;
        uint64_t mask = (1ULL << bit_offset);

        bool s = (self_bits[word_idx] & mask) != 0;
        bool d = (dc_bits[word_idx] & mask) != 0;

        if (s && d) {
            throw std::runtime_error("Logical conflict at bit " + std::to_string(i) + 
                                   ": both _self_tt and _dc are set to 1.");
        }

        if (d) {
            result += '-';
        } else {
            result += (s ? '1' : '0');
        }
    }

    os << result << std::endl;
}


} // namespace kitty
