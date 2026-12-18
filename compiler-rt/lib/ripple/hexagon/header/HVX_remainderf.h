//==============================================================================
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//==============================================================================
//
// Part of the Ripple vector library to support the HVX fmodf, remainderf and
// remquof functions.
//
//==============================================================================

#pragma once

#include "__ripple_func_attribs.h"
#include <hexagon_protos.h>
#include <ripple.h>
#include <ripple_hvx.h>

#if defined(__HVX_LENGTH__) && __HVX_LENGTH__ != 128
#error "HVX_remainderf.h requires -mhvx-length=128B"
#endif

#include "ripple_trunc_round_f32_f16.h"
#include <ripple/hvx/vi64_t.h>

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
float fmodf(float, float);
float remainderf(float, float);
float remquof(float, float, int *);
#ifdef __cplusplus
}
#endif

// {{{ remquof

// Converts between float and int with the HVX conversion helpers. The int to
// float direction is exact below 2^24. The float to int direction truncates
// toward zero and is valid below 2^31.
RIPPLE_INTRIN_INLINE float __ripple_remquof_float_from_int(ripple_block_t BS,
                                                           int v) {
  return _VEC_TO_RIPPLE(
      32, float, BS,
      _ripple_internal_sf_from_w(_RIPPLE_TO_VEC(32, int, BS, v)));
}

RIPPLE_INTRIN_INLINE int __ripple_remquof_trunc_to_int(ripple_block_t BS,
                                                       float v) {
  return _VEC_TO_RIPPLE(
      32, int, BS,
      _ripple_internal_w_from_sf(_RIPPLE_TO_VEC(32, float, BS, v)));
}

// Returns 1/m for an integer m in [2^23, 2^24) with a relative error below
// 2^-22. Uses a linear seed and three Newton-Raphson iterations on
// mn = m * 2^-24 in [0.5, 1), so no division is needed.
RIPPLE_INTRIN_INLINE float __ripple_remquof_recip(ripple_block_t BS,
                                                  unsigned int m) {
  float mn = __ripple_remquof_float_from_int(BS, (int)m) * 0x1p-24f;
  // Linear minimax seed for 1/mn on [0.5, 1); relative error below 1/17.
  float r = 48.0f / 17.0f - 32.0f / 17.0f * mn;
  r = r * (2.0f - mn * r);
  r = r * (2.0f - mn * r);
  r = r * (2.0f - mn * r);
  return r * 0x1p-24f;
}

// Returns the Barrett constant mu = floor(2^48 / m) for m in [2^23, 2^24), so
// mu is in [2^24, 2^25]. The result is exact.
RIPPLE_INTRIN_INLINE unsigned int __ripple_remquof_barrett_mu(ripple_block_t BS,
                                                              unsigned int m) {
  // 1. Estimate mu from the reciprocal; trunc(rcp * 2^48) is within 4 of mu.
  // 2. The error e = 2^48 - mu * m is below 5 * m < 2^27 in magnitude, and
  //    2^48 is 0 modulo 2^32, so e is the negated low 32 bits of mu * m.
  // 3. Correct mu by k = trunc(e / m), which leaves e in (-m, m), and make one
  //    correction in either direction so that e is in [0, m).
  float rcp = __ripple_remquof_recip(BS, m);
  int mu = __ripple_remquof_trunc_to_int(BS, rcp * 0x1p48f);
  int e = (int)(0U - (unsigned int)mu * m);
  int k = __ripple_remquof_trunc_to_int(
      BS, __ripple_remquof_float_from_int(BS, e) * rcp);
  mu += k;
  e -= k * (int)m;
  if (e < 0)
    mu -= 1;
  else if (e >= (int)m)
    mu += 1;
  return (unsigned int)mu;
}

// Returns (a * b) mod m for integers a, b < m and m in [2^23, 2^24), where
// mu = __ripple_remquof_barrett_mu(m). The result is exact.
RIPPLE_INTRIN_INLINE unsigned int __ripple_remquof_mulmod(unsigned int a,
                                                          unsigned int b,
                                                          unsigned int m,
                                                          unsigned int mu) {
  // Barrett reduction in 64-bit integer arithmetic (vi64_t.h):
  //   1. x = a * b is below 2^48, so t = x >> 23 is below 2^25.
  //   2. q = (t * mu) >> 25 approximates x / m from below: t * mu is below
  //      2^50, and the true quotient exceeds q by at most 2.
  //   3. r = x - q * m is then in [0, 3 * m), below 2^26, so computing it from
  //      the low 32 bits of each product (wrapping arithmetic) is exact.
  //   4. Two conditional subtractions bring r into [0, m).
  // All operands are positive and below 2^31, so the signed 32 x 32 -> 64
  // multiply of hvx_vi64_mul32 gives the unsigned products.
  hvx_vi64_t x = hvx_vi64_mul32((long)a, (long)b);
  long t = hvx_vi64_asr_31(x, 23).lo;
  long q = hvx_vi64_asr_31(hvx_vi64_mul32(t, (long)mu), 25).lo;
  unsigned int r = (unsigned int)x.lo - (unsigned int)q * m;
  if (r >= m)
    r -= m;
  if (r >= m)
    r -= m;
  return r;
}

// Returns (2^d) mod m for d in [0, 287] and m in [2^23, 2^24), where
// mu = __ripple_remquof_barrett_mu(m). The result is exact.
RIPPLE_INTRIN_INLINE unsigned int
__ripple_remquof_pow2mod(int d, unsigned int m, unsigned int mu) {
  // Left-to-right binary exponentiation on the bits of d:
  //   1. The top bits give p = 2^(d >> 4) <= 2^17, which is already below m.
  //   2. Each of the remaining 4 bits doubles the exponent (p = p * p mod m)
  //      and, if the bit is set, adds one (p = 2 * p mod m: a shift and a
  //      conditional subtraction).
  unsigned int p = 1U << (d >> 4);
#pragma clang loop unroll(full)
  for (int bit = 3; bit >= 0; --bit) {
    p = __ripple_remquof_mulmod(p, p, m, mu);
    if ((d >> bit) & 1) {
      p <<= 1;
      if (p >= m)
        p -= m;
    }
  }
  return p;
}

// Same result as remainderf. *vquo receives the sign of x / y and the low
// three bits of the integer quotient n.
RIPPLE_CANDIDATE_INLINE f32t32 ripple_ret_t32f32_t32f32_t32f32_t32ptr_remquof(
    f32t32 vx, f32t32 vy, i32t32 *vquo) {
  // High-level overview.
  // remquof returns r = x - n * y, where n is x / y rounded to the nearest
  // integer (ties to even), and the low three bits of n with the sign of
  // x / y. r is exact, and its magnitude is at most |y| / 2.
  // 1. Handle special cases from the bits, so that subnormal inputs never
  //    depend on floating-point flush-to-zero behavior: a zero divisor,
  //    infinite x, or either NaN gives NaN; zero x, an infinite divisor, or
  //    |x| < |y| / 2 returns x. The quotient is 0 in all these cases.
  // 2. The formula "x - n * y" cannot be evaluated in floating point: x / y
  //    can overflow or round across an integer boundary, and the product
  //    n * y rounds away the low bits that make up the remainder. Instead,
  //    reduce the problem to integers:
  //     a. Write |x| = mx * 2^ex and |y| = my * 2^ey, with 24-bit integer
  //        significands mx, my in [2^23, 2^24) (subnormal inputs are
  //        normalized first). After step 1, d = ex - ey is in [-1, 276].
  //     b. Then |x| = (mx * 2^d) * 2^ey and |y| = my * 2^ey share the factor
  //        2^ey, which can be pulled out of the remainder:
  //          |x| mod |y| = ((mx * 2^d) mod my) * 2^ey.
  // 3. |x| mod |y| alone is not enough: the quotient needs its low three
  //    bits, and rounding to nearest needs the lowest one, since when
  //    |x| mod |y| is exactly |y| / 2, the result depends on whether the
  //    truncated quotient trunc(|x| / |y|) is even or odd. All are captured
  //    by h = |x| mod 8|y|, which is in [0, 8|y|): the low three bits of the
  //    truncated quotient are trunc(h / |y|). Count h in units of 2^(ey - 1),
  //    so that |y| = 2 * my and |y| / 2 = my are integers. Then
  //     - for d >= 3, h = 16 * ((mx * 2^(d - 3)) mod my),
  //     - for d in [-1, 2], h = mx * 2^(d + 1), since |x| < 8|y|.
  // 4. To compute (mx * 2^k) mod my, with k = d - 3, without forming the (up
  //    to 300-bit) product mx * 2^k:
  //     a. Since mx and my are both in [2^23, 2^24), mx < 2 * my, so a single
  //        conditional subtraction (mx -= my) brings mx into [0, my) without
  //        changing the result.
  //     b. Use (mx * 2^k) mod my = (mx * (2^k mod my)) mod my.
  //     c. Obtain 2^k mod my by square-and-multiply
  //        (__ripple_remquof_pow2mod).
  //     d. Multiply by mx modulo my (__ripple_remquof_mulmod).
  //    This takes 5 modular products (a * b) mod my for any d, with no
  //    data-dependent loop and no cross-lane reduction.
  //    Each product a * b (a, b < my) is below 2^48 and fits in 64 bits
  //    (vi64_t.h), but reducing it modulo my would need a division, and HVX
  //    has no vector integer division. Instead, the division is replaced by
  //    a multiplication with a precomputed reciprocal of my:
  //     a. Once per call, compute the integer mu = floor(2^48 / my), which
  //        is 2^48 / my rounded down (__ripple_remquof_barrett_mu).
  //     b. For each product, a * b / my = (a * b) * (2^48 / my) / 2^48, so
  //        the quotient is estimated as q = ((a * b) * mu) >> 48, using only
  //        multiplications and shifts. (The shift is split as >> 23 before
  //        the multiplication and >> 25 after it, so that both factors fit
  //        in 32 bits.)
  //     c. Rounding mu and the shifts down makes q at most 2 smaller than
  //        the true quotient, so r = a * b - q * my is in [0, 3 * my), and
  //        at most two subtractions of my give the exact remainder.
  //    This process is called Barrett reduction, see
  //    <https://en.wikipedia.org/wiki/Barrett_reduction>.
  // 5. Split h into the quotient bits q = trunc(h / |y|) in [0, 8) and the
  //    remainder h - q * |y| in [0, |y|), by conditional subtractions of
  //    4|y|, 2|y| and |y|.
  // 6. Round the quotient to nearest: if h > |y| / 2, or h == |y| / 2 and q
  //    is odd (ties to even), subtract |y| from h and add 1 to q. This
  //    leaves h in [-|y| / 2, |y| / 2] and q in [0, 8].
  // 7. Normalize |h| and repack it with exponent ey - 1 and the sign of x,
  //    flipped if h < 0. The result is always exactly representable,
  //    including as a subnormal. Store q with the sign of x / y.
  ripple_block_t BS = ripple_set_block_shape(0, 32);
  float x = _VEC_TO_RIPPLE(32, float, BS, vx);
  float y = _VEC_TO_RIPPLE(32, float, BS, vy);
  unsigned int x_bits = __builtin_bit_cast(unsigned int, x);
  unsigned int y_bits = __builtin_bit_cast(unsigned int, y);
  unsigned int sign = x_bits & 0x80000000U;
  unsigned int ax = x_bits & 0x7fffffffU;
  unsigned int ay = y_bits & 0x7fffffffU;
  // Zero x and an infinite divisor return x, preserving the sign of zero.
  unsigned int result_bits = x_bits;
  int quo = 0;

  if (ay == 0U || ax >= 0x7f800000U || ay > 0x7f800000U) {
    result_bits = 0x7fc00000U;
  } else if ((ax != 0U) & (ay != 0x7f800000U)) {
    // Step 2: integer significands and exponents.
    int ex = (int)(ax >> 23);
    int ey = (int)(ay >> 23);
    unsigned int mx = (ax & 0x7fffffU) | 0x800000U;
    unsigned int my = (ay & 0x7fffffU) | 0x800000U;
    if (ex == 0) {
      // Bit 0 keeps clz defined for inactive zero lanes.
      int shift = __builtin_clz(ax | 1U) - 8;
      mx = ax << shift;
      ex = 1 - shift;
    }
    if (ey == 0) {
      int shift = __builtin_clz(ay | 1U) - 8;
      my = ay << shift;
      ey = 1 - shift;
    }
    int d = ex - ey;

    // d <= -2 means |x| < |y| / 2, and x is the result (step 1).
    if (d >= -1) {
      // Step 4: (mx * 2^(d - 3)) mod my. The clamp only keeps the shifts in
      // __ripple_remquof_pow2mod defined for lanes with d < 3, which do not
      // use the result.
      unsigned int mx_mod_y = mx >= my ? mx - my : mx;
      int k = d < 3 ? 0 : d - 3;
      unsigned int mu = __ripple_remquof_barrett_mu(BS, my);
      unsigned int pow2_mod_y = __ripple_remquof_pow2mod(k, my, mu);
      unsigned int r = __ripple_remquof_mulmod(mx_mod_y, pow2_mod_y, my, mu);

      // Step 3: h = |x| mod 8|y| in units of 2^(ey - 1), so |y| = 2 * my.
      // h is below 16 * my < 2^28.
      int h = d >= 3 ? (int)(r << 4) : (int)(mx << ((d + 1) & 3));
      int abs_y = (int)(my << 1);

      // Step 5: the low three bits of the truncated quotient.
      int q = 0;
      if (h >= 4 * abs_y) {
        h -= 4 * abs_y;
        q = 4;
      }
      if (h >= 2 * abs_y) {
        h -= 2 * abs_y;
        q += 2;
      }
      if (h >= abs_y) {
        h -= abs_y;
        q += 1;
      }

      // Step 6: round the quotient to nearest, with ties to even. h ends up
      // in [-my, my].
      if ((h > (int)my) | ((h == (int)my) & (q & 1))) {
        h -= abs_y;
        q += 1;
      }
      quo = q;

      // Step 7: normalize |h| and repack it with exponent ey - 1.
      unsigned int r_sign = h < 0 ? sign ^ 0x80000000U : sign;
      unsigned int m = (unsigned int)(h < 0 ? -h : h);
      int e = ey - 1;
      result_bits = r_sign;
      if (m != 0U) {
        int shift = __builtin_clz(m | 1U) - 8;
        m <<= shift;
        e -= shift;
        if (e > 0) {
          result_bits = r_sign | ((unsigned int)e << 23) | (m & 0x7fffffU);
        } else {
          // The remainder is exactly representable, including subnormals.
          result_bits = r_sign | (m >> (1 - e));
        }
      }
    }
  }
  if ((x_bits ^ y_bits) & 0x80000000U)
    quo = -quo;
  *vquo = _RIPPLE_TO_VEC(32, int, BS, quo);
  float result = __builtin_bit_cast(float, result_bits);
  return _RIPPLE_TO_VEC(32, float, BS, result);
}

// }}}

// {{{ remainderf

// x - n * y, where n is x / y rounded to the nearest integer (ties to even).
RIPPLE_CANDIDATE_INLINE f32t32 ripple_ew_pure_remainderf(f32t32 vx, f32t32 vy) {
  // High-level overview.
  // remainderf is remquof without the quotient bits: call it and discard
  // them. The result is exact.
  i32t32 vquo;
  return ripple_ret_t32f32_t32f32_t32f32_t32ptr_remquof(vx, vy, &vquo);
}

// }}}

// {{{ fmodf

// x - n * y, where n is x / y truncated toward zero.
RIPPLE_CANDIDATE_INLINE f32t32 ripple_ew_pure_fmodf(f32t32 vx, f32t32 vy) {
  // High-level overview.
  // fmodf differs from remainderf only in how the quotient n is rounded:
  // trunc(x / y) instead of round(x / y). The two differ by at most one, and
  // they differ exactly when r = remainderf(x, y) is nonzero and has the
  // opposite sign of x.
  // 1. Compute r = remainderf(x, y).
  // 2. If r is nonzero and its sign is opposite to that of x, return
  //    r + copysign(|y|, x); otherwise return r. The addition is exact: its
  //    result |y| - |r| is in [|y| / 2, |y|] (Sterbenz lemma), so it cannot
  //    overflow. NaN results of step 1 stay NaN.
  ripple_block_t BS = ripple_set_block_shape(0, 32);
  float x = _VEC_TO_RIPPLE(32, float, BS, vx);
  float y = _VEC_TO_RIPPLE(32, float, BS, vy);
  float r = _VEC_TO_RIPPLE(32, float, BS, ripple_ew_pure_remainderf(vx, vy));
  unsigned int x_bits = __builtin_bit_cast(unsigned int, x);
  unsigned int y_bits = __builtin_bit_cast(unsigned int, y);
  unsigned int r_bits = __builtin_bit_cast(unsigned int, r);
  if (((r_bits & 0x7fffffffU) != 0U) &
      (((r_bits ^ x_bits) & 0x80000000U) != 0U)) {
    unsigned int signed_y_bits =
        (x_bits & 0x80000000U) | (y_bits & 0x7fffffffU);
    r += __builtin_bit_cast(float, signed_y_bits);
  }
  return _RIPPLE_TO_VEC(32, float, BS, r);
}

// }}}

#undef _RIPPLE_TO_VEC
#undef _VEC_TO_RIPPLE
