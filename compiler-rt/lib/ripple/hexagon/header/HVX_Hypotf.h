//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#pragma once

#include "__ripple_func_attribs.h"
#include <hexagon_protos.h>
#include <ripple.h>
#include <ripple_hvx.h>

// Candidate bodies use 128-byte HVX vectors and require -fenable-ripple.
#if defined(__HVX_LENGTH__) && __HVX_LENGTH__ != 128
#error "HVX_Hypotf.h requires -mhvx-length=128B"
#endif

// The vector conversion helpers are templates in C++ and macros in C.
#ifdef __cplusplus
#define _RIPPLE_TO_VEC(N, T, BS, X) ripple_to_vec<N>((T)(X))
#else
#define _RIPPLE_TO_VEC(N, T, BS, X) ripple_to_vec(N, (T)(X))
#endif
#define _VEC_TO_RIPPLE(N, T, BS, X)                                            \
  vec_to_ripple((BS), (T __attribute__((vector_size(sizeof(X)))))(X))

#ifdef __cplusplus
extern "C" {
#endif
float hypotf(float, float);
#ifdef __cplusplus
}
#endif

#define _RIPPLE_HYPOT_INF 0x7f800000U
#define _RIPPLE_HYPOT_MIN_NORMAL 0x00800000U
#define _RIPPLE_HYPOT_MANTISSA 0x007fffffU

// sqrt(s) for 1 <= s < 8, accurate to ~1 ULP.
RIPPLE_INTRIN_INLINE float __ripple_hypot_sqrt(float s) {
  // Implementation based on wikipedia.org/wiki/Fast_inverse_square_root
  unsigned int sbits = __builtin_bit_cast(unsigned int, s);
  sbits = 0x5F3759DFu - (sbits >> 1);
  float r = __builtin_bit_cast(float, sbits);

  // 3 Newton-Raphson iterations for 1/sqrt(s)
  float shalf = s * 0.5f;
  r = r * (1.5f - shalf * r * r);
  r = r * (1.5f - shalf * r * r);
  r = r * (1.5f - shalf * r * r);

  // One Newton step on the root itself: h + (s - h*h) / (2*h), using
  // r ~ 1/sqrt(s) ~ 1/h for the reciprocal.
  float h = s * r;
  return h + 0.5f * r * (s - h * h);
}

// Splits a nonzero finite magnitude into its exponent (returned) and the
// mantissa field of a significand in [1, 2). Subnormals store an exponent
// field of 0 with no implicit leading 1, so they are renormalized first.
RIPPLE_INTRIN_INLINE int __ripple_hypot_split(unsigned int magnitude,
                                              unsigned int *mantissa) {
  int shift = 0;
  if (magnitude < _RIPPLE_HYPOT_MIN_NORMAL)
    shift = (int)__builtin_clz(magnitude) - 8;
  magnitude <<= shift;
  *mantissa = magnitude & _RIPPLE_HYPOT_MANTISSA;
  return (int)(magnitude >> 23) - 127 - shift;
}

// Unlike the hypot_vf* variants in HVX_MathLib.h this never squares in the
// input's own exponent range, so no intermediate can overflow or underflow,
// and it follows the C99 F.10.4.3 special cases.
//
// Every power of two is applied by rewriting an exponent field rather than by
// multiplying: HVX float arithmetic wraps instead of saturating on overflow
// and flushes subnormal results to zero.
RIPPLE_CANDIDATE_INLINE f32t32 ripple_ew_pure_hypotf(f32t32 vx, f32t32 vy) {
  ripple_block_t BS = ripple_set_block_shape(0, 32);
  float x = _VEC_TO_RIPPLE(32, float, BS, vx);
  float y = _VEC_TO_RIPPLE(32, float, BS, vy);

  unsigned int xbits = __builtin_bit_cast(unsigned int, x);
  unsigned int ybits = __builtin_bit_cast(unsigned int, y);
  xbits &= 0x7fffffffU; // |x|
  ybits &= 0x7fffffffU; // |y|

  // Order by magnitude. A NaN encodes above infinity, so `hi` is a NaN
  // whenever either operand is one.
  unsigned int hi = xbits, lo = ybits;
  if (ybits > xbits) {
    hi = ybits;
    lo = xbits;
  }

  unsigned int result_bits = ripple_broadcast(BS, 0b1, 0u);

  if (xbits == _RIPPLE_HYPOT_INF || ybits == _RIPPLE_HYPOT_INF) {
    // F.10.4.3: hypot(+-inf, y) is +inf even when y is a NaN.
    result_bits = _RIPPLE_HYPOT_INF;
  } else if (hi > _RIPPLE_HYPOT_INF) {
    result_bits = hi | 0x00400000U; // NaN operand, quieted
  } else if (lo == 0) {
    result_bits = hi; // hypot(x, +-0) is |x|, exactly
  } else {
    unsigned int ax_mantissa, ay_mantissa;
    int ehi = __ripple_hypot_split(hi, &ax_mantissa);
    int elo = __ripple_hypot_split(lo, &ay_mantissa);

    // Scaling by 2^-ehi leaves ax in [1, 2) and ay in (0, 2), so the squares
    // and their sum all lie in [1, 8). Once the scaled ay would go subnormal
    // its square is far below ax*ax's last bit, so drop it.
    unsigned int ax_bits = 0x3f800000U | ax_mantissa;
    int ay_exp = elo - ehi + 127;
    unsigned int ay_bits =
        ay_exp > 0 ? ((unsigned int)ay_exp << 23) | ay_mantissa : 0u;

    float ax = __builtin_bit_cast(float, ax_bits);
    float ay = __builtin_bit_cast(float, ay_bits);

    // h is in [1, 2*sqrt(2)), and the result is h * 2^ehi.
    float h = __ripple_hypot_sqrt(ax * ax + ay * ay);
    unsigned int hbits = __builtin_bit_cast(unsigned int, h);
    int res_exp = (int)(hbits >> 23) + ehi;

    if (res_exp >= 255) {
      result_bits = _RIPPLE_HYPOT_INF;
    } else if (res_exp <= 0) {
      // Subnormal result: shift the significand down, rounding to nearest.
      unsigned int significand =
          _RIPPLE_HYPOT_MIN_NORMAL | (hbits & _RIPPLE_HYPOT_MANTISSA);
      int shift = 1 - res_exp;
      result_bits = shift <= 24
                        ? (significand + (1u << (shift - 1))) >> shift
                        : 0u;
    } else {
      result_bits =
          ((unsigned int)res_exp << 23) | (hbits & _RIPPLE_HYPOT_MANTISSA);
    }
  }

  float result = __builtin_bit_cast(float, result_bits);
  return _RIPPLE_TO_VEC(32, float, BS, result);
}

#undef _RIPPLE_HYPOT_INF
#undef _RIPPLE_HYPOT_MIN_NORMAL
#undef _RIPPLE_HYPOT_MANTISSA
#undef _RIPPLE_TO_VEC
#undef _VEC_TO_RIPPLE
