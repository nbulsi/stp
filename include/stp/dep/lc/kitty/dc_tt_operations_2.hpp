#pragma once
#include <cstdint>
#include <cassert>
#include <immintrin.h>
#include <kitty/avx2_config.hpp>
#include <kitty/constructors.hpp>
#include <kitty/operators.hpp>
#include <kitty/operations.hpp>
#include <kitty/verdict_dc_tt_equal_and_implies2.hpp>
#include <kitty/dynamic_truth_table.hpp>
#include <kitty/dc_truth_table_with_constraint_2.hpp>

/*!
1）dc_truth_table的两个关键成员变量_self_tt和_dc是dynamic_truth_table类型，
2）dynamic_truth_table类型表示真值表，其核心成员变量是_bits是std::vector<uint64_t>类型，
3）一个n变量的真值表有2^n位，需要用2^n/uint64_t个uint64_t来表示
若真值表的位数不超过64也是使用一个uint64_t来表示，但是有效位放在高位，低位补0，
例如一个四变量的真值表0110100100010111使用一个uint64_t来表示，则有效位为0110100100010111，低位补0，实际表示为0000000000000000000000000000000000000000000000000110100100010111        

dc_truth_table中_self_tt是本体真值表，_dc表示无关项，其中无关项位在_self_tt中为0，在_dc中为1
例如一个带有无关项的四变量真值表tt = 0--1001-1110--10（-表示无关项）, 使用dc_truth_table表示为：tt._self_tt 是0001001011100010,tt._dc是0110000100001100

5）对两个dc_truth_table进行binary_operation时要分别对它们的本体真值表（_self_tt）和无关项真值表（_dc）进行运算。

6）请注意，当变量数为0,1,2,3,4,5,6,7时，真值表的位数分别是1,2,4,8,16,32,64,128，分别需要1,1,1,1,1,1,1,2,4个uint64_t来表示，此时_bits的size为1,1,1,1,1,1,1,2,4,这种情况下不会用到simd指令
当变量数为8,9,10,11,12,13,14,15...时，真值表的位数分别是256,512,1024,2048,4096,8192,16384,32768...分别需要4,8,16,32,64,128,256,512...个uint64_t来表示，此时_bits的size为8,16,32,64,128,256,512...都是四的倍数，因此不需要考虑向量大小不是4的倍数时处理剩余元素的情况

*/
namespace kitty
{


/*!
  ============================================================
  1) SIMD 使用条件判断
  ============================================================
*/
static inline bool can_use_simd(size_t size) {
    // 4 × uint64_t = 256-bit batch
    assert(compile_time_has_avx2 && "compile_time_has_avx2 is false");
    return compile_time_has_avx2 && size >= 4;
}

/*
属于OrdinaireOp，对一个dc_truth_table的本体真值表（_self_tt）进行and运算
运算公式如下：
res._self_tt = a & b
其中a = f1._self_tt, b = f2._self_tt
*/
struct and_op {
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept { return a & b; }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        return _mm256_and_si256(a, b);
    }
};

/*
属于OrdinaireOp，对一个dc_truth_table的本体真值表（_self_tt）进行or运算
运算公式如下：
res._self_tt = a | b
其中a = f1._self_tt, b = f2._self_tt
*/
struct or_op {
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept { return a | b; }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        return _mm256_or_si256(a, b);
    }
};

/*
属于OrdinaireOp，对一个dc_truth_table的本体真值表（_self_tt）进行xor运算
运算公式如下：
res._self_tt = ((~a) & b & (~c)) | (a & (~b) & (~d))
其中a = f1._self_tt, b = f2._self_tt, c = f1._dc, d = f2._dc
*/
struct xor_op {
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept { return ((~a) & b & (~c)) | (a & (~b) & (~d)); }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
      // 使用德摩根定律：((~a) & b & (~c)) | (a & (~b) & (~d)) 
        // = (b & ~(a|c)) | (a & ~(b|d))
        __m256i a_or_c = _mm256_or_si256(a, c);   // a|c
        __m256i b_or_d = _mm256_or_si256(b, d);   // b|d
        
        // b & ~(a|c)
        __m256i part1 = _mm256_andnot_si256(a_or_c, b);
        // a & ~(b|d)
        __m256i part2 = _mm256_andnot_si256(b_or_d, a);
        
        // 合并结果
        return _mm256_or_si256(part1, part2);
    }
};

/*
属于OrdinaireOp，对一个dc_truth_table的本体真值表（_self_tt）进行implies运算
运算公式如下：
res._self_tt = ((~a) & (~c)) | b
其中a = f1._self_tt, b = f2._self_tt, c = f1._dc, d = f2._dc
*/
struct implies_op {//(~A & ~C) | B
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept { return ((~a) & (~c)) | b; }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        // 使用德摩根定律：~A & ~C = ~(A|C)
        // 所以 (~A & ~C) | B = ~(A|C) | B
        
        __m256i a_or_c = _mm256_or_si256(a, c);
        __m256i all_ones = _mm256_set1_epi64x(-1);  // 创建全1向量
        __m256i not_a_or_c = _mm256_andnot_si256(a_or_c, all_ones);

        return _mm256_or_si256(not_a_or_c, b);
    }
};

/*
属于OrdinaireOp，对一个dc_truth_table的本体真值表（_self_tt）进行equal运算
运算公式如下：
res._self_tt = (~a & ~b & ~c & ~d) | (a & b)
其中a = f1._self_tt, b = f2._self_tt, c = f1._dc, d = f2._dc
*/
struct equal_op {// a'b'c'd' + ab = (~a & ~b & ~c & ~d) | (a & b)
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept { return ~(a | b | c | d) | (a & b); }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        // 计算 a | b | c | d
        __m256i a_or_b = _mm256_or_si256(a, b);
        __m256i c_or_d = _mm256_or_si256(c, d);
        __m256i a_or_b_or_c_or_d = _mm256_or_si256(a_or_b, c_or_d);
        
        // 计算 ~(a | b | c | d)
        __m256i all_ones = _mm256_set1_epi64x(-1);
        __m256i not_a_or_b_or_c_or_d = _mm256_andnot_si256(a_or_b_or_c_or_d, all_ones);
        
        // 计算 a & b
        __m256i a_and_b = _mm256_and_si256(a, b);
        
        // 合并结果
        return _mm256_or_si256(not_a_or_b_or_c_or_d, a_and_b);
    }
};

/*
属于OrdinaireOp，对一个dc_truth_table的本体真值表（_self_tt）进行negate运算
运算公式如下：
res._self_tt = (~a & b & ~c) | (a & ~b & ~d)
其中a = f1._self_tt, b = f2._self_tt, c = f1._dc, d = f2._dc
*/
struct negate_op {// a'bc' + ab'd' = (~a & b & ~c) | (a & ~b & ~d)
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept { return ((~a & b & ~c) | (a & ~b & ~d)); }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        // ~a & b & ~c
    __m256i part1 = _mm256_and_si256(_mm256_andnot_si256(a, b),_mm256_andnot_si256(c, _mm256_set1_epi64x(-1)));
    
    // a & ~b & ~d
    __m256i part2 = _mm256_and_si256(
        _mm256_andnot_si256(b, a),
        _mm256_andnot_si256(d, _mm256_set1_epi64x(-1))
    );
    
    return _mm256_or_si256(part1, part2);
    }
};

/*
属于OrdinaireOp，对一个dc_truth_table的本体真值表（_self_tt）进行has_var运算
运算公式如下：
res._self_tt = a | b
其中a = f1._self_tt, b = f2._self_tt
*/
struct has_var_op {
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept { return a | b; }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        return _mm256_or_si256(a, b);
    }
};

/*!
   ============================================================
   2) DC Operators
   ============================================================
*/
/*
属于DcOp，对一个dc_truth_table的无关项真值表（_dc）进行and运算
运算公式如下：
res._dc = (a & d) | (b & c) | (c & d)
其中a = f1._self_tt, b = f2._self_tt, c = f1._dc, d = f2._dc
*/
struct dc_and_op {
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept {
        return (a & d) | (b & c) | (c & d);
    }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        return _mm256_or_si256(
            _mm256_or_si256(_mm256_and_si256(a, d), _mm256_and_si256(b, c)),
            _mm256_and_si256(c, d));
    }
};


/*
属于DcOp，对一个dc_truth_table的无关项真值表（_dc）进行or运算
运算公式如下：
res._dc = (~a & d) | (~b & c)
其中a = f1._self_tt, b = f2._self_tt, c = f1._dc, d = f2._dc
*/
struct dc_or_op {
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept {
        return (~a & d) | (~b & c);
    }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        return _mm256_or_si256(
            _mm256_andnot_si256(a, d),
            _mm256_andnot_si256(b, c));
    }
};

/*
属于DcOp，对一个dc_truth_table的无关项真值表（_dc）进行xor运算
运算公式如下：
res._dc = c | d
其中c = f1._dc, d = f2._dc
*/
struct dc_xor_op {
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept {
        return c | d;
    }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        return _mm256_or_si256(c,d);
    }
};

/*
属于DcOp，对一个dc_truth_table的无关项真值表（_dc）进行implies运算
运算公式如下：
res._dc = (a & d) | (~b & c)
其中a = f1._self_tt, b = f2._self_tt, c = f1._dc, d = f2._dc
*/
struct dc_implies_op {
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept {
        return (a & d) | (~b & c);
    }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        __m256i a_and_d = _mm256_and_si256(a, d);
        __m256i not_b_and_c = _mm256_andnot_si256(b, c);
        return _mm256_or_si256(a_and_d, not_b_and_c);
    }
};

/*
属于DcOp，对一个dc_truth_table的无关项真值表（_dc）进行equal运算
运算公式如下：
res._dc = c | d
其中c = f1._dc, d = f2._dc
*/
struct dc_equal_op {
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept {
        return c | d;
    }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        return _mm256_or_si256(c, d);
    }
};

/*
属于DcOp，对一个dc_truth_table的无关项真值表（_dc）进行negate运算
运算公式如下：
res._dc = c | d
其中c = f1._dc, d = f2._dc
*/
struct dc_negate_op {
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept {
        return c | d;
    }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        return _mm256_or_si256(c, d);
    }
};

/*
属于DcOp，对一个dc_truth_table的无关项真值表（_dc）进行has_var运算
运算公式如下：
res._dc = c & d
其中a = f1._self_tt, b = f2._self_tt, c = f1._dc, d = f2._dc
*/
struct dc_has_var_op {
    static inline uint64_t scalar(uint64_t a, uint64_t b, uint64_t c, uint64_t d) noexcept {
        return c & d;
    }

    static inline __m256i simd(__m256i a, __m256i b, __m256i c, __m256i d) noexcept {
        return _mm256_and_si256(c, d);
    }
};

/*!
   ============================================================
   3) 核心执行函数：自动选择 scalar / transform / simd
   根据OrdinaireOp和DcOp的不同，调用不同的函数, 
   其中OrdinaireOp是对一个dc_truth_table的本体真值表（_self_tt）进行运算，
   DcOp是对一个dc_truth_table的无关项真值表（_dc）进行运算
   ============================================================
*/

template<typename OrdinaireOp>
static inline void apply_ordinaire_op(
    const std::vector<uint64_t>& f1,
    const std::vector<uint64_t>& f2,
    const std::vector<uint64_t>& dc1,
    const std::vector<uint64_t>& dc2,
    std::vector<uint64_t>& out)
{
    const size_t n = f1.size();

    if(can_use_simd(n)) {
      // std::cout<<"!!!!!!!!!!!!can_use_simd(n) = true, n = "<<n<<std::endl;
        size_t i = 0;
        for(; i + 4 <= n; i += 4) {
            __m256i a = _mm256_loadu_si256((__m256i*)&f1[i]);
            __m256i b = _mm256_loadu_si256((__m256i*)&f2[i]);
            __m256i c = _mm256_loadu_si256((__m256i*)&dc1[i]);
            __m256i d = _mm256_loadu_si256((__m256i*)&dc2[i]);
            __m256i r = OrdinaireOp::simd(a, b, c, d);
            _mm256_storeu_si256((__m256i*)&out[i], r);
        }
        //for(; i < n; i++) out[i] = OrdinaireOp::scalar(f1[i], f2[i], dc1[i], dc2[i]);
    }
    else {
        for(size_t i = 0; i < n; i++) out[i] = OrdinaireOp::scalar(f1[i], f2[i], dc1[i], dc2[i]);
    }
}

template<typename DcOp>
static inline void apply_dc_op(
    const std::vector<uint64_t>& a,
    const std::vector<uint64_t>& b,
    const std::vector<uint64_t>& c,
    const std::vector<uint64_t>& d,
    std::vector<uint64_t>& out)
{
    const size_t n = a.size();

    if(can_use_simd(n)) {
        size_t i = 0;
        for(; i + 4 <= n; i += 4) {
            __m256i v1 = _mm256_loadu_si256((__m256i*)&a[i]);
            __m256i v2 = _mm256_loadu_si256((__m256i*)&b[i]);
            __m256i v3 = _mm256_loadu_si256((__m256i*)&c[i]);
            __m256i v4 = _mm256_loadu_si256((__m256i*)&d[i]);
            __m256i r  = DcOp::simd(v1, v2, v3, v4);
            _mm256_storeu_si256((__m256i*)&out[i], r);
        }
        //for(; i < n; i++) out[i] = DcOp::scalar(a[i], b[i], c[i], d[i]);
    }
    else {
        for(size_t i = 0; i < n; i++)
            out[i] = DcOp::scalar(a[i], b[i], c[i], d[i]);
    }
}

/*!
   ============================================================
   4) dc_binary_operation 统一入口，根据OrdinaireOp和DcOp的不同，调用不同的函数
        其中OrdinaireOp是对一个dc_truth_table的本体真值表（_self_tt）进行运算，
        DcOp是对一个dc_truth_table的无关项真值表（_dc）进行运算
   ============================================================
*/

template<typename OrdinaireOp, typename DcOp>
dc_truth_table dc_tt_binary_operation(const dc_truth_table& f1,
                                   const dc_truth_table& f2)
{
    assert(f1._self_tt.num_vars() == f2._self_tt.num_vars());
    assert(f1._dc.num_vars() == f2._dc.num_vars());

    dc_truth_table result = f1.construct();
    
    apply_ordinaire_op<OrdinaireOp>(f1._self_tt._bits, f2._self_tt._bits, f1._dc._bits, f2._dc._bits, result._self_tt._bits);
    result._self_tt.mask_bits();

    apply_dc_op<DcOp>(f1._self_tt._bits, f2._self_tt._bits,
                              f1._dc._bits, f2._dc._bits,
                              result._dc._bits);

    result._dc.mask_bits();
    return result;
}



/*!
输入三个dc_truth_table类型真值表，分别表示sel, then_tt, else_tt, 输出一个dc_truth_table类型真值表
运算公式如下：
res._self_tt = ((~a) & c) | (a & b)
res._dc = ((~a) & e) | (a & d )
其中a = sel._self_tt, b = then_tt._self_tt, c = else_tt._self_tt, d = then_tt._dc, e = else_tt._dc

*/
inline dc_truth_table dc_mux_tt( const dc_truth_table& sel, const dc_truth_table& then_tt, const dc_truth_table& else_tt )
{
    assert(sel._self_tt.num_vars() == then_tt._self_tt.num_vars());
    assert(sel._self_tt.num_vars() == else_tt._self_tt.num_vars());
    assert(sel._dc.num_vars() == then_tt._dc.num_vars());
    assert(sel._dc.num_vars() == else_tt._dc.num_vars());

    dc_truth_table result = sel.construct();
    
    const size_t n = sel._self_tt._bits.size();
    
    // 变量定义：a = sel._self_tt, b = then_tt._self_tt, c = else_tt._self_tt
    //          d = then_tt._dc, e = else_tt._dc
    
    // 计算 res._self_tt = ((~a) & c) | (a & b)
    if (can_use_simd(n)) {
        size_t i = 0;
        const __m256i ones = _mm256_set1_epi64x(-1LL);
        
        for (; i + 4 <= n; i += 4) {
            __m256i a = _mm256_loadu_si256((const __m256i*)&sel._self_tt._bits[i]);
            __m256i b = _mm256_loadu_si256((const __m256i*)&then_tt._self_tt._bits[i]);
            __m256i c = _mm256_loadu_si256((const __m256i*)&else_tt._self_tt._bits[i]);
            
            // (~a) & c
            __m256i not_a = _mm256_xor_si256(a, ones);
            __m256i part1 = _mm256_and_si256(not_a, c);
            
            // a & b
            __m256i part2 = _mm256_and_si256(a, b);
            
            // ((~a) & c) | (a & b)
            __m256i rself = _mm256_or_si256(part1, part2);
            
            _mm256_storeu_si256((__m256i*)&result._self_tt._bits[i], rself);
        }
        
        // 处理剩余元素
        // for (; i < n; ++i) {
        //     uint64_t a = sel._self_tt._bits[i];
        //     uint64_t b = then_tt._self_tt._bits[i];
        //     uint64_t c = else_tt._self_tt._bits[i];
        //     result._self_tt._bits[i] = ((~a) & c) | (a & b);
        // }
    }
    else {
        for (size_t i = 0; i < n; ++i) {
            uint64_t a = sel._self_tt._bits[i];
            uint64_t b = then_tt._self_tt._bits[i];
            uint64_t c = else_tt._self_tt._bits[i];
            result._self_tt._bits[i] = ((~a) & c) | (a & b);
        }
    }
    //result._self_tt.mask_bits();
    
    // 计算 res._dc = ((~a) & e) | (a & d)
    if (can_use_simd(n)) {
        size_t i = 0;
        const __m256i ones = _mm256_set1_epi64x(-1LL);
        
        for (; i + 4 <= n; i += 4) {
            __m256i a = _mm256_loadu_si256((const __m256i*)&sel._self_tt._bits[i]);
            __m256i d = _mm256_loadu_si256((const __m256i*)&then_tt._dc._bits[i]);
            __m256i e = _mm256_loadu_si256((const __m256i*)&else_tt._dc._bits[i]);
            
            // (~a) & e
            __m256i not_a = _mm256_xor_si256(a, ones);
            __m256i part1 = _mm256_and_si256(not_a, e);
            
            // a & d
            __m256i part2 = _mm256_and_si256(a, d);
            
            // 合并两个部分
            __m256i rdc = _mm256_or_si256(part1, part2);
            
            _mm256_storeu_si256((__m256i*)&result._dc._bits[i], rdc);
        }
        
        // 处理剩余元素
        // for (; i < n; ++i) {
        //     uint64_t a = sel._self_tt._bits[i];
        //     uint64_t d = then_tt._dc._bits[i];
        //     uint64_t e = else_tt._dc._bits[i];
        //     result._dc._bits[i] = ((~a) & e) | (a & d);
        // }
    }
    else {
        for (size_t i = 0; i < n; ++i) {
            uint64_t a = sel._self_tt._bits[i];
            uint64_t d = then_tt._dc._bits[i];
            uint64_t e = else_tt._dc._bits[i];
            result._dc._bits[i] = ((~a) & e) | (a & d);
        }
    }
    // result._dc.mask_bits();
    
    // 最后由于_dc中无关项位为1，所以需要将res._self_tt中相应的无关项位置0
    result._self_tt = result._self_tt & (~(result._dc));
    
    return result;
}




/*!
对一个dc_truth_table类型真值表进行取反，运算公式如下：
res._self_tt = (~a) & (~b) = ~(a | b)
res._dc = tt._dc
其中a = tt._self_tt, b = tt._dc
最后由于_dc中无关项位为1，所以需要将res._self_tt中相应的无关项位置0，即res._self_tt = res._self_tt & (~(res._dc))
*/
inline dc_truth_table operator~( const dc_truth_table& tt )
{
    dc_truth_table result = tt.construct();
    result._dc = tt._dc;

    const size_t n = tt._self_tt._bits.size();

    if (can_use_simd(n)) {
        size_t i = 0;
        const __m256i ones = _mm256_set1_epi64x(-1LL);

        for (; i + 4 <= n; i += 4) {
            __m256i a = _mm256_loadu_si256(
                (const __m256i*)&tt._self_tt._bits[i]);
            __m256i b = _mm256_loadu_si256(
                (const __m256i*)&tt._dc._bits[i]);

            // rself = (~a) & (~b) = ~(a | b)
            __m256i rself = _mm256_xor_si256(
                _mm256_or_si256(a, b), ones);

            _mm256_storeu_si256(
                (__m256i*)&result._self_tt._bits[i], rself);
        }
        for (; i < n; ++i) {
            result._self_tt._bits[i] =
                (~tt._self_tt._bits[i]) & (~tt._dc._bits[i]);
        }
    }
    else {
        for (size_t i = 0; i < n; ++i) {
            result._self_tt._bits[i] =
                (~tt._self_tt._bits[i]) & (~tt._dc._bits[i]);
        }
    }
    result._self_tt = result._self_tt & (~(result._dc));
    return result;
}

/*! \brief Muxes two truth tables based on a variable

  \param var_index Variable index
  \param then_ Truth table for the then-case
  \param else_ Truth table for the else-case
  res._self_tt = (then_._self_tt & proj_var._self_tt) | (else_._self_tt & proj_neg_var._self_tt)
  res._dc = (then_._dc & proj_var._dc) | (else_._dc & proj_neg_var._dc)
  最后由于_dc中无关项位为1，所以需要将res._self_tt中相应的无关项位置0，即res._self_tt = res._self_tt & (~(res._dc))
*/
inline dc_truth_table dc_mux_var( uint8_t var_index, const dc_truth_table& then_, const dc_truth_table& else_ )
{
    kitty::dc_truth_table sel(then_._self_tt.num_vars());
    kitty::create_nth_var(sel._self_tt, var_index);
    return dc_mux_tt(sel, then_, else_);

}



//==========================================求一阶负余子式==========================================
inline void dc_cofactor0_inplace( dc_truth_table& tt, uint8_t var_index )
{
  tt._self_tt = cofactor0(tt._self_tt, var_index);
  tt._dc = cofactor0(tt._dc, var_index);
}

inline dc_truth_table dc_cofactor0( const dc_truth_table& tt, uint8_t var_index )
{
  auto copy = tt;
  dc_cofactor0_inplace( copy, var_index );
  return copy;
}

//==========================================求一阶正余子式==========================================
inline void dc_cofactor1_inplace( dc_truth_table& tt, uint8_t var_index )
{
  tt._self_tt = cofactor1(tt._self_tt, var_index);
  tt._dc = cofactor1(tt._dc, var_index);
  tt._self_tt = tt._self_tt & ~(tt._dc);
    

}

inline dc_truth_table dc_cofactor1( const dc_truth_table& tt, uint8_t var_index )
{
  auto copy = tt;
  dc_cofactor1_inplace( copy, var_index );
  return copy;
}



inline bool dc_has_var( dc_truth_table& tt, uint8_t var_index )
{
  //std::cout<<"----------------------------------------------------进入dc_has_var函数------------------------------------------------------"<<std::endl;
  //std::cout<<"输入函数的tt = ";kitty::print_dc_table(tt);std::cout<<", var_index = "<<static_cast<int>(var_index)<<std::endl;
  if(var_index > tt._self_tt.num_vars()){
    //std::cout<<"var_index = "<<static_cast<int>(var_index)<<" > tt._self_tt.num_vars() = "<<tt._self_tt.num_vars()<<", 返回false"<<std::endl;
    //std::cout<<"----------------------------------------------------离开dc_has_var函数------------------------------------------------------"<<std::endl;
    return false;
  }

  auto co0 = dc_cofactor0(tt, var_index);
  auto co1 = dc_cofactor1(tt, var_index);
  //std::cout<<"co0 = ";kitty::print_dc_table(co0);std::cout<<", co1 = ";kitty::print_dc_table(co1);std::cout<<std::endl;
  if(const_verdict_equals_op(co0, co1) == true){
    tt = dc_tt_binary_operation<has_var_op, dc_has_var_op>(co0, co1);
    // std::cout<<"const_verdict_equals_op(co0, co1) == true, tt = dc_tt_binary_operation<has_var_op, dc_has_var_op>(co0, co1) = ";kitty::print_dc_table(tt);std::cout<<std::endl;
    // std::cout<<"返回false"<<std::endl;
    // std::cout<<"----------------------------------------------------离开dc_has_var函数------------------------------------------------------"<<std::endl;
    return false;
  }
  else{
    // std::cout<<"const_verdict_equals_op(co0, co1) == false, tt = ";kitty::print_dc_table(tt);std::cout<<", 返回true"<<std::endl;
    // std::cout<<"----------------------------------------------------离开dc_has_var函数------------------------------------------------------"<<std::endl;
    return true;
  }
}

inline bool const_dc_has_var( const dc_truth_table& tt, uint8_t var_index )
{
  if(var_index > tt.num_vars()){
    return false;
  }

  auto co0 = dc_cofactor0(tt, var_index);
  auto co1 = dc_cofactor1(tt, var_index);
  if(const_verdict_equals_op(co0, co1) == true){
    return false;
  }
  else{
    return true;
  }
}


/*! \brief Swaps two variables in a truth table

  The function swaps variable `var_index1` with `var_index2`.  The
  function will change `tt` in-place.  If `tt` should not be changed,
  one can use `swap` instead.

  \param tt Truth table
  \param var_index1 First variable
  \param var_index2 Second variable
*/
inline void dc_swap_inplace( dc_truth_table& tt, uint8_t var_index1, uint8_t var_index2 )
{
  if ( var_index1 == var_index2 )
  {
    return;
  }

  if ( var_index1 > var_index2 )
  {
    std::swap( var_index1, var_index2 );
  }

  if ( tt.num_vars() <= 6 )
  {
    const auto& pmask = detail::ppermutation_masks[var_index1][var_index2];
    const auto shift = ( 1 << var_index2 ) - ( 1 << var_index1 );
    tt._self_tt._bits[0] = ( tt._self_tt._bits[0] & pmask[0] ) | ( ( tt._self_tt._bits[0] & pmask[1] ) << shift ) | ( ( tt._self_tt._bits[0] & pmask[2] ) >> shift );
    tt._dc._bits[0] = ( tt._dc._bits[0] & pmask[0] ) | ( ( tt._dc._bits[0] & pmask[1] ) << shift ) | ( ( tt._dc._bits[0] & pmask[2] ) >> shift );
  }
  else if ( var_index2 <= 5 )
  {
    const auto& pmask = detail::ppermutation_masks[var_index1][var_index2];
    const auto shift = ( 1 << var_index2 ) - ( 1 << var_index1 );
    std::transform( std::begin( tt._self_tt._bits ), std::end( tt._self_tt._bits ), std::begin( tt._self_tt._bits ),
                    [shift, &pmask]( uint64_t word )
                    {
                      return ( word & pmask[0] ) | ( ( word & pmask[1] ) << shift ) | ( ( word & pmask[2] ) >> shift );
                    } );
    std::transform( std::begin( tt._dc._bits ), std::end( tt._dc._bits ), std::begin( tt._dc._bits ),
                    [shift, &pmask]( uint64_t word )
                    {
                      return ( word & pmask[0] ) | ( ( word & pmask[1] ) << shift ) | ( ( word & pmask[2] ) >> shift );
                    } );
  }
  else if ( var_index1 <= 5 ) /* in this case, var_index2 > 5 */
  {
    const auto step = 1 << ( var_index2 - 6 );
    const auto shift = 1 << var_index1;
    auto it_self_tt = std::begin( tt._self_tt._bits );
    while ( it_self_tt != std::end( tt._self_tt._bits ) )
    {
      for ( auto i = decltype( step ){ 0 }; i < step; ++i )
      {
        const auto low_to_high = ( *( it_self_tt + i ) & detail::projections[var_index1] ) >> shift;
        const auto high_to_low = ( *( it_self_tt + i + step ) << shift ) & detail::projections[var_index1];
        *( it_self_tt + i ) = ( *( it_self_tt + i ) & ~detail::projections[var_index1] ) | high_to_low;
        *( it_self_tt + i + step ) = ( *( it_self_tt + i + step ) & detail::projections[var_index1] ) | low_to_high;
      }
      it_self_tt += 2 * step;
    }

    auto it_dc = std::begin( tt._dc._bits );
    while ( it_dc != std::end( tt._dc._bits ) )
    {
      for ( auto i = decltype( step ){ 0 }; i < step; ++i )
      {
        const auto low_to_high = ( *( it_dc + i ) & detail::projections[var_index1] ) >> shift;
        const auto high_to_low = ( *( it_dc + i + step ) << shift ) & detail::projections[var_index1];
        *( it_dc + i ) = ( *( it_dc + i ) & ~detail::projections[var_index1] ) | high_to_low;
        *( it_dc + i + step ) = ( *( it_dc + i + step ) & detail::projections[var_index1] ) | low_to_high;
      }
      it_dc += 2 * step;
    }
  }
  else
  {
    const auto step1 = 1 << ( var_index1 - 6 );
    const auto step2 = 1 << ( var_index2 - 6 );
    auto it_self_tt = std::begin( tt._self_tt._bits );
    while ( it_self_tt != std::end( tt._self_tt._bits ) )
    {
      for ( auto i = 0; i < step2; i += 2 * step1 )
      {
        for ( auto j = 0; j < step1; ++j )
        {
          std::swap( *( it_self_tt + i + j + step1 ), *( it_self_tt + i + j + step2 ) );
        }
      }
      it_self_tt += 2 * step2;
    }

    auto it_dc = std::begin( tt._dc._bits );
    while ( it_dc != std::end( tt._dc._bits ) )
    {
      for ( auto i = 0; i < step2; i += 2 * step1 )
      {
        for ( auto j = 0; j < step1; ++j )
        {
          std::swap( *( it_dc + i + j + step1 ), *( it_dc + i + j + step2 ) );
        }
      }
      it_dc += 2 * step2;
    }
  }
}


/*! \brief Reorders truth table to have minimum base

  This function will reorder variables, such that there are no
  "holes".  For example, the function \f$ x_0 \land x_2 \f$ will be
  changed to \f$ x_0 \land x_1 \f$ by swapping \f$ x_1 \f$ with \f$
  x_2 \f$.  That is all variables that are not in the functional
  support will be moved to the back.  Note that the size of the truth
  table is not changed, because for `static_truth_table` one cannot
  compute it at compile-time.

  The function changes the truth table and returns a vector with all
  variable indexes that were in the functional support of the original
  function.

  \param tt Truth table
 */
 inline std::vector<uint8_t> dc_min_base_inplace( dc_truth_table& tt )
 {
   std::vector<uint8_t> support;
 
   auto k = 0u;
   for ( auto i = 0u; i < tt.num_vars(); ++i )
   {
     if ( !const_dc_has_var( tt, i ) )
     {
       continue;
     }
     if ( k < i )
     {
       dc_swap_inplace( tt, k, i );
     }
     support.push_back( i );
     ++k;
   }
 
   return support;
 }


/*! \brief Shrinks larger truth table to smaller one

  The function expects that the most significant bits, which are cut off, are
  not in the functional support of the original function.  Only then it is
  ensured that the resulting function is equivalent.

  \param tt Smaller truth table to create
  \param from Larger truth table to copy from
*/
inline void dc_shrink_to_inplace( kitty::dc_truth_table& tt, const kitty::dc_truth_table& from )
{
  assert( tt._self_tt.num_vars() <= from._self_tt.num_vars() );

  std::copy( from._self_tt.begin(), from._self_tt.begin() + tt._self_tt.num_blocks(), tt._self_tt.begin() );

  if ( tt._self_tt.num_vars() < 6 )
  {
    tt._self_tt.mask_bits();
  }

  assert( tt._dc.num_vars() <= from._dc.num_vars() );

  std::copy( from._dc.begin(), from._dc.begin() + tt._dc.num_blocks(), tt._dc.begin() );

  if ( tt._dc.num_vars() < 6 )
  {
    tt._dc.mask_bits();
  }
}



/*! \brief Shrinks larger truth table to smaller dynamic one

  This is an out-of-place version of `shrink_to` that has the truth table as a
  return value.  It only works for creating dynamic tables.  The parameter
  `num_vars` must be equal or smaller to the number of variables in `from`.

  \param from Smaller truth table to copy from
*/
inline dc_truth_table dc_shrink_to( const dc_truth_table& from, unsigned num_vars )
{
  auto tt = kitty::dc_truth_table( num_vars );
  dc_shrink_to_inplace( tt, from );
  return tt;
} 

}