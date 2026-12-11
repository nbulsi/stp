#pragma once
#include <cstddef>
#include <cstdint>
#include <cassert>
#include <immintrin.h>
#include <kitty/dc_tt_operations_2.hpp>
#include <kitty/operators.hpp>
#include <kitty/operations.hpp>
#include <kitty/dynamic_truth_table.hpp>
#include <kitty/dc_truth_table_with_constraint_2.hpp>

namespace kitty
{

/*!
  ============================================================
  1) SIMD 使用条件判断
  ============================================================
*/
static inline bool can_use_simd_now(size_t size) {
    // 4 × uint64_t = 256-bit batch
    return compile_time_has_avx2 && size >= 4;
}

/*!
dc_truth_table的两个关键成员变量_self_tt和_dc是dynamic_truth_table类型，
dynamic_truth_table类型的核心成员变量是_bits是std::vector<uint64_t>类型，
一个n变量的真值表有2^n位，需要用2^n/uint64_t个uint64_t来表示
若真值表的位数不超过64也是使用一个uint64_t来表示，但是有效位放在高位，低位补0，
例如一个四变量的真值表0110100100010111使用一个uint64_t来表示，则有效位为0110100100010111，低位补0，实际表示为0000000000000000000000000000000000000000000000000110100100010111        

res._sefl_tt = ~a |b |d
res._dc = 全0
若res._sefl_tt = ~a |b |d 结果为全1则将输入的tt1和tt2做如下修改：
tt1._self_tt = a
tt2._self_tt = (a & d) | b
tt1._dc = b & c 
tt2._dc = ~a & d
其中a = tt1._self_tt, b = tt2._self_tt, c = tt1._dc, d = tt2._dc
*/
inline bool verdict_implies_op(dc_truth_table& tt1, dc_truth_table& tt2)
{
    // ================================
    // 1. 基本合法性检查
    // ================================
    assert(tt1._self_tt.num_vars() == tt2._self_tt.num_vars());
    assert(tt1._dc.num_vars()      == tt2._dc.num_vars());

    auto& f1  = tt1._self_tt;
    auto& f2  = tt2._self_tt;
    auto& dc1 = tt1._dc;
    auto& dc2 = tt2._dc;

    const size_t n = f1._bits.size();
    
    // ================================
    // 2. 小数据量处理（变量数 ≤ 7）
    // ================================
    if (n < 4) {// 即n(_bits中uint64_t的个数)为1,2时(不会出现uint64_t的个数为3的情况)，分别对应真值表的位数为64,128，分别对应变量数为1,2,3,4,5,6,7，此时simd指令
        bool all_ones = true;
        for (size_t i = 0; i < n; ++i) {
            uint64_t r = (~f1._bits[i]) | f2._bits[i] | dc2._bits[i];
            if (r != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
        
        if (!all_ones) {
            return false;
        }
        
        for (size_t i = 0; i < n; ++i) {
            tt2._self_tt._bits[i] = (f1._bits[i] & dc2._bits[i]) | f2._bits[i];
            tt1._dc._bits[i]      = f2._bits[i] & dc1._bits[i];
            tt2._dc._bits[i]      = (~f1._bits[i]) & dc2._bits[i];
        }
        return true;
    }
    
    // ================================
    // 3. 大数据量处理（变量数 ≥ 8）
    //    此时n是4的倍数
    // ================================
    
    uint64_t* f1p = f1._bits.data();
    uint64_t* f2p = f2._bits.data();
    uint64_t* c1p = dc1._bits.data();
    uint64_t* c2p = dc2._bits.data();
    
    const bool use_simd = kitty::can_use_simd_now(n);
    bool all_ones = true;

    // ================================
    // 4. 第一阶段：计算并检查 (~f1) | f2 | dc2
    // ================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i ones = _mm256_set1_epi64x(-1LL);
        
        for (size_t i = 0; i < n; i += 4) {
            // 加载数据
            __m256i a = _mm256_loadu_si256((__m256i const*)(f1p + i));
            __m256i b = _mm256_loadu_si256((__m256i const*)(f2p + i));
            __m256i d = _mm256_loadu_si256((__m256i const*)(c2p + i));
            
            // 计算 (~a) | b | d
            __m256i not_a = _mm256_xor_si256(a, ones);
            __m256i not_a_or_b = _mm256_or_si256(not_a, b);
            __m256i r = _mm256_or_si256(not_a_or_b, d);
            
            // 检查r是否等于全1
            // AVX2 寄存器宽 256 位，被视为 4 个 64 位整数。该指令将 r 中的这 4 个整数与 ones 中对应的 4 个整数进行比较。
            //SIMD 的比较指令不会返回布尔值（true/false），而是返回一个掩码（Mask），规则如下：
            //如果相等：该 64 位部分被填充为全 1 (即 0xFFFFFFFFFFFFFFFF);如果不等：该 64 位部分被填充为全 0 (即 0x0000000000000000)。
            // 因此cmp要么是全1，要么是全0，不会出现其他情况
            __m256i cmp = _mm256_cmpeq_epi64(r, ones);
            // _mm256_movemask_epi8会遍历 cmp 中的 32 个字节（256 bit / 8 bit = 32 byte），提取每个字节的 最高位（第 7 位，即符号位），然后把这 32 个“1”或“0”拼起来。
            // 如果 cmp 中的所有字节都是全 1，则 _mm256_movemask_epi8 返回 -1（即 0xFFFFFFFF,-1是32个1）；否则返回其他值。
            if (_mm256_movemask_epi8(cmp) != -1) {
                all_ones = false;// -1 的二进制是：1111...1111
                break;
            }
        }
        #endif
    } else {
        // 标量版本 - 手动展开循环
        for (size_t i = 0; i < n; i += 4) {
            uint64_t r1 = (~f1p[i]) | f2p[i] | c2p[i];
            uint64_t r2 = (~f1p[i+1]) | f2p[i+1] | c2p[i+1];
            uint64_t r3 = (~f1p[i+2]) | f2p[i+2] | c2p[i+2];
            uint64_t r4 = (~f1p[i+3]) | f2p[i+3] | c2p[i+3];
            
            if ((r1 & r2 & r3 & r4) != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
    }

    // ================================
    // 5. 如果不满足条件，直接返回
    // ================================
    if (!all_ones) {
        return false;
    }

    // ================================
    // 6. 第二阶段：更新tt1 / tt2
    // ================================
    if (use_simd) {
        #if defined(__AVX2__)
        for (size_t i = 0; i < n; i += 4) {
            __m256i a = _mm256_loadu_si256((__m256i const*)(f1p + i));// 把内存中的数据“搬运”到 CPU 的 AVX 寄存器中
            __m256i b = _mm256_loadu_si256((__m256i const*)(f2p + i));// 一次加载4个uint64_t到寄存器中
            __m256i c = _mm256_loadu_si256((__m256i const*)(c1p + i));
            __m256i d = _mm256_loadu_si256((__m256i const*)(c2p + i));
            
            // tt2._self_tt = (a & d) | b
            __m256i s2 = _mm256_or_si256(_mm256_and_si256(a, d), b);
            _mm256_storeu_si256((__m256i*)(f2p + i), s2);//将寄存器中的数据“搬运”回内存中， f2p: 指向真值表数组的起始位置，i: 偏移量，s2: 寄存器中的数据
            
            // tt1._dc = b & c
            __m256i t1dc = _mm256_and_si256(b, c);
            _mm256_storeu_si256((__m256i*)(c1p + i), t1dc);
            
            // tt2._dc = (~a) & d
            __m256i t2dc = _mm256_andnot_si256(a, d);
            _mm256_storeu_si256((__m256i*)(c2p + i), t2dc);
        }
        #endif
    } else {
        // 标量写回 - 手动展开循环
        for (size_t i = 0; i < n; i += 4) {
            for (size_t j = 0; j < 4; ++j) {
                size_t idx = i + j;
                uint64_t orig_f2 = f2p[idx];
                uint64_t orig_c1 = c1p[idx];
                uint64_t orig_c2 = c2p[idx];
                
                f2p[idx] = (f1p[idx] & orig_c2) | orig_f2;
                c1p[idx] = orig_f2 & orig_c1;
                c2p[idx] = (~f1p[idx]) & orig_c2;
            }
        }
    }

    return true;
}

/*!
dc_truth_table的两个关键成员变量_self_tt和_dc是dynamic_truth_table类型，
dynamic_truth_table类型的核心成员变量是_bits是std::vector<uint64_t>类型，
一个n变量的真值表有2^n位，需要用2^n/uint64_t个uint64_t来表示，
若真值表的位数不超过64也是使用一个uint64_t来表示，但是有效位放在高位，低位补0，
例如一个四变量的真值表0110100100010111使用一个uint64_t来表示，则有效位为0110100100010111，低位补0，实际表示为0000000000000000000000000000000000000000000000000110100100010111        


res._sefl_tt = ((~a) & (~b)) | (a & b) | c | d
res._dc = 全0
若res_sefl = ((~a) & (~b)) | (a & b) | c | d 结果为全1则将输入的tt1和tt2做如下修改：
tt1._self_tt = a | (b & c)
tt2._self_tt = (a & d) | b
tt1._dc = 全0
tt2._dc = 全0
其中a = tt1._self_tt, b = tt2._self_tt, c = tt1._dc, d = tt2._dc
*/
inline bool verdict_equals_op(dc_truth_table& tt1, dc_truth_table& tt2)
{
    // ======================================
    // 1. 基本一致性检查
    // ======================================
    assert(tt1._self_tt.num_vars() == tt2._self_tt.num_vars());
    assert(tt1._dc.num_vars()      == tt2._dc.num_vars());

    auto& a = tt1._self_tt;
    auto& b = tt2._self_tt;
    auto& c = tt1._dc;
    auto& d = tt2._dc;

    const size_t n = a._bits.size();
    
    // ======================================
    // 2. 小数据量处理（变量数 ≤ 7）
    // ======================================
    if (n < 4) {
        bool all_ones = true;
        for (size_t i = 0; i < n; ++i) {
            uint64_t r = (~(a._bits[i] ^ b._bits[i])) | c._bits[i] | d._bits[i];
            if (r != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
        
        if (!all_ones) {
            return false;
        }
        
        for (size_t i = 0; i < n; ++i) {
            uint64_t a_val = a._bits[i];
            uint64_t b_val = b._bits[i];
            uint64_t c_val = c._bits[i];
            uint64_t d_val = d._bits[i];
            
            a._bits[i] = a_val | (b_val & c_val);
            b._bits[i] = (a_val & d_val) | b_val;
            c._bits[i] = 0;
            d._bits[i] = 0;
        }
        return true;
    }
    
    // ======================================
    // 3. 大数据量处理（变量数 ≥ 8）
    // ======================================
    assert(n % 4 == 0);
    
    uint64_t* ap = a._bits.data();
    uint64_t* bp = b._bits.data();
    uint64_t* cp = c._bits.data();
    uint64_t* dp = d._bits.data();
    
    const bool use_simd = can_use_simd_now(n);
    bool all_ones = true;

    // ======================================
    // 4. 第一阶段：计算并检查res_self
    //    res_self = ~(a ^ b) | c | d
    // ======================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i ones = _mm256_set1_epi64x(-1LL);
        
        for (size_t i = 0; i < n; i += 4) {
            __m256i va = _mm256_loadu_si256((__m256i const*)(ap + i));
            __m256i vb = _mm256_loadu_si256((__m256i const*)(bp + i));
            __m256i vc = _mm256_loadu_si256((__m256i const*)(cp + i));
            __m256i vd = _mm256_loadu_si256((__m256i const*)(dp + i));
            
            // 计算 ~(a ^ b) | c | d
            __m256i axb = _mm256_xor_si256(va, vb);
            __m256i xnor_ab = _mm256_xor_si256(axb, ones);
            __m256i tmp = _mm256_or_si256(xnor_ab, vc);
            __m256i r = _mm256_or_si256(tmp, vd);
            
            // 检查r是否等于全1
            __m256i cmp = _mm256_cmpeq_epi64(r, ones);
            if (_mm256_movemask_epi8(cmp) != -1) {
                all_ones = false;
                break;
            }
        }
        #endif
    } else {
        // 标量版本 - 手动展开循环
        for (size_t i = 0; i < n; i += 4) {
            uint64_t r1 = (~(ap[i] ^ bp[i])) | cp[i] | dp[i];
            uint64_t r2 = (~(ap[i+1] ^ bp[i+1])) | cp[i+1] | dp[i+1];
            uint64_t r3 = (~(ap[i+2] ^ bp[i+2])) | cp[i+2] | dp[i+2];
            uint64_t r4 = (~(ap[i+3] ^ bp[i+3])) | cp[i+3] | dp[i+3];
            
            if ((r1 & r2 & r3 & r4) != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
    }

    // ======================================
    // 5. 如果不满足条件，直接返回
    // ======================================
    if (!all_ones) {
        return false;
    }

    // ======================================
    // 6. 第二阶段：更新结果
    // ======================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i zero = _mm256_setzero_si256();
        
        for (size_t i = 0; i < n; i += 4) {
            __m256i va = _mm256_loadu_si256((__m256i const*)(ap + i));
            __m256i vb = _mm256_loadu_si256((__m256i const*)(bp + i));
            __m256i vc = _mm256_loadu_si256((__m256i const*)(cp + i));
            __m256i vd = _mm256_loadu_si256((__m256i const*)(dp + i));
            
            // tt1._self_tt = a | (b & c)
            __m256i b_and_c = _mm256_and_si256(vb, vc);
            __m256i t1 = _mm256_or_si256(va, b_and_c);
            _mm256_storeu_si256((__m256i*)(ap + i), t1);
            
            // tt2._self_tt = (a & d) | b
            __m256i a_and_d = _mm256_and_si256(va, vd);
            __m256i t2 = _mm256_or_si256(a_and_d, vb);
            _mm256_storeu_si256((__m256i*)(bp + i), t2);
            
            // dc清零
            _mm256_storeu_si256((__m256i*)(cp + i), zero);
            _mm256_storeu_si256((__m256i*)(dp + i), zero);
        }
        #endif
    } else {
        // 标量版本
        for (size_t i = 0; i < n; i += 4) {
            for (size_t j = 0; j < 4; ++j) {
                size_t idx = i + j;
                uint64_t a_val = ap[idx];
                uint64_t b_val = bp[idx];
                uint64_t c_val = cp[idx];
                uint64_t d_val = dp[idx];
                
                ap[idx] = a_val | (b_val & c_val);
                bp[idx] = (a_val & d_val) | b_val;
                cp[idx] = 0;
                dp[idx] = 0;
            }
        }
    }

    return true;
}

/*!
dc_truth_table的两个关键成员变量_self_tt和_dc是dynamic_truth_table类型，
dynamic_truth_table类型的核心成员变量是_bits是std::vector<uint64_t>类型，
一个n变量的真值表有2^n位，需要用2^n/uint64_t个uint64_t来表示，
若真值表的位数不超过64也是使用一个uint64_t来表示，但是有效位放在高位，低位补0，
例如一个四变量的真值表0110100100010111使用一个uint64_t来表示，则有效位为0110100100010111，低位补0，实际表示为0000000000000000000000000000000000000000000000000110100100010111        


res._sefl_tt = ((~a) & b) | (a & (~b)) | c | d
res._dc = 全0
若res._sefl_tt = ((~a) & b) | (a & (~b)) | c | d 结果为全1则将输入的tt1和tt2做如下修改：
tt1._self_tt = a | ((~b) & c)
tt2._self_tt = ((~a) & (~c) & d) | b
tt1._dc = 全0
tt2._dc = 全0
其中a = tt1._self_tt, b = tt2._self_tt, c = tt1._dc, d = tt2._dc
*/
inline bool verdict_negate_op(dc_truth_table& tt1, dc_truth_table& tt2)
{
    // ======================================
    // 1. 基本一致性检查
    // ======================================
    assert(tt1._self_tt.num_vars() == tt2._self_tt.num_vars());
    assert(tt1._dc.num_vars()      == tt2._dc.num_vars());

    auto& a = tt1._self_tt;
    auto& b = tt2._self_tt;
    auto& c = tt1._dc;
    auto& d = tt2._dc;

    const size_t n = a._bits.size();
    
    // ======================================
    // 2. 小数据量处理（变量数 ≤ 7）
    // ======================================
    if (n < 4) {
        bool all_ones = true;
        for (size_t i = 0; i < n; ++i) {
            uint64_t r = (a._bits[i] ^ b._bits[i]) | c._bits[i] | d._bits[i];
            if (r != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
        
        if (!all_ones) {
            return false;
        }
        
        for (size_t i = 0; i < n; ++i) {
            uint64_t a_val = a._bits[i];
            uint64_t b_val = b._bits[i];
            uint64_t c_val = c._bits[i];
            uint64_t d_val = d._bits[i];
            
            a._bits[i] = a_val | ((~b_val) & c_val);
            b._bits[i] = ((~a_val) & (~c_val) & d_val) | b_val;
            c._bits[i] = 0;
            d._bits[i] = 0;
        }
        return true;
    }
    
    // ======================================
    // 3. 大数据量处理（变量数 ≥ 8）
    // ======================================
    uint64_t* ap = a._bits.data();
    uint64_t* bp = b._bits.data();
    uint64_t* cp = c._bits.data();
    uint64_t* dp = d._bits.data();
    
    const bool use_simd = can_use_simd_now(n);
    bool all_ones = true;

    // ======================================
    // 4. 第一阶段：计算并检查res_self
    //    res_self = (a ^ b) | c | d
    // ======================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i ones = _mm256_set1_epi64x(-1LL);
        
        for (size_t i = 0; i < n; i += 4) {
            __m256i va = _mm256_loadu_si256((__m256i const*)(ap + i));
            __m256i vb = _mm256_loadu_si256((__m256i const*)(bp + i));
            __m256i vc = _mm256_loadu_si256((__m256i const*)(cp + i));
            __m256i vd = _mm256_loadu_si256((__m256i const*)(dp + i));
            
            // 计算 (a ^ b) | c | d
            __m256i axb = _mm256_xor_si256(va, vb);
            __m256i tmp = _mm256_or_si256(axb, vc);
            __m256i r = _mm256_or_si256(tmp, vd);
            
            // 检查r是否等于全1
            __m256i cmp = _mm256_cmpeq_epi64(r, ones);
            if (_mm256_movemask_epi8(cmp) != -1) {
                all_ones = false;
                break;
            }
        }
        #endif
    } else {
        // 标量版本 - 手动展开循环
        for (size_t i = 0; i < n; i += 4) {
            uint64_t r1 = (ap[i] ^ bp[i]) | cp[i] | dp[i];
            uint64_t r2 = (ap[i+1] ^ bp[i+1]) | cp[i+1] | dp[i+1];
            uint64_t r3 = (ap[i+2] ^ bp[i+2]) | cp[i+2] | dp[i+2];
            uint64_t r4 = (ap[i+3] ^ bp[i+3]) | cp[i+3] | dp[i+3];
            
            if ((r1 & r2 & r3 & r4) != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
    }

    // ======================================
    // 5. 如果不满足条件，直接返回
    // ======================================
    if (!all_ones) {
        return false;
    }

    // ======================================
    // 6. 第二阶段：更新结果
    // ======================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i zero = _mm256_setzero_si256();
        __m256i ones = _mm256_set1_epi64x(-1LL);
        
        for (size_t i = 0; i < n; i += 4) {
            __m256i va = _mm256_loadu_si256((__m256i const*)(ap + i));
            __m256i vb = _mm256_loadu_si256((__m256i const*)(bp + i));
            __m256i vc = _mm256_loadu_si256((__m256i const*)(cp + i));
            __m256i vd = _mm256_loadu_si256((__m256i const*)(dp + i));
            
            // ~b
            __m256i not_b = _mm256_xor_si256(vb, ones);
            
            // tt1._self_tt = a | ((~b) & c)
            __m256i not_b_and_c = _mm256_and_si256(not_b, vc);
            __m256i t1 = _mm256_or_si256(va, not_b_and_c);
            _mm256_storeu_si256((__m256i*)(ap + i), t1);
            
            // ~a, ~c
            __m256i not_a = _mm256_xor_si256(va, ones);
            __m256i not_c = _mm256_xor_si256(vc, ones);
            
            // (~a) & (~c) & d
            __m256i not_a_and_not_c = _mm256_and_si256(not_a, not_c);
            __m256i not_a_not_c_and_d = _mm256_and_si256(not_a_and_not_c, vd);
            
            // tt2._self_tt = ((~a) & (~c) & d) | b
            __m256i t2 = _mm256_or_si256(not_a_not_c_and_d, vb);
            _mm256_storeu_si256((__m256i*)(bp + i), t2);
            
            // dc清零
            _mm256_storeu_si256((__m256i*)(cp + i), zero);
            _mm256_storeu_si256((__m256i*)(dp + i), zero);
        }
        #endif
    } else {
        // 标量版本
        for (size_t i = 0; i < n; i += 4) {
            for (size_t j = 0; j < 4; ++j) {
                size_t idx = i + j;
                uint64_t a_val = ap[idx];
                uint64_t b_val = bp[idx];
                uint64_t c_val = cp[idx];
                uint64_t d_val = dp[idx];
                
                ap[idx] = a_val | ((~b_val) & c_val);
                bp[idx] = ((~a_val) & (~c_val) & d_val) | b_val;
                cp[idx] = 0;
                dp[idx] = 0;
            }
        }
    }

    return true;
}

/*!
dc_truth_table的两个关键成员变量_self_tt和_dc是dynamic_truth_table类型，
dynamic_truth_table类型的核心成员变量是_bits是std::vector<uint64_t>类型，
一个n变量的真值表有2^n位，需要用2^n/uint64_t个uint64_t来表示，
若真值表的位数不超过64也是使用一个uint64_t来表示，但是有效位放在高位，低位补0，
例如一个四变量的真值表0110100100010111使用一个uint64_t来表示，则有效位为0110100100010111，低位补0，实际表示为0000000000000000000000000000000000000000000000000110100100010111        


res._sefl_tt = (~a)
res._dc = 0
若res._sefl_tt = (~a) 结果为全1则对输入的tt做如下修改：
tt._self_tt = a
tt._dc = 全0

其中a = tt1._self_tt
*/
inline bool verdict_all_0_op(dc_truth_table& tt)
{
    // ======================================
    // 1. 基本检查
    // ======================================
    auto& a = tt._self_tt;
    auto& dc = tt._dc;

    const size_t n = a._bits.size();
    
    // ======================================
    // 2. 小数据量处理（变量数 ≤ 7）
    // ======================================
    if (n < 4) {
        bool all_ones = true;
        for (size_t i = 0; i < n; ++i) {
            uint64_t r = ~a._bits[i];
            if (r != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
        
        if (!all_ones) {
            return false;
        }
        
        // 修改输入：tt._self_tt = a, tt._dc = 全0
        for (size_t i = 0; i < n; ++i) {
            // tt._self_tt 保持不变（已经是 a）
            dc._bits[i] = 0;
        }
        return true;
    }
    
    // ======================================
    // 3. 大数据量处理（变量数 ≥ 8）
    // ======================================
    assert(n % 4 == 0);
    
    uint64_t* ap = a._bits.data();
    uint64_t* dcp = dc._bits.data();
    
    const bool use_simd = can_use_simd_now(n);
    bool all_ones = true;

    // ======================================
    // 4. 第一阶段：检查 ~a 是否为全1
    // ======================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i ones = _mm256_set1_epi64x(-1LL);
        
        for (size_t i = 0; i < n; i += 4) {
            __m256i va = _mm256_loadu_si256((__m256i const*)(ap + i));
            
            // 计算 ~a
            __m256i not_a = _mm256_xor_si256(va, ones);
            
            // 检查not_a是否等于全1
            __m256i cmp = _mm256_cmpeq_epi64(not_a, ones);
            if (_mm256_movemask_epi8(cmp) != -1) {
                all_ones = false;
                break;
            }
        }
        #endif
    } else {
        // 标量版本
        for (size_t i = 0; i < n; i += 4) {
            uint64_t r1 = ~ap[i];
            uint64_t r2 = ~ap[i+1];
            uint64_t r3 = ~ap[i+2];
            uint64_t r4 = ~ap[i+3];
            
            if ((r1 & r2 & r3 & r4) != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
    }

    // ======================================
    // 5. 如果不满足条件，直接返回
    // ======================================
    if (!all_ones) {
        return false;
    }

    // ======================================
    // 6. 第二阶段：更新结果（dc清零）
    // ======================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i zero = _mm256_setzero_si256();
        
        for (size_t i = 0; i < n; i += 4) {
            _mm256_storeu_si256((__m256i*)(dcp + i), zero);
        }
        #endif
    } else {
        // 标量版本
        for (size_t i = 0; i < n; i += 4) {
            dcp[i] = 0;
            dcp[i+1] = 0;
            dcp[i+2] = 0;
            dcp[i+3] = 0;
        }
    }

    return true;
}

/*!
dc_truth_table的两个关键成员变量_self_tt和_dc是dynamic_truth_table类型，
dynamic_truth_table类型的核心成员变量是_bits是std::vector<uint64_t>类型，
一个n变量的真值表有2^n位，需要用2^n/uint64_t个uint64_t来表示，
若真值表的位数不超过64也是使用一个uint64_t来表示，但是有效位放在高位，低位补0，
例如一个四变量的真值表0110100100010111使用一个uint64_t来表示，则有效位为0110100100010111，低位补0，实际表示为0000000000000000000000000000000000000000000000000110100100010111        


res._sefl_tt = a+b
res._dc = 全0
若res._sefl_tt = a+b 结果为全1则对输入的tt做如下修改：
tt._self_tt = a+b
tt._dc = 全0

其中a = tt1._self_tt, b=tt1._dc
*/
inline bool verdict_all_1_op(dc_truth_table& tt)
{
    // ======================================
    // 1. 基本检查
    // ======================================
    auto& a = tt._self_tt;
    auto& b = tt._dc;

    const size_t n = a._bits.size();
    
    // ======================================
    // 2. 小数据量处理（变量数 ≤ 7）
    // ======================================
    if (n < 4) {
        bool all_ones = true;
        for (size_t i = 0; i < n; ++i) {
            uint64_t r = a._bits[i] | b._bits[i];
            if (r != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
        
        if (!all_ones) {
            return false;
        }
        
        // 修改输入：tt._self_tt = a+b, tt._dc = 全0
        for (size_t i = 0; i < n; ++i) {
            a._bits[i] = a._bits[i] | b._bits[i];
            b._bits[i] = 0;
        }
        return true;
    }
    
    // ======================================
    // 3. 大数据量处理（变量数 ≥ 8）
    // ======================================
    assert(n % 4 == 0);
    
    uint64_t* ap = a._bits.data();
    uint64_t* bp = b._bits.data();
    
    const bool use_simd = can_use_simd_now(n);
    bool all_ones = true;

    // ======================================
    // 4. 第一阶段：检查 a+b 是否为全1
    // ======================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i ones = _mm256_set1_epi64x(-1LL);
        
        for (size_t i = 0; i < n; i += 4) {
            __m256i va = _mm256_loadu_si256((__m256i const*)(ap + i));
            __m256i vb = _mm256_loadu_si256((__m256i const*)(bp + i));
            
            // 计算 a | b
            __m256i r = _mm256_or_si256(va, vb);
            
            // 检查r是否等于全1
            __m256i cmp = _mm256_cmpeq_epi64(r, ones);
            if (_mm256_movemask_epi8(cmp) != -1) {
                all_ones = false;
                break;
            }
        }
        #endif
    } else {
        // 标量版本
        for (size_t i = 0; i < n; i += 4) {
            uint64_t r1 = ap[i] | bp[i];
            uint64_t r2 = ap[i+1] | bp[i+1];
            uint64_t r3 = ap[i+2] | bp[i+2];
            uint64_t r4 = ap[i+3] | bp[i+3];
            
            if ((r1 & r2 & r3 & r4) != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
    }

    // ======================================
    // 5. 如果不满足条件，直接返回
    // ======================================
    if (!all_ones) {
        return false;
    }

    // ======================================
    // 6. 第二阶段：更新结果
    // ======================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i zero = _mm256_setzero_si256();
        
        for (size_t i = 0; i < n; i += 4) {
            __m256i va = _mm256_loadu_si256((__m256i const*)(ap + i));
            __m256i vb = _mm256_loadu_si256((__m256i const*)(bp + i));
            
            // tt._self_tt = a | b
            __m256i r = _mm256_or_si256(va, vb);
            _mm256_storeu_si256((__m256i*)(ap + i), r);
            
            // tt._dc = 全0
            _mm256_storeu_si256((__m256i*)(bp + i), zero);
        }
        #endif
    } else {
        // 标量版本
        for (size_t i = 0; i < n; i += 4) {
            ap[i] = ap[i] | bp[i];
            ap[i+1] = ap[i+1] | bp[i+1];
            ap[i+2] = ap[i+2] | bp[i+2];
            ap[i+3] = ap[i+3] | bp[i+3];
            bp[i] = 0;
            bp[i+1] = 0;
            bp[i+2] = 0;
            bp[i+3] = 0;
        }
    }

    return true;
}




/*!
dc_truth_table的两个关键成员变量_self_tt和_dc是dynamic_truth_table类型，
dynamic_truth_table类型的核心成员变量是_bits是std::vector<uint64_t>类型，
一个n变量的真值表有2^n位，需要用2^n/uint64_t个uint64_t来表示，
若真值表的位数不超过64也是使用一个uint64_t来表示，但是有效位放在高位，低位补0，
例如一个四变量的真值表0110100100010111使用一个uint64_t来表示，则有效位为0110100100010111，低位补0，实际表示为0000000000000000000000000000000000000000000000000110100100010111        


res._sefl_tt = ~a |b |d
res._dc = 全0
若res._sefl_tt = ~a |b |d 结果为全1则返回true，否则返回false，
不改变输入值
*/
inline bool const_verdict_implies_op(const dc_truth_table& tt1, const dc_truth_table& tt2)
{
    // ================================
    // 1. 基本合法性检查
    // ================================
    assert(tt1._self_tt.num_vars() == tt2._self_tt.num_vars());
    assert(tt1._dc.num_vars()      == tt2._dc.num_vars());

    const auto& f1_vec  = tt1._self_tt._bits;
    const auto& f2_vec = tt2._self_tt._bits;
    const auto& dc2_vec = tt2._dc._bits;

    const size_t n = f1_vec.size();
    
    // ================================
    // 2. 小数据量处理（变量数 ≤ 7，即 n < 4）
    // ================================
    if (n < 4) {
        for (size_t i = 0; i < n; ++i) {
            uint64_t r = (~f1_vec[i]) | f2_vec[i] | dc2_vec[i];
            if (r != UINT64_MAX) {
                return false;
            }
        }
        return true;
    }
    
    // ================================
    // 3. 大数据量处理（变量数 ≥ 8）
    // ================================
    assert(n % 4 == 0);
    
    const uint64_t* f1p = f1_vec.data();
    const uint64_t* f2p = f2_vec.data();
    const uint64_t* c2p = dc2_vec.data();

    const bool use_simd = can_use_simd_now(n);
    bool all_ones = true;

    // ================================
    // 4. 计算阶段
    // ================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i const_ones = _mm256_set1_epi64x(-1LL);
        
        for (size_t i = 0; i < n; i += 4) {
            __m256i vf1 = _mm256_loadu_si256((__m256i const*)(f1p + i));
            __m256i vf2 = _mm256_loadu_si256((__m256i const*)(f2p + i));
            __m256i vc2 = _mm256_loadu_si256((__m256i const*)(c2p + i));
            
            // 计算 (~f1) | f2 | dc2
            __m256i not_f1 = _mm256_xor_si256(vf1, const_ones); 
            __m256i tmp    = _mm256_or_si256(not_f1, vf2);
            __m256i r      = _mm256_or_si256(tmp, vc2);
            
            // 检查r是否等于全1
            __m256i cmp = _mm256_cmpeq_epi64(r, const_ones);
            if (_mm256_movemask_epi8(cmp) != -1) {
                all_ones = false;
                break;
            }
        }
        #endif
    } else {
        // 标量版本
        for (size_t i = 0; i < n; i += 4) {
            uint64_t r1 = (~f1p[i])   | f2p[i]   | c2p[i];
            uint64_t r2 = (~f1p[i+1]) | f2p[i+1] | c2p[i+1];
            uint64_t r3 = (~f1p[i+2]) | f2p[i+2] | c2p[i+2];
            uint64_t r4 = (~f1p[i+3]) | f2p[i+3] | c2p[i+3];
            
            if ((r1 & r2 & r3 & r4) != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
    }

    return all_ones;
}

/*!
dc_truth_table的两个关键成员变量_self_tt和_dc是dynamic_truth_table类型，
dynamic_truth_table类型的核心成员变量是_bits是std::vector<uint64_t>类型，
一个n变量的真值表有2^n位，需要用2^n/uint64_t个uint64_t来表示，
若真值表的位数不超过64也是使用一个uint64_t来表示，但是有效位放在高位，低位补0，
例如一个四变量的真值表0110100100010111使用一个uint64_t来表示，则有效位为0110100100010111，低位补0，实际表示为0000000000000000000000000000000000000000000000000110100100010111        


res._sefl_tt = ((~a) & (~b)) | (a & b) | c | d
res._dc = 全0
不改变输入值
若res._sefl_tt为全1则返回true，否则返回false
*/
inline bool const_verdict_equals_op(const dc_truth_table& tt1, const dc_truth_table& tt2)
{
    // ======================================
    // 1. 基本一致性检查
    // ======================================
    assert(tt1._self_tt.num_vars() == tt2._self_tt.num_vars());
    assert(tt1._dc.num_vars()      == tt2._dc.num_vars());

    const auto& a_vec = tt1._self_tt._bits;
    const auto& b_vec = tt2._self_tt._bits;
    const auto& c_vec = tt1._dc._bits;
    const auto& d_vec = tt2._dc._bits;

    const size_t n = a_vec.size();

    // ======================================
    // 2. 小数据量处理（变量数 ≤ 7，即 n < 4）
    // ======================================
    if (n < 4) {
        for (size_t i = 0; i < n; ++i) {
            uint64_t r = (~(a_vec[i] ^ b_vec[i])) | c_vec[i] | d_vec[i];
            if (r != UINT64_MAX) {
                return false;
            }
        }
        return true;
    }
    
    // ======================================
    // 3. 大数据量处理（变量数 ≥ 8）
    // ======================================
    assert(n % 4 == 0);
    
    const uint64_t* ap = a_vec.data();
    const uint64_t* bp = b_vec.data();
    const uint64_t* cp = c_vec.data();
    const uint64_t* dp = d_vec.data();
    
    const bool use_simd = can_use_simd_now(n);
    bool all_ones = true;

    // ======================================
    // 4. 计算阶段
    // ======================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i const_ones = _mm256_set1_epi64x(-1LL);
        
        for (size_t i = 0; i < n; i += 4) {
            __m256i va = _mm256_loadu_si256((__m256i const*)(ap + i));
            __m256i vb = _mm256_loadu_si256((__m256i const*)(bp + i));
            __m256i vc = _mm256_loadu_si256((__m256i const*)(cp + i));
            __m256i vd = _mm256_loadu_si256((__m256i const*)(dp + i));
            
            // 计算 ~(a ^ b) | c | d
            __m256i axb = _mm256_xor_si256(va, vb);
            __m256i xnor_ab = _mm256_xor_si256(axb, const_ones);
            __m256i tmp = _mm256_or_si256(xnor_ab, vc);
            __m256i r = _mm256_or_si256(tmp, vd);
            
            // 检查r是否等于全1
            __m256i cmp = _mm256_cmpeq_epi64(r, const_ones);
            if (_mm256_movemask_epi8(cmp) != -1) {
                all_ones = false;
                break;
            }
        }
        #endif
    } else {
        // 标量版本
        for (size_t i = 0; i < n; i += 4) {
            uint64_t r1 = (~(ap[i]   ^ bp[i]))   | cp[i]   | dp[i];
            uint64_t r2 = (~(ap[i+1] ^ bp[i+1])) | cp[i+1] | dp[i+1];
            uint64_t r3 = (~(ap[i+2] ^ bp[i+2])) | cp[i+2] | dp[i+2];
            uint64_t r4 = (~(ap[i+3] ^ bp[i+3])) | cp[i+3] | dp[i+3];
            
            if ((r1 & r2 & r3 & r4) != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
    }

    return all_ones;
}

/*!
dc_truth_table的两个关键成员变量_self_tt和_dc是dynamic_truth_table类型，
dynamic_truth_table类型的核心成员变量是_bits是std::vector<uint64_t>类型，
一个n变量的真值表有2^n位，需要用2^n/uint64_t个uint64_t来表示，
若真值表的位数不超过64也是使用一个uint64_t来表示，但是有效位放在高位，低位补0，
例如一个四变量的真值表0110100100010111使用一个uint64_t来表示，则有效位为0110100100010111，低位补0，实际表示为0000000000000000000000000000000000000000000000000110100100010111        


res._sefl_tt = ((~a) & b) | (a & (~b)) | c | d
res._dc = 全0
不改变输入值
若res._sefl_tt = ((~a) & b) | (a & (~b)) | c | d 结果为全1则返回true，否则返回false
*/
inline bool const_verdict_negate_op(const dc_truth_table& tt1, const dc_truth_table& tt2)
{
    // ======================================
    // 1. 基本一致性检查
    // ======================================
    assert(tt1._self_tt.num_vars() == tt2._self_tt.num_vars());
    assert(tt1._dc.num_vars()      == tt2._dc.num_vars());

    const auto& a_vec = tt1._self_tt._bits;
    const auto& b_vec = tt2._self_tt._bits;
    const auto& c_vec = tt1._dc._bits;
    const auto& d_vec = tt2._dc._bits;

    const size_t n = a_vec.size();
    const auto num_vars = tt1._self_tt.num_vars();

    // ======================================
    // 2. 小数据量处理（变量数 ≤ 7）
    // ======================================
    if (n < 4) {
        uint64_t mask = UINT64_MAX;
        if (num_vars < 6) {
            mask = (uint64_t(1) << (1ULL << num_vars)) - 1;
        }

        for (size_t i = 0; i < n; ++i) {
            uint64_t r = (a_vec[i] ^ b_vec[i]) | c_vec[i] | d_vec[i];
            
            if (num_vars < 6 && i == 0) {
                r |= ~mask; 
            }

            if (r != UINT64_MAX) {
                return false;
            }
        }
        
        return true;
    }
    
    // ======================================
    // 3. 大数据量处理（变量数 ≥ 8）
    // ======================================
    const uint64_t* ap = a_vec.data();
    const uint64_t* bp = b_vec.data();
    const uint64_t* cp = c_vec.data();
    const uint64_t* dp = d_vec.data();
    
    const bool use_simd = can_use_simd_now(n);
    bool all_ones = true;

    // ======================================
    // 4. 计算阶段
    // ======================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i const_ones = _mm256_set1_epi64x(-1LL);
        
        for (size_t i = 0; i < n; i += 4) {
            __m256i va = _mm256_loadu_si256((__m256i const*)(ap + i));
            __m256i vb = _mm256_loadu_si256((__m256i const*)(bp + i));
            __m256i vc = _mm256_loadu_si256((__m256i const*)(cp + i));
            __m256i vd = _mm256_loadu_si256((__m256i const*)(dp + i));
            
            // 计算 (a ^ b) | c | d
            __m256i axb = _mm256_xor_si256(va, vb);
            __m256i tmp = _mm256_or_si256(axb, vc);
            __m256i r   = _mm256_or_si256(tmp, vd);
            
            // 检查r是否等于全1
            __m256i cmp = _mm256_cmpeq_epi64(r, const_ones);
            if (_mm256_movemask_epi8(cmp) != -1) {
                all_ones = false;
                break;
            }
        }
        #endif
    } else {
        // 标量版本
        for (size_t i = 0; i < n; i += 4) {
            uint64_t r1 = (ap[i]   ^ bp[i])   | cp[i]   | dp[i];
            uint64_t r2 = (ap[i+1] ^ bp[i+1]) | cp[i+1] | dp[i+1];
            uint64_t r3 = (ap[i+2] ^ bp[i+2]) | cp[i+2] | dp[i+2];
            uint64_t r4 = (ap[i+3] ^ bp[i+3]) | cp[i+3] | dp[i+3];
            
            if ((r1 & r2 & r3 & r4) != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
    }

    return all_ones;
}

/*!
dc_truth_table的两个关键成员变量_self_tt和_dc是dynamic_truth_table类型，
dynamic_truth_table类型的核心成员变量是_bits是std::vector<uint64_t>类型，
一个n变量的真值表有2^n位，需要用2^n/uint64_t个uint64_t来表示，
若真值表的位数不超过64也是使用一个uint64_t来表示，但是有效位放在高位，低位补0，
例如一个四变量的真值表0110100100010111使用一个uint64_t来表示，则有效位为0110100100010111，低位补0，实际表示为0000000000000000000000000000000000000000000000000110100100010111        


res._sefl_tt = (~a)
res._dc = 0
若res._sefl_tt = (~a) 结果为全1则返回true，否则返回false
其中a = tt1._self_tt
*/
inline bool const_verdict_all_0_op(const dc_truth_table& tt)
{
    // ======================================
    // 1. 基本检查
    // ======================================
    const auto& a_vec = tt._self_tt._bits;
    const size_t n = a_vec.size();
    
    // ======================================
    // 2. 小数据量处理（变量数 ≤ 7）
    // ======================================
    if (n < 4) {
        for (size_t i = 0; i < n; ++i) {
            uint64_t r = ~a_vec[i];
            if (r != UINT64_MAX) {
                return false;
            }
        }
        return true;
    }
    
    // ======================================
    // 3. 大数据量处理（变量数 ≥ 8）
    // ======================================
    assert(n % 4 == 0);
    
    const uint64_t* ap = a_vec.data();
    const bool use_simd = can_use_simd_now(n);
    bool all_ones = true;

    // ======================================
    // 4. 计算阶段
    // ======================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i const_ones = _mm256_set1_epi64x(-1LL);
        
        for (size_t i = 0; i < n; i += 4) {
            __m256i va = _mm256_loadu_si256((__m256i const*)(ap + i));
            
            // 计算 ~a
            __m256i not_a = _mm256_xor_si256(va, const_ones);
            
            // 检查not_a是否等于全1
            __m256i cmp = _mm256_cmpeq_epi64(not_a, const_ones);
            if (_mm256_movemask_epi8(cmp) != -1) {
                all_ones = false;
                break;
            }
        }
        #endif
    } else {
        // 标量版本
        for (size_t i = 0; i < n; i += 4) {
            uint64_t r1 = ~ap[i];
            uint64_t r2 = ~ap[i+1];
            uint64_t r3 = ~ap[i+2];
            uint64_t r4 = ~ap[i+3];
            
            if ((r1 & r2 & r3 & r4) != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
    }

    return all_ones;
}

/*!
dc_truth_table的两个关键成员变量_self_tt和_dc是dynamic_truth_table类型，
dynamic_truth_table类型的核心成员变量是_bits是std::vector<uint64_t>类型，
一个n变量的真值表有2^n位，需要用2^n/uint64_t个uint64_t来表示，
若真值表的位数不超过64也是使用一个uint64_t来表示，但是有效位放在高位，低位补0，
例如一个四变量的真值表0110100100010111使用一个uint64_t来表示，则有效位为0110100100010111，低位补0，实际表示为0000000000000000000000000000000000000000000000000110100100010111        


res._sefl_tt = a+b
res._dc = 全0
若res._sefl_tt = a+b 结果为全1则返回true，否则返回false

其中a = tt1._self_tt, b=tt1._dc
*/
inline bool const_verdict_all_1_op(const dc_truth_table& tt)
{
    // ======================================
    // 1. 基本检查
    // ======================================
    const auto& a_vec = tt._self_tt._bits;
    const auto& b_vec = tt._dc._bits;
    const size_t n = a_vec.size();
    
    // ======================================
    // 2. 小数据量处理（变量数 ≤ 7）
    // ======================================
    if (n < 4) {
        for (size_t i = 0; i < n; ++i) {
            uint64_t r = a_vec[i] | b_vec[i];
            if (r != UINT64_MAX) {
                return false;
            }
        }
        return true;
    }
    
    // ======================================
    // 3. 大数据量处理（变量数 ≥ 8）
    // ======================================
    assert(n % 4 == 0);
    
    const uint64_t* ap = a_vec.data();
    const uint64_t* bp = b_vec.data();

    const bool use_simd = can_use_simd_now(n);
    bool all_ones = true;

    // ======================================
    // 4. 计算阶段
    // ======================================
    if (use_simd) {
        #if defined(__AVX2__)
        __m256i const_ones = _mm256_set1_epi64x(-1LL);
        
        for (size_t i = 0; i < n; i += 4) {
            __m256i va = _mm256_loadu_si256((__m256i const*)(ap + i));
            __m256i vb = _mm256_loadu_si256((__m256i const*)(bp + i));
            
            // 计算 a | b
            __m256i r = _mm256_or_si256(va, vb);
            
            // 检查r是否等于全1
            __m256i cmp = _mm256_cmpeq_epi64(r, const_ones);
            if (_mm256_movemask_epi8(cmp) != -1) {
                all_ones = false;
                break;
            }
        }
        #endif
    } else {
        // 标量版本
        for (size_t i = 0; i < n; i += 4) {
            uint64_t r1 = ap[i] | bp[i];
            uint64_t r2 = ap[i+1] | bp[i+1];
            uint64_t r3 = ap[i+2] | bp[i+2];
            uint64_t r4 = ap[i+3] | bp[i+3];
            
            if ((r1 & r2 & r3 & r4) != UINT64_MAX) {
                all_ones = false;
                break;
            }
        }
    }

    return all_ones;
}



}
