#pragma once 
#include <iostream>
#include <kitty/dynamic_truth_table.hpp>
#include <random>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>

#ifdef _MSC_VER
    #include <intrin.h>
    #define POPCOUNT __popcnt64
    #define CTZLL(x) _BitScanForward64(&pos, x) ? pos : 64
#else
    #define POPCOUNT __builtin_popcountll
    #define CTZLL(x) __builtin_ctzll(x)
#endif

constexpr int BIT_LENGTH = 256;
constexpr int MAX_PAIRS = 16384; 

struct TargetPair {
    uint8_t i, j;
};

/**
 * 极致性能优化的真值表集合覆盖算法
 */
std::vector<int> find_minimum_p_with_exp_prob_new(
    const kitty::dynamic_truth_table& r, 
    const std::vector<kitty::dynamic_truth_table>& ds, 
    double alpha1 = 1.0, 
    double beta1 = 100.0) // 简化模型，通常 alpha2/beta2 是冗余的
{
    const int m = ds.size();
    if (m == 0) return {};

    // 1. 快速索引提取 (硬件指令级)
    std::vector<uint8_t> ones, zeros;
    const auto& r_bits = r._bits;
    for (size_t k = 0; k < 4; ++k) { // 256位固定 4 个 uint64
        uint64_t block = r_bits[k];
        uint8_t offset = k * 64;
        uint64_t temp_ones = block;
        while (temp_ones) {
            ones.push_back(offset + __builtin_ctzll(temp_ones));
            temp_ones &= (temp_ones - 1);
        }
        uint64_t temp_zeros = ~block;
        while (temp_zeros) {
            int pos = __builtin_ctzll(temp_zeros);
            if (offset + pos < BIT_LENGTH) zeros.push_back(offset + pos);
            temp_zeros &= (temp_zeros - 1);
        }
    }

    std::vector<TargetPair> target_pairs;
    for (auto i : ones) for (auto j : zeros) target_pairs.push_back({i, j});

    const int num_pairs = target_pairs.size();
    if (num_pairs == 0) return {};
    const int u64_blocks_per_ds = (num_pairs + 63) / 64;

    // 2. 扁平化连续内存存储掩码 (Cache Friendly)
    // 使用 std::vector 模拟对齐的二维数组 [m][u64_blocks_per_ds]
    std::vector<uint64_t> flat_masks(m * u64_blocks_per_ds, 0);
    for (int k = 0; k < m; ++k) {
        const uint64_t* ds_ptr = ds[k]._bits.data();
        uint64_t* current_ds_mask = &flat_masks[k * u64_blocks_per_ds];
        for (int p = 0; p < num_pairs; ++p) {
            const auto& pair = target_pairs[p];
            // 极致位提取
            uint64_t val_i = (ds_ptr[pair.i >> 6] >> (pair.i & 63)) & 1;
            uint64_t val_j = (ds_ptr[pair.j >> 6] >> (pair.j & 63)) & 1;
            if (val_i ^ val_j) {
                current_ds_mask[p >> 6] |= (1ULL << (p & 63));
            }
        }
    }

    // 3. 核心计算循环
    std::vector<int> selected_indices;
    std::vector<bool> is_selected(m, false);
    std::vector<uint64_t> current_covered(u64_blocks_per_ds, 0);
    int covered_count = 0;

    std::mt19937 rng(std::random_device{}());

    while (covered_count < num_pairs) {
        std::vector<int> gains(m);
        int max_gain = -1;
        int min_gain = num_pairs + 1;

        // 这里的循环是性能最热点
        for (int i = 0; i < m; ++i) {
            if (is_selected[i]) continue;
            
            int gain = 0;
            const uint64_t* ds_mask_ptr = &flat_masks[i * u64_blocks_per_ds];
            // 硬件加速增量计算：gain = popcount(ds_mask & ~current_covered)
            for (int b = 0; b < u64_blocks_per_ds; ++b) {
                gain += POPCOUNT(ds_mask_ptr[b] & ~current_covered[b]);
            }
            
            gains[i] = gain;
            if (gain > max_gain) max_gain = gain;
            if (gain < min_gain) min_gain = gain;
        }

        if (max_gain <= 0) break;

        // 4. 指数概率分布选择
        std::vector<double> probs(m, 0.0);
        double sum_prob = 0.0;
        double inv_range = (max_gain == min_gain) ? 1.0 : 1.0 / (max_gain - min_gain);

        for (int i = 0; i < m; ++i) {
            if (is_selected[i]) continue;
            double H = (max_gain - gains[i]) * inv_range;
            double p = std::exp(-beta1 * H); 
            probs[i] = p;
            sum_prob += p;
        }

        int picked;
        if (sum_prob > 1e-9) {
            std::discrete_distribution<int> dist(probs.begin(), probs.end());
            picked = dist(rng);
        } else {
            // 回退到贪心选择最快的一个
            picked = std::distance(gains.begin(), std::max_element(gains.begin(), gains.end()));
        }

        // 更新状态
        selected_indices.push_back(picked);
        is_selected[picked] = true;
        const uint64_t* picked_mask_ptr = &flat_masks[picked * u64_blocks_per_ds];
        covered_count = 0;
        for (int b = 0; b < u64_blocks_per_ds; ++b) {
            current_covered[b] |= picked_mask_ptr[b];
            covered_count += POPCOUNT(current_covered[b]);
        }
    }

    return selected_indices;
}