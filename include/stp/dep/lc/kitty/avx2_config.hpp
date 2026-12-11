// avx2_config.hpp
#pragma once

#if defined(__AVX2__)
#include <immintrin.h>
inline constexpr bool compile_time_has_avx2 = true;
#else
inline constexpr bool compile_time_has_avx2 = false;
#endif
