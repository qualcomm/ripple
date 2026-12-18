#ifndef RIPPLE_POW_F32_F16_HVX
#define RIPPLE_POW_F32_F16_HVX

//===---------------------- ripple_pow_f32_f16_hvx.h ------------------------===
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===------------------------------------------------------------------------===
//       Internal header to access pow f32 and f16 vector implementations.
//===------------------------------------------------------------------------===

#include "HVX_Expf.h"
#include "__ripple_func_attribs.h"
#include <hexagon_types.h>
#include <ripple.h>
#include <ripple_hvx.h>
#include <stdbool.h>

#include "ripple_exp_f32_f16_hvx.h"
#include "ripple_log_f32_f16_hvx.h"

// The vector conversion helpers are templates in C++ and macros in C.
#ifdef __cplusplus
#define _RIPPLE_TO_VEC(N, T, BS, X) ripple_to_vec<N>((T)(X))
#else
#define _RIPPLE_TO_VEC(N, T, BS, X) ripple_to_vec(N, (T)(X))
#endif
#define _VEC_TO_RIPPLE(N, T, BS, X)                                            \
  vec_to_ripple((BS), (T __attribute__((vector_size(sizeof(X)))))(X))

// Classification of y for x < 0 (step 1b). These are plain int constants, not
// an enum: with the enum, the classification is narrowed to <32 x i8>, which
// is not a legal HVX type and is legalized with scalar byte ops and vinserts.
#define __RIPPLE_POW_Y_NOT_INT 0
#define __RIPPLE_POW_Y_ODD 1
#define __RIPPLE_POW_Y_EVEN 2

// Returns whether finite y is a non-integer, an odd integer or an even
// integer.
RIPPLE_INTRIN_INLINE int __ripple_pow_classify_y(float y) {
  float ay = __builtin_fabsf(y);
  unsigned int ay_bits = __builtin_bit_cast(unsigned int, ay);
  // For 1 <= |y| < 2^24, the bits of the mantissa below the binary point are
  // the low (23 - e) bits, and the units bit is the one just above them.
  int frac_bits = 23 - ((int)(ay_bits >> 23) - 127);
  frac_bits = frac_bits < 0 ? 0 : (frac_bits > 23 ? 23 : frac_bits);
  unsigned int frac_mask = (1U << frac_bits) - 1U;
  unsigned int units_bit = (ay_bits >> frac_bits) & 1U;

  int cls;
  if (ay >= 0x1p24f) {
    // Every float with |y| >= 2^24 is an even integer.
    cls = __RIPPLE_POW_Y_EVEN;
  } else if (ay < 1.0f || (ay_bits & frac_mask) != 0U) {
    cls = __RIPPLE_POW_Y_NOT_INT;
  } else {
    cls = units_bit ? __RIPPLE_POW_Y_ODD : __RIPPLE_POW_Y_EVEN;
  }
  return cls;
}

// Returns x with the low n bits of its bit pattern cleared, i.e. x truncated
// to its top (24 - n) significand bits (including the implicit bit).
RIPPLE_INTRIN_INLINE float __ripple_pow_clear_low_bits(float x, int n) {
  unsigned int bits = __builtin_bit_cast(unsigned int, x);
  bits = (bits >> n) << n;
  return __builtin_bit_cast(float, bits);
}

// Returns x truncated to its top 12 significand bits. The product of two such
// values is exact in float.
RIPPLE_INTRIN_INLINE float __ripple_pow_trunc12(float x) {
  return __ripple_pow_clear_low_bits(x, 12);
}

// Range reduction tables for log2(m_x), m_x in [1, 2), indexed by the top 4
// mantissa bits of m_x. Each 128-byte row holds two 16-entry columns so that
// one aligned HVX load feeds vlut32:
//   row 0: R[i], -log2(R[i])_hi
//   row 1: -log2(R[i])_lo, unused.
// R[0] = 1, R[15] = 1/2 and, for i = 1..14,
//   R[i] = 2^-5 * ceil(2^5 * (1 - 2^-5) / (1 + i * 2^-4)),
// so that dx = R[i] * m_x - 1 is exact and in [-2^-5, 2^-4).
// -log2(R[i])_hi has 16 significant bits, so e_x + -log2(R[i])_hi is exact for
// |e_x| <= 150, and -log2(R[i])_lo is the remainder rounded to float.
// Obtain the tables by running `sollya file.sollya`.
// ------------------------ file.sollya ----------------------------------
// prec = 200;
// for i from 0 to 15 do {
//   if (i == 0) then { r = 1; } else if (i == 15) then { r = 1/2; }
//   else { r = 2^(-5) * ceil(2^5 * (1 - 2^(-5)) / (1 + i * 2^(-4))); };
//   l = -log2(r);
//   h = round(1 + l, 17, RN) - 1;
//   print(r, h, round(l - h, SG, RN));
// };
// -----------------------------------------------------------------------
static const float POWF_LOG2_R_TABLES[2][32] __attribute__((aligned(128))) = {
    {// R[i].
     1.0f,
     0.9375f,
     0.875f,
     0.84375f,
     0.78125f,
     0.75f,
     0.71875f,
     0.6875f,
     0.65625f,
     0.625f,
     0.625f,
     0.59375f,
     0.5625f,
     0.5625f,
     0.53125f,
     0.5f,
     // -log2(R[i])_hi.
     0.0f,
     9.3109130859375e-2f,
     0.1926422119140625f,
     0.2451171875f,
     0.35614013671875f,
     0.4150390625f,
     0.4764404296875f,
     0.5405731201171875f,
     0.6076812744140625f,
     0.678070068359375f,
     0.678070068359375f,
     0.7520751953125f,
     0.830078125f,
     0.830078125f,
     0.91253662109375f,
     1.0f},
    {// -log2(R[i])_lo.
     0.0f,
     2.73532094752226839773356914520263671875e-7f,
     2.86602835330995731055736541748046875e-6f,
     -4.68966345579246990382671356201171875e-6f,
     3.673506626000744290649890899658203125e-6f,
     -1.5632211898264358751475811004638671875e-6f,
     -2.385744437560788355767726898193359375e-6f,
     -4.73875434181536547839641571044921875e-6f,
     1.3028071634835214354097843170166015625e-6f,
     1.8367533130003721453249454498291015625e-6f,
     1.8367533130003721453249454498291015625e-6f,
     -2.708756028368952684104442596435546875e-6f,
     -3.126442379652871750295162200927734375e-6f,
     -3.126442379652871750295162200927734375e-6f,
     5.3765592156196362338960170745849609375e-7f,
     0.0f,
     // Unused.
     0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
     0.f},
};

// Loads a 128-byte row of POWF_LOG2_R_TABLES and reorders it so that the
// vlut32 byte index b selects byte b of the row, with bank b / 32.
RIPPLE_INTRIN_INLINE HVX_Vector __ripple_powf_prepare_table(const float *row) {
  HVX_Vector table;
  __builtin_memcpy(&table, row, sizeof(table));
  HVX_VectorPair tmp = Q6_W_vshuff_VVR(table, table, 64);
  return Q6_V_lo_W(Q6_W_vshuff_VVR(Q6_V_hi_W(tmp), Q6_V_lo_W(tmp), 127));
}

// Returns entry idx (in [0, 16)) of the given 16-entry column (0 or 1) of a
// prepared table. The column spans the two vlut32 banks 2*column and
// 2*column + 1; each byte index matches exactly one of them.
RIPPLE_INTRIN_INLINE float __ripple_powf_lookup(ripple_block_t BS,
                                                HVX_Vector table, int idx,
                                                unsigned int column) {
  unsigned int base = 4U * (unsigned int)idx + 64U * column;
  unsigned int packed =
      base | ((base + 1U) << 8) | ((base + 2U) << 16) | ((base + 3U) << 24);
  HVX_Vector indices = _RIPPLE_TO_VEC(32, unsigned int, BS, packed);
  HVX_Vector v = Q6_Vb_vlut32_VbVbR(indices, table, 2U * column);
  v = Q6_Vb_vlut32or_VbVbVbR(v, indices, table, 2U * column + 1U);
  return _VEC_TO_RIPPLE(32, float, BS, (f32t32)v);
}

RIPPLE_CANDIDATE_INLINE f32t32 ripple_ew_pure_powf(f32t32 vx, f32t32 vy) {
  // High-level overview.
  // 0. Define the constants. Several real numbers are stored as a "hi" plus a
  //    "lo" part, where hi + lo carries more precision than a single float.
  //     a. Special values and thresholds:
  //          kTwoP24 = 2^24, kMinNormal = 0x1p-126 (smallest normal float),
  //          kYUpperBound = 1744361984 ~ 150 / |log2(1 - 2^-24)|: for
  //          |y| >= kYUpperBound and x != 1, |y * log2(|x|)| >= 150, so the
  //          result certainly overflows or underflows.
  //          kYLowerBound = 1.9868214018e-10 ~ 2^-25 / 150: for
  //          |y| <= kYLowerBound, |y * log2(|x|)| < 2^-25, so the result
  //          rounds to 1.
  //     b. log2(e) = kLog2EHi + kLog2ELo, where kLog2EHi is itself split by
  //        12-bit truncation as kLog2EHiH + kLog2EHiL (step 5b):
  //          kLog2EHi  = 1.4426950216,  kLog2ELo  = 1.9259630335e-08
  //          kLog2EHiH = 1.4423828125,  kLog2EHiL = 3.1220912933e-04
  //     c. Tail polynomial of log2(1 + dx) for dx in [-2^-5, 2^-4) (step 5a),
  //        kQ0..kQ4.
  //     d. exp2 polynomial on [-0.5, 0.5] (step 7), kE0..kE5.
  //     e. The range reduction tables R[i], -log2(R[i])_hi and
  //        -log2(R[i])_lo, i in [0, 16) (POWF_LOG2_R_TABLES, step 3). They
  //        are looked up per lane with vlut32.
  // 1. Handle special cases up front (early returns):
  //     a. y == 0, x == 1, NaN, |y| >= kYUpperBound (including +-inf),
  //        x in {+-0, +-inf}, |y| <= kYLowerBound.
  //     b. If x < 0, classify y as non-integer / odd / even. Non-integer gives
  //        NaN, odd gives a negative result. Then continue with |x|.
  // 2. Use the identity pow(x, y) = 2^(y * log2(|x|)). With
  //    y * log2(|x|) = k + rem, k = round(y * log2(|x|)) and |rem| <= 0.5,
  //    the relative error of the result is about
  //      rel_err(log2(|x|)) * |y * log2(|x|)| * ln2 + rel_err(2^rem).
  //    The result is finite and non-zero only if |y * log2(|x|)| < 2^8, and
  //    2^rem has an error of about 2^-25, so log2(|x|) needs a relative error
  //    below about 2^-33. A single float only gives 2^-24, so log2(|x|) is
  //    computed as an unevaluated sum log2_x_hi + log2_x_lo of two floats:
  //    log2_x_hi is log2(|x|) rounded to float, and log2_x_lo is the (much
  //    smaller, |log2_x_lo| <= ulp(log2_x_hi) / 2) rounding error that
  //    log2_x_hi dropped. Together they carry about 48 bits of precision.
  // 3. Range reduction. Write |x| = 2^e_x * m_x with m_x in [1, 2) (subnormals
  //    are first scaled by 2^24, with e_x adjusted by -24). Let idx be the top
  //    4 mantissa bits of m_x and r = R[idx]. Then
  //      dx = r * m_x - 1 in [-2^-5, 2^-4)
  //    is exact, m_x = (1 + dx) / r and
  //      log2(|x|) = (e_x - log2(r)) + log2(1 + dx).
  //    -log2(r) = -log2(R[idx])_hi + -log2(R[idx])_lo, and
  //    e_x_hi = e_x + -log2(R[idx])_hi is exact. For x in [1 - 2^-4, 1),
  //    e_x = -1 and R[15] = 1/2, so e_x_hi = 0 and there is no cancellation.
  //    Without FMA, dx is computed exactly by splitting m_x as c + cd, where c
  //    keeps the top 11 significand bits, so that r * c and r * cd are exact.
  // 4. Early overflow/underflow check with the estimate
  //      z = y * (e_x_hi + dx * log2(e)).
  //    |log2(1 + dx) - dx * log2(e)| < 2^-8, so for |y * log2(|x|)| <= 128,
  //    |z - y * log2(|x|)| < 4. Hence z > 132 overflows and z < -155
  //    underflows. These cases return early.
  // 5. Compute log2(|x|) = log2_x_hi + log2_x_lo:
  //     a. log2(1 + dx) = dx * log2(e) + dx^2 * Q(dx), where Q is a degree-4
  //        minimax polynomial evaluated in single precision (Estrin's scheme).
  //     b. dx * kLog2EHi is computed exactly as a hi + lo pair with Dekker's
  //        product, using 12-bit truncation splits of dx and kLog2EHi, and
  //        dx * kLog2ELo is added to the lo part.
  //     c. Sum e_x_hi + dx * log2(e) with an exact two-sum, add all the low
  //        parts (including -log2(R[idx])_lo and dx^2 * Q(dx)) and renormalize
  //        with a second exact two-sum.
  // 6. Compute y * log2(|x|) = total_hi + total_lo, with the product
  //    y * log2_x_hi computed exactly by Dekker's product (12-bit truncation
  //    splits of y and log2_x_hi) and y * log2_x_lo added to the lo part.
  // 7. To compute 2^(total_hi + total_lo):
  //     a. k = round(total_hi), rem = (total_hi - k) + total_lo, with
  //        |rem| <= 0.5. If k > 128 the result overflows. If k < -150 it
  //        underflows. These cases return early.
  //     b. 2^rem = 1 + rem * P(rem), where P is a degree-5 minimax
  //        polynomial, evaluated with Estrin's scheme for its higher terms.
  //     c. Compute 2^k * 2^rem by adding k to the exponent bits of 2^rem with
  //        __ripple_exp_ldexpf, which also rounds subnormal results and
  //        overflows to infinity.
  // 8. Apply the sign from step 1b and return.

  // 0a. Special values and thresholds.
  const float kTwoP24 = 0x1p24f;
  const float kMinNormal = 0x1p-126f;
  const float kYUpperBound = 1744361984.0f;
  const float kYLowerBound =
      1.9868214018448071556122158654034137725830078125e-10f;

  // 0b. log2(e) split as high + low, and the high part split again by 12-bit
  // truncation.
  const float kLog2EHi = 1.44269502162933349609375f;
  const float kLog2ELo = 1.925963033500011079013347625732421875e-8f;
  const float kLog2EHiH = 1.4423828125f;
  const float kLog2EHiL = 3.1220912933349609375e-4f;

  // 0c. Obtain the minimax polynomial by running `sollya file.sollya`.
  // ------------------------ file.sollya ----------------------------------
  // log2_e = 0x1.715476p0 + 0x1.4ae0cp-26;
  // f = (log2(1 + x) - x * log2_e) / x^2;
  // Q = fpminimax(f, 4, [|SG...|], [-2^-5, 2^-4]);
  // print("polynomial Q(x):", Q);
  // print("error:",
  //       dirtyinfnorm(((log2(1 + x) - x * log2_e) - x^2 * Q) / x,
  //                    [-2^-5, 2^-4]));
  // -----------------------------------------------------------------------
  // The error is about 8.2e-11.
  const float kQ0 = -0.721347510814666748046875f;
  const float kQ1 = 0.480898380279541015625f;
  const float kQ2 = -0.3606998920440673828125f;
  const float kQ3 = 0.2886703312397003173828125f;
  const float kQ4 = -0.224490106105804443359375f;

  // 0d. Obtain the minimax polynomial by running `sollya file.sollya`.
  // ------------------------ file.sollya ----------------------------------
  // P = fpminimax((2^x - 1) / x, 5, [|SG...|], [-0.5, 0.5]);
  // print("polynomial P(x):", P);
  // print("error:", dirtyinfnorm((1 + x * P - 2^x) / 2^x, [-0.5, 0.5]));
  // print("evaluate 2^x as 1 + x * P(x)");
  // -----------------------------------------------------------------------
  // The error is about 4.9e-9.
  const float kE0 = 0.693147182464599609375f;
  const float kE1 = 0.24022649228572845458984375f;
  const float kE2 = 5.55036626756191253662109375e-2f;
  const float kE3 = 9.6183232963085174560546875e-3f;
  const float kE4 = 1.338789355941116809844970703125e-3f;
  const float kE5 = 1.537671196274459362030029296875e-4f;

  ripple_block_t BS = ripple_set_block_shape(0, 32);
  float x = _VEC_TO_RIPPLE(32, float, BS, vx);
  float y = _VEC_TO_RIPPLE(32, float, BS, vy);
  float ax = __builtin_fabsf(x);
  float ay = __builtin_fabsf(y);
  int y_class = __ripple_pow_classify_y(y);
  float result = ripple_broadcast(BS, 0b1, 0.f);

  // 1a. Special cases.
  if (y == 0.0f || x == 1.0f) {
    // pow(x, +-0) = 1, even for NaN x, and pow(1, y) = 1, even for NaN y.
    result = ripple_broadcast(BS, 0b1, 1.0f);
  } else if (__builtin_isnan(x) || __builtin_isnan(y)) {
    result = x + y;
  } else if (ay >= kYUpperBound) {
    // |y * log2(|x|)| >= 150 unless |x| = 1. Such a y is +-inf or an even
    // integer, so the result is positive: +inf when |x| > 1 and y > 0, or
    // |x| < 1 and y < 0, and +0 in the other two cases.
    if (ax == 1.0f) {
      result = ripple_broadcast(BS, 0b1, 1.0f);
    } else if ((ax < 1.0f) == (y < 0.0f)) {
      result = ripple_broadcast(BS, 0b1, __builtin_inff());
    } else {
      result = ripple_broadcast(BS, 0b1, 0.f);
    }
  } else if (__builtin_isinf(x) || x == 0.0f) {
    // |x| in {0, inf}: the magnitude is |x| for y > 0 and 1/|x| for y < 0.
    // The sign is negative only for x in {-0, -inf} and odd integer y.
    // Select 1/|x| directly rather than dividing: HVX_MathLib.h lowers vector
    // fdiv to ripple_fp32_div_hvx, which does not handle 0 or inf divisors.
    result = y < 0.0f ? (ax == 0.0f ? __builtin_inff() : 0.0f) : ax;
    result = ((__builtin_signbit(x) != 0) & (y_class == __RIPPLE_POW_Y_ODD))
                 ? -result
                 : result;
  } else if ((x < 0.0f) & (y_class == __RIPPLE_POW_Y_NOT_INT)) {
    // 1b. pow(negative finite, finite non-integer) is NaN.
    result = __builtin_nanf("");
  } else if (ay <= kYLowerBound) {
    // |y * log2(|x|)| < 2^-25, so the result rounds to 1.
    result = ripple_broadcast(BS, 0b1, 1.0f);
  } else {
    // 1b. Odd integer y with x < 0 gives a negative result. Continue with |x|.
    int negate = (x < 0.0f) & (y_class == __RIPPLE_POW_Y_ODD);

    // 3. Range reduction: |x| = 2^e_x * m_x, with m_x in [1, 2) and
    // subnormals scaled by 2^24 first.
    float m_x = ax;
    int e_x = 0;
    if (ax < kMinNormal) {
      m_x = ax * kTwoP24;
      e_x = -24;
    }
    unsigned int m_bits = __builtin_bit_cast(unsigned int, m_x);
    e_x += (int)(m_bits >> 23) - 127;
    int idx = (int)((m_bits >> 19) & 15U);
    m_bits = (m_bits & ((1U << 23) - 1U)) | (127U << 23);
    m_x = __builtin_bit_cast(float, m_bits);

    // Look up r = R[idx] and -log2(r) = log2_r_hi + log2_r_lo.
    HVX_Vector table0 = __ripple_powf_prepare_table(POWF_LOG2_R_TABLES[0]);
    HVX_Vector table1 = __ripple_powf_prepare_table(POWF_LOG2_R_TABLES[1]);
    float r = __ripple_powf_lookup(BS, table0, idx, 0);
    float log2_r_hi = __ripple_powf_lookup(BS, table0, idx, 1);
    float log2_r_lo = __ripple_powf_lookup(BS, table1, idx, 0);

    // dx = r * m_x - 1, exact. r has at most 5 significant bits and
    // m_x = c + cd, where c keeps the top 11 significand bits, so r * c,
    // r * c - 1 (Sterbenz), r * cd and their sum are exact.
    float c = __ripple_pow_clear_low_bits(m_x, 13);
    float cd = m_x - c;
    float dx_hi = r * c - 1.0f;
    float dx = r * cd + dx_hi;

    // e_x + -log2(r)_hi is exact: log2_r_hi has 16 significant bits and
    // |e_x| <= 150 < 2^8.
    float e_x_hi = (float)e_x + log2_r_hi;

    // 4. Early overflow/underflow check, z ~ y * log2(|x|) within 4.
    float z = y * (dx * kLog2EHi + e_x_hi);
    if (z > 132.0f) {
      // Overflow.
      result = __builtin_inff();
    } else if (z < -155.0f) {
      // Underflow.
      result = 0.0f;
    } else {
      // 5a. dx^2 * Q(dx), with Q evaluated using Estrin's scheme.
      float dx2 = dx * dx;
      float q = (kQ0 + dx * kQ1) + dx2 * ((kQ2 + dx * kQ3) + dx2 * kQ4);
      float q_tail = dx2 * q;

      // 5b. dx * log2(e) = dx_log2_e_hi + dx_log2_e_lo. dx * kLog2EHi is
      // exact by Dekker's product with dx = dx_h + dx_l.
      float dx_h = __ripple_pow_trunc12(dx);
      float dx_l = dx - dx_h;
      float dx_log2_e_hi = dx * kLog2EHi;
      float dx_log2_e_lo =
          (((dx_h * kLog2EHiH - dx_log2_e_hi) + dx_h * kLog2EHiL) +
           dx_l * kLog2EHiH) +
          dx_l * kLog2EHiL;
      dx_log2_e_lo = dx * kLog2ELo + dx_log2_e_lo;

      // 5c. log2(|x|) = e_x_hi + dx_log2_e_hi + (low parts). The first sum
      // is an exact two-sum (no assumption on the magnitudes).
      float sum_hi = e_x_hi + dx_log2_e_hi;
      float sum_t1 = sum_hi - e_x_hi;
      float sum_t2 = sum_hi - sum_t1;
      float sum_lo = (dx_log2_e_hi - sum_t1) + (e_x_hi - sum_t2);
      float log2_x_lo = (dx_log2_e_lo + q_tail) + log2_r_lo + sum_lo;
      float log2_x_hi = sum_hi + log2_x_lo;
      float log2_t1 = log2_x_hi - sum_hi;
      float log2_t2 = log2_x_hi - log2_t1;
      log2_x_lo = (log2_x_lo - log2_t1) + (sum_hi - log2_t2);

      // 6. y * log2(|x|) = total_hi + total_lo. y * log2_x_hi is exact by
      // Dekker's product with y = y_h + y_l and log2_x_hi = l_h + l_l.
      float y_h = __ripple_pow_trunc12(y);
      float y_l = y - y_h;
      float l_h = __ripple_pow_trunc12(log2_x_hi);
      float l_l = log2_x_hi - l_h;
      float total_hi = y * log2_x_hi;
      float total_lo =
          (((y_h * l_h - total_hi) + y_h * l_l) + y_l * l_h) + y_l * l_l;
      total_lo = y * log2_x_lo + total_lo;

      // 7a. k = round(total_hi), rem = (total_hi - k) + total_lo.
      float round_bias = total_hi < 0.0f ? -0.5f : 0.5f;
      int k = _VEC_TO_RIPPLE(32, int, BS,
                             _ripple_internal_w_from_sf(_RIPPLE_TO_VEC(
                                 32, float, BS, total_hi + round_bias)));
      float rem = (total_hi - (float)k) + total_lo;

      if (k > 128) {
        // Overflow.
        result = __builtin_inff();
      } else if (k < -150) {
        // Underflow.
        result = 0.0f;
      } else {
        // 7b. 2^rem = 1 + rem * (kE0 + rem * p), where p is the degree-4
        // part of P evaluated with Estrin's scheme, so that only one rounding
        // happens at the scale of kE0.
        float rem2 = rem * rem;
        float p = (kE1 + rem * kE2) + rem2 * ((kE3 + rem * kE4) + rem2 * kE5);
        float exp2_rem = 1.0f + rem * (kE0 + rem * p);

        // 7c. 2^(k + rem) = 2^k * 2^rem.
        result = __ripple_exp_ldexpf(exp2_rem, k);
      }
    }

    // 8. Account for sign.
    result = negate ? -result : result;
  }

  return _RIPPLE_TO_VEC(32, float, BS, result);
}

// The HVX floating-point intrinsics used below are available from v68.
#if __HVX_ARCH__ >= 68
RIPPLE_INTRIN_INLINE HVX_Vector ripple_pow_f32(HVX_Vector a, HVX_Vector b,
                                               bool safe) {
  // multiply by log 2 to change exponential base
  HVX_Vector exp_qf = Q6_Vqf32_vmpy_VsfVsf(b, Q6_V_vsplat_R(0x3f317218));
  HVX_Vector log_qf =
      Q6_Vqf32_vadd_VsfVsf(ripple_fast_log2_f32(a, safe), Q6_V_vzero());
  HVX_Vector log_res_qf = Q6_Vqf32_vmpy_Vqf32Vqf32(log_qf, exp_qf);
  return ripple_expf32_hvx_schraudolph(Q6_Vsf_equals_Vqf32(log_res_qf), safe);
}

RIPPLE_INTRIN_INLINE HVX_Vector ripple_pow_f16(HVX_Vector a, HVX_Vector b,
                                               bool safe, bool promote) {
  // multiply by log 2 to change exponential base
  HVX_Vector exp_qf = Q6_Vqf16_vmpy_VhfVhf(b, Q6_Vh_vsplat_R(0x398c));
  HVX_Vector log_qf =
      Q6_Vqf16_vadd_VhfVhf(ripple_fast_log2_f16(a, safe), Q6_V_vzero());
  HVX_Vector log_res_qf = Q6_Vqf16_vmpy_Vqf16Vqf16(log_qf, exp_qf);
  HVX_Vector log_res_hf = Q6_Vhf_equals_Vqf16(log_res_qf);
  if (promote)
    return ripple_expf16_hvx_promote(log_res_hf, safe);
  else
    return ripple_expf16_hvx_schraudolph(log_res_hf, safe);
}

#endif // __HVX_ARCH__ >= 68
#undef _RIPPLE_TO_VEC
#undef _VEC_TO_RIPPLE
#undef __RIPPLE_POW_Y_NOT_INT
#undef __RIPPLE_POW_Y_ODD
#undef __RIPPLE_POW_Y_EVEN

#endif
