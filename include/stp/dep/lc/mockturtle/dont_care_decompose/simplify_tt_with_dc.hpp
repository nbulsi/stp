#pragma once
#include <cstdlib>
#include <kitty/bit_operations.hpp>
#include <kitty/constructors.hpp>
#include <kitty/dc_truth_table_with_constraint_2.hpp>
#include <kitty/dynamic_truth_table.hpp>
#include <kitty/print.hpp>
#include <mockturtle/mockturtle.hpp>

#include <iostream>
#include <chrono>
#include <vector>
#include <string>

#include "kitty/minbool.hpp"

namespace mockturtle
{
/**
 * @brief 提取索引
 * 按照你的描述：第一个 uint64_t 的最后一位（MSB位置）是第 0 位。
 * 这意味着物理上的 bit i 对应逻辑上的 (mask - i)。
 */
template <typename T>
std::vector<T> extract_indices_consistent_with_minbool(const std::vector<uint64_t>& bits, int n_vars) {
    size_t total = size_t(1) << n_vars;
    size_t mask = total - 1;
    std::vector<T> res;
    res.reserve(total / 2);

    for (size_t i = 0; i < total; ++i) {
        size_t word = i / 64;
        int bit = i % 64;

        uint64_t w = (word < bits.size()) ? bits[word] : 0ULL;
        // 如果物理位 i 为 1，它对应实际逻辑上的第 (mask - i) 位
        if ((w >> bit) & 1ULL) {
            res.push_back(static_cast<T>(mask - i));
        }
    }
    return res;
}

/**
 * @brief 内部最小化实现
 */
template <int N>
std::string minimize_from_bits(const std::vector<uint64_t>& dyn_on_bits,
                               const std::vector<uint64_t>& dyn_dc_bits,
                               int n_vars) {
    using namespace minbool;
    using TargetType = typename MinTerm<N>::IntTypeN;

    // 1. 提取索引（将 Kitty 物理位转为 minbool 逻辑索引）
    std::vector<TargetType> on_v = extract_indices_consistent_with_minbool<TargetType>(dyn_on_bits, n_vars);
    std::vector<TargetType> dc_v = extract_indices_consistent_with_minbool<TargetType>(dyn_dc_bits, n_vars);

    if (on_v.empty()) {
        return std::string(size_t(1) << n_vars, '0');
    }

    // 2. 化简
    auto solution = minbool::minimize_boolean<size_t(N)>(on_v, dc_v);

    // 3. 构建结果字符串
    // 【关键修改】：不再进行 mask - m_idx 操作
    // 既然 minbool 的 val 就是实际索引，且你希望字符串顺序与 minbool 一致
    // 那么直接让 result[val] = '1'
    size_t num_bits = size_t(1) << n_vars;
    std::string result(num_bits, '0'); 

    for (const auto& term : solution) {
        term.foreach_value([&](TargetType val) {
            size_t m_idx = static_cast<size_t>(val);
            if (m_idx < num_bits) {
                // 直接按 minbool 顺序填充：s[0]=m0, s[1]=m1...
                result[m_idx] = '1';
            }
        });
    }

    return result;
}


/**
 * @brief 外部主接口
 */
inline std::string get_optimized_truth_table_string_from_bits(const std::vector<uint64_t>& dyn_on_bits,
                                                       const std::vector<uint64_t>& dyn_dc_bits,
                                                       int n_vars) {
    if (n_vars <= 0 || n_vars > 16)
        throw std::invalid_argument("n_vars must be 1-16");

    switch (n_vars) {
        case 1:  return minimize_from_bits<1>(dyn_on_bits, dyn_dc_bits, 1);
        case 2:  return minimize_from_bits<2>(dyn_on_bits, dyn_dc_bits, 2);
        case 3:  return minimize_from_bits<3>(dyn_on_bits, dyn_dc_bits, 3);
        case 4:  return minimize_from_bits<4>(dyn_on_bits, dyn_dc_bits, 4);
        case 5:  return minimize_from_bits<5>(dyn_on_bits, dyn_dc_bits, 5);
        case 6:  return minimize_from_bits<6>(dyn_on_bits, dyn_dc_bits, 6);
        case 7:  return minimize_from_bits<7>(dyn_on_bits, dyn_dc_bits, 7);
        case 8:  return minimize_from_bits<8>(dyn_on_bits, dyn_dc_bits, 8);
        case 9:  return minimize_from_bits<9>(dyn_on_bits, dyn_dc_bits, 9);
        case 10: return minimize_from_bits<10>(dyn_on_bits, dyn_dc_bits, 10);
        case 11: return minimize_from_bits<11>(dyn_on_bits, dyn_dc_bits, 11);
        case 12: return minimize_from_bits<12>(dyn_on_bits, dyn_dc_bits, 12);
        case 13: return minimize_from_bits<13>(dyn_on_bits, dyn_dc_bits, 13);
        case 14: return minimize_from_bits<14>(dyn_on_bits, dyn_dc_bits, 14);
        case 15: return minimize_from_bits<15>(dyn_on_bits, dyn_dc_bits, 15);
        case 16: return minimize_from_bits<16>(dyn_on_bits, dyn_dc_bits, 16);
        default: throw std::logic_error("Unsupported");
    }
}

inline kitty::dynamic_truth_table simplify_with_dc(kitty::dc_truth_table tt)
{
    int n_vars = tt.num_vars();

    std::string optimized_tt = get_optimized_truth_table_string_from_bits(tt._self_tt._bits, tt._dc._bits, n_vars);
    kitty::dynamic_truth_table res(n_vars);
    kitty::create_from_binary_string(res, optimized_tt);
    return res;
}


}
