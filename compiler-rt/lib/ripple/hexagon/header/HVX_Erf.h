//===------------------------------ HVX_Erf.h -----------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===------------------------------------------------------------------------===//
//
// Implementations of erff and erfcf.
//
//===------------------------------------------------------------------------===//

#pragma once

#include "HVX_Expf.h"
#include "__ripple_func_attribs.h"
#include <hexagon_protos.h>
#include <hexagon_types.h>
#include <ripple.h>
#include <ripple_hvx.h>

// The vector conversion helpers are templates in C++ and macros in C.
#ifdef __cplusplus
#define _RIPPLE_TO_VEC(N, T, BS, X) ripple_to_vec<N>((T)(X))
#else
#define _RIPPLE_TO_VEC(N, T, BS, X) ripple_to_vec(N, (T)(X))
#endif
#define _VEC_TO_RIPPLE(N, T, BS, X)                                            \
  vec_to_ripple((BS), (T __attribute__((vector_size(sizeof(X)))))(X))

float erff(float);
float erfcf(float);

// Four degree-7 polynomials P0..P3 with eight coefficients each, stored
// coefficient-major: ERFF_COEFFS[k][j] is coefficient ck of Pj. The 32 floats
// fill one 128-byte HVX vector, and each __ripple_erf_vlut32_w bank (eight
// words) holds two coefficients for all four pieces.
//   P0(x),         x in [0, 0.75).
//   P1(x - 1.25),  x in [0.75, 1.75).
//   P2(x - 2.25),  x in [1.75, 2.75).
//   P3(x - 3.375), x in [2.75, 4).
static const float ERFF_COEFFS[8][4] __attribute__((aligned(128))) = {
    // c0 for P0 through P3.
    {0.f, 0.922900259494781494140625f, 0.998537242412567138671875f,
     0.99999821186065673828125f},
    // c1 for P0 through P3.
    {1.128379344940185546875f, 0.23652096092700958251953125f,
     7.1423980407416820526123046875e-3f,
     1.27229131976491771638393402099609375e-5f},
    // c2 for P0 through P3.
    {-2.2734655431122519075870513916015625e-5f, -0.2956710755825042724609375f,
     -1.606601662933826446533203125e-2f,
     -4.424011785886250436305999755859375e-5f},
    // c3 for P0 through P3.
    {-0.375655353069305419921875f, 0.167543113231658935546875f,
     2.17210389673709869384765625e-2f, 9.34024210437200963497161865234375e-5f},
    // c4 for P0 through P3.
    {-3.6355988122522830963134765625e-3f, -5.750837735831737518310546875e-3f,
     -1.916342414915561676025390625e-2f,
     -1.2914641411043703556060791015625e-4f},
    // c5 for P0 through P3.
    {0.12599159777164459228515625f, -4.72746677696704864501953125e-2f,
     1.0701813735067844390869140625e-2f,
     1.57213755301199853420257568359375e-4f},
    // c6 for P0 through P3.
    {-2.342177368700504302978515625e-2f, 1.86081491410732269287109375e-2f,
     -2.4018124677240848541259765625e-3f,
     -1.93519095773808658123016357421875e-4f},
    // c7 for P0 through P3.
    {-9.11043398082256317138671875e-3f, 4.093755967915058135986328125e-3f,
     -8.84109176695346832275390625e-4f, 1.2227150727994740009307861328125e-4f},
};

// Center and seven coefficients for eight degree-6 pieces P0..P7, stored
// value-major in two 128-byte tables: ERFCF_COEFFS[t][v][j] is value 4t + v of
// {center, c0, ..., c6} for Pj. Each value occupies one __ripple_erf_vlut32_w
// bank.
static const float ERFCF_COEFFS[2][4][8] __attribute__((aligned(128))) = {
    {
        // center for P0 through P7.
        {0.25f, 0.8125f, 1.5f, 2.375f, 3.5625f, 5.15625f, 7.28125f, 9.375f},
        // c0 for P0 through P7.
        {0.77034652233123779296875f, 0.48481082916259765625f,
         0.3215854167938232421875f, 0.22050569951534271240234375f,
         0.15275193750858306884765625f, 0.10746724903583526611328125f,
         7.6774261891841888427734375e-2f, 5.9843547642230987548828125e-2f},
        // c1 for P0 through P7.
        {-0.743206799030303955078125f, -0.3405620753765106201171875f,
         -0.1636231243610382080078125f, -8.0977268517017364501953125e-2f,
         -4.0021724998950958251953125e-2f, -2.012322284281253814697265625e-2f,
         -1.035401783883571624755859375e-2f,
         -6.312667392194271087646484375e-3f},
        // c2 for P0 through P7.
        {0.584548056125640869140625f, 0.2081044614315032958984375f,
         7.61510431766510009765625e-2f, 2.818479947745800018310546875e-2f,
         1.0174817405641078948974609375e-2f,
         3.70707013644278049468994140625e-3f,
         1.38420448638498783111572265625e-3f,
         6.6228234209120273590087890625e-4f},
    },
    {
        // c3 for P0 through P7.
        {-0.39793002605438232421875f, -0.114275880157947540283203125f,
         -3.29191721975803375244140625e-2f, -9.35408659279346466064453125e-3f,
         -2.514302730560302734375e-3f, -6.71964953653514385223388671875e-4f,
         -1.83376352651976048946380615234375e-4f,
         -6.9109824835322797298431396484375e-5f},
        // c4 for P0 through P7.
        {0.24239479005336761474609375f, 5.76030276715755462646484375e-2f,
         1.33747421205043792724609375e-2f, 2.98015563748776912689208984375e-3f,
         6.060893065296113491058349609375e-4f,
         1.201238992507569491863250732421875e-4f,
         2.4116541680996306240558624267578125e-5f,
         7.2030170485959388315677642822265625e-6f},
        // c5 for P0 through P7.
        {-0.1386881768703460693359375f, -2.7862466871738433837890625e-2f,
         -5.3119580261409282684326171875e-3f,
         -9.478483698330819606781005859375e-4f,
         -1.488344860263168811798095703125e-4f,
         -2.2093197912909090518951416015625e-5f,
         -3.284713557150098495185375213623046875e-6f,
         -7.5199324101049569435417652130126953125e-7f},
        // c6 for P0 through P7.
        {7.1834348142147064208984375e-2f, 1.2166612781584262847900390625e-2f,
         1.93544360809028148651123046875e-3f,
         2.750752610154449939727783203125e-4f,
         3.382267823326401412487030029296875e-5f,
         3.796042847170610912144184112548828125e-6f,
         4.20509053355999640189111232757568359375e-7f,
         5.47704956943562137894332408905029296875e-8f},
    },
};

RIPPLE_INTRIN_INLINE int __ripple_erff_interval_and_get_center(const float x,
                                                               float *center) {
  int b = ((int)(x * 4.0f) + 1) >> 2;
  b -= b >> 2;
  *center = (float)(b * (10 - (b >> 1))) * 0.125f;
  return b;
}

// On 128-byte HVX, vlut32 with byte index b and bank selector Rt writes a
// nonzero result only when b / 32 == Rt, and reads byte 2 * (b % 64) + (b / 64)
// % 2 of the table operand. __ripple_erf_vlut32_prepare_table reorders a
// natural-order 128-byte table so that byte index b reads byte b instead.
RIPPLE_INTRIN_INLINE HVX_Vector
__ripple_erf_vlut32_prepare_table(const void *table) {
  const HVX_Vector t = *(const HVX_Vector *)table;
  HVX_VectorPair tmp = Q6_W_vshuff_VVR(t, t, 64);
  return Q6_V_lo_W(Q6_W_vshuff_VVR(Q6_V_hi_W(tmp), Q6_V_lo_W(tmp), 127));
}

// Returns, per lane, 32-bit word `word` of the table passed to
// __ripple_erf_vlut32_prepare_table. Each word index must be in [0, 32) and
// lie in bank `bank` (word / 8 == bank), so a single vlut32 suffices.
RIPPLE_INTRIN_INLINE v32f32 __ripple_erf_vlut32_w(v32i32 vword,
                                                  HVX_Vector prepared,
                                                  unsigned int bank) {
  ripple_block_t BS = ripple_set_block_shape(0, 32);
  unsigned int word = _VEC_TO_RIPPLE(32, unsigned int, BS, vword);
  // Byte indices {b, b + 1, b + 2, b + 3} of the selected word.
  unsigned int b = 4u * word;
  unsigned int packed =
      b | ((b + 1u) << 8) | ((b + 2u) << 16) | ((b + 3u) << 24);
  HVX_Vector indices = _RIPPLE_TO_VEC(32, unsigned int, BS, packed);
  return Q6_Vb_vlut32_VbVbR(indices, prepared, bank);
}

/*
 * Select coefficients 0 through 7 of erff piece `interval` for 32 lanes. Each
 * word of interval must be in {0, 1, 2, 3}.
 */
RIPPLE_INTRIN_INLINE void
__ripple_erf_lookup_coefs(v32i32 interval, v32f32 *coeffs0, v32f32 *coeffs1,
                          v32f32 *coeffs2, v32f32 *coeffs3, v32f32 *coeffs4,
                          v32f32 *coeffs5, v32f32 *coeffs6, v32f32 *coeffs7) {
  const HVX_Vector table = __ripple_erf_vlut32_prepare_table(ERFF_COEFFS);
  // Coefficient ck of piece j is word 4k + j, in bank k / 2.
  *coeffs0 = __ripple_erf_vlut32_w(interval, table, 0);
  *coeffs1 = __ripple_erf_vlut32_w(interval + 4, table, 0);
  *coeffs2 = __ripple_erf_vlut32_w(interval + 8, table, 1);
  *coeffs3 = __ripple_erf_vlut32_w(interval + 12, table, 1);
  *coeffs4 = __ripple_erf_vlut32_w(interval + 16, table, 2);
  *coeffs5 = __ripple_erf_vlut32_w(interval + 20, table, 2);
  *coeffs6 = __ripple_erf_vlut32_w(interval + 24, table, 3);
  *coeffs7 = __ripple_erf_vlut32_w(interval + 28, table, 3);
}

/*
 * Select the center and coefficients 0 through 6 of erfcf piece `interval`
 * for 32 lanes. Each word of interval must be in {0, ..., 7}.
 */
RIPPLE_INTRIN_INLINE void
__ripple_erfcf_lookup_coefs(v32i32 interval, v32f32 *center, v32f32 *coeffs0,
                            v32f32 *coeffs1, v32f32 *coeffs2, v32f32 *coeffs3,
                            v32f32 *coeffs4, v32f32 *coeffs5, v32f32 *coeffs6) {
  const HVX_Vector table0 = __ripple_erf_vlut32_prepare_table(ERFCF_COEFFS[0]);
  const HVX_Vector table1 = __ripple_erf_vlut32_prepare_table(ERFCF_COEFFS[1]);
  // Value v of {center, c0, ..., c6} for piece j is word 8 (v % 4) + j of
  // table v / 4, in bank v % 4.
  *center = __ripple_erf_vlut32_w(interval, table0, 0);
  *coeffs0 = __ripple_erf_vlut32_w(interval + 8, table0, 1);
  *coeffs1 = __ripple_erf_vlut32_w(interval + 16, table0, 2);
  *coeffs2 = __ripple_erf_vlut32_w(interval + 24, table0, 3);
  *coeffs3 = __ripple_erf_vlut32_w(interval, table1, 0);
  *coeffs4 = __ripple_erf_vlut32_w(interval + 8, table1, 1);
  *coeffs5 = __ripple_erf_vlut32_w(interval + 16, table1, 2);
  *coeffs6 = __ripple_erf_vlut32_w(interval + 24, table1, 3);
}

RIPPLE_CANDIDATE_INLINE f32t32 ripple_ew_pure_erff(f32t32 vx) {
  // High-level overview:
  // 1. Compute IsNeg = x < 0 and consequently compute X = abs(x);
  // 2. If X is NaN -> result = NaN
  // 3. For X in [0, 4] use a 4-piece degree-7 polynomial.
  // 4. If X >= 4 -> result = 1.
  // 5. Since, erf(t) = -erf(-t) -> use IsNeg and result to obtain erf(x).

  ripple_block_t BS = ripple_set_block_shape(0, 32);
  float x = _VEC_TO_RIPPLE(32, float, BS, vx);
  float result = ripple_broadcast(BS, 0b1, 0.f);
  int is_neg = __builtin_signbit(x);
  x = is_neg ? -x : x;

  if (__builtin_isnan(x)) {
    result = x;
  } else if (x < 4.f) {
    // Compute the piecewise polynomial by running `sollya file.sollya`.
    // ------------------------ file.sollya -----------------------------
    // prec = 200!;
    // n = 7;
    //
    // i = [1b-30; 0.75];
    // f = erf(x);
    // // Force P0(0) = 0 to preserve relative accuracy for tiny inputs.
    // p = fpminimax(f, [|1,...,7|], [|SG...|], i, relative);
    // print("For 1b-30 <= a < 0.75, where a = abs(input):");
    // print("degree =", n);
    // print("polynomial P0(x):", p);
    // print("Evaluate result = P0(a).");
    // print("--------------------");
    //
    // b = [|0.75, 1.75, 2.75, 4|];
    // for j from 0 to 2 do {
    //   c = (b[j]+b[j+1])/2;
    //   i = [b[j]-c; b[j+1]-c];
    //   f = erf(x+c);
    //   p = fpminimax(f, n, [|SG...|], i, absolute);
    //   print("For", b[j], "<= a <", b[j+1], ", where a = abs(input):");
    //   print("degree =", n);
    //   print("polynomial P(x):", p);
    //   print("Evaluate result = P(a-center), where center =", evaluate(c,0));
    //   print("--------------------");
    // };
    // ---------------------------------------------------------------
    float center;
    int interval = __ripple_erff_interval_and_get_center(x, &center);
    v32f32 vc0, vc1, vc2, vc3, vc4, vc5, vc6, vc7;
    __ripple_erf_lookup_coefs(_RIPPLE_TO_VEC(32, int, BS, interval), &vc0, &vc1,
                              &vc2, &vc3, &vc4, &vc5, &vc6, &vc7);
    float c0 = _VEC_TO_RIPPLE(32, float, BS, vc0);
    float c1 = _VEC_TO_RIPPLE(32, float, BS, vc1);
    float c2 = _VEC_TO_RIPPLE(32, float, BS, vc2);
    float c3 = _VEC_TO_RIPPLE(32, float, BS, vc3);
    float c4 = _VEC_TO_RIPPLE(32, float, BS, vc4);
    float c5 = _VEC_TO_RIPPLE(32, float, BS, vc5);
    float c6 = _VEC_TO_RIPPLE(32, float, BS, vc6);
    float c7 = _VEC_TO_RIPPLE(32, float, BS, vc7);
    float t = x - center;
    result = c7;
    result = c6 + result * t;
    result = c5 + result * t;
    result = c4 + result * t;
    result = c3 + result * t;
    result = c2 + result * t;
    result = c1 + result * t;
    result = c0 + result * t;
  } else {
    result = ripple_broadcast(BS, 0b1, 1.f);
  }
  result = is_neg ? -result : result;
  return _RIPPLE_TO_VEC(32, float, BS, result);
}

// for x in [0, 10.2] returns the interval id it is part
// of for the intervals:
// |0, 0.5, 1.125, 1.875, 2.875, 4.25, 6.0625, 8.5, 10.2|
RIPPLE_INTRIN_INLINE int _erfcf_interval(float x) {
  if (x < 0.5f) {
    return 0;
  } else if (x < 1.125f) {
    return 1;
  } else if (x < 1.875f) {
    return 2;
  } else if (x < 2.875f) {
    return 3;
  } else if (x < 4.25f) {
    return 4;
  } else if (x < 6.0625f) {
    return 5;
  } else if (x < 8.5f) {
    return 6;
  }
  return 7;
}

RIPPLE_CANDIDATE_INLINE f32t32 ripple_ew_pure_erfcf(f32t32 vx) {
  ripple_block_t BS = ripple_set_block_shape(0, 32);
  float x = _VEC_TO_RIPPLE(32, float, BS, vx);

  // High-level overview:
  // 1. Define IsNeg = x < 0, consequently obtain X = IsNeg ? -X : X;
  // 2. If X is NaN -> result = NaN.
  // 3. If X in [0, 10.2] use a 8-piece polynomial, to approximate
  //    P(x+c) = (exp((x+c)^2) * (erfc(x+c)),
  //    obtain erfc(x+c) as P(x+c) * exp(-(x+c)^2).
  // 4. Obtain ercf(x) =

  int is_neg = __builtin_signbit(x);
  float X = is_neg ? -x : x;
  float result = ripple_broadcast(BS, 0b1, 0.f);
  if (__builtin_isnan(X)) {
    result = X;
  } else if (X < 10.2) {
    // Obtain the coefficients of 8-piece polynomial using sollya file.sollya.
    // --------------------------- file.sollya -------------------------------
    // prec = 500!;
    // n = 6;
    // b = [|0, 0.5, 1.125, 1.875, 2.875, 4.25, 6.0625, 8.5, 10.2|];
    // centers = [|0.25, 0.8125, 1.5, 2.375, 3.5625, 5.15625, 7.28125, 9.375|];
    //
    // for j from 0 to 7 do {
    //   c = centers[j];
    //   i = [b[j]-c; b[j+1]-c];
    //   f = exp((x+c)^2)*(1-erf(x+c));
    //   p = fpminimax(f, n, [|SG...|], i, relative);
    //   print("piece =", j, "lower bound =", b[j], "upper bound =", b[j+1]);
    //   print("center =", c, "degree =", n);
    //   print("polynomial P(x):", p);
    //   print("--------------------");
    // };
    // -----------------------------------------------------------------------
    int interval = _erfcf_interval(X);
    v32f32 vcenter, vc0, vc1, vc2, vc3, vc4, vc5, vc6;
    __ripple_erfcf_lookup_coefs(_RIPPLE_TO_VEC(32, int, BS, interval), &vcenter,
                                &vc0, &vc1, &vc2, &vc3, &vc4, &vc5, &vc6);
    float center = _VEC_TO_RIPPLE(32, float, BS, vcenter);
    float c0 = _VEC_TO_RIPPLE(32, float, BS, vc0);
    float c1 = _VEC_TO_RIPPLE(32, float, BS, vc1);
    float c2 = _VEC_TO_RIPPLE(32, float, BS, vc2);
    float c3 = _VEC_TO_RIPPLE(32, float, BS, vc3);
    float c4 = _VEC_TO_RIPPLE(32, float, BS, vc4);
    float c5 = _VEC_TO_RIPPLE(32, float, BS, vc5);
    float c6 = _VEC_TO_RIPPLE(32, float, BS, vc6);
    float t = X - center;
    float exp_minus_tsq = __ripple_expf_for_expx_nonfinite_positive(BS, -X * X);
    result = c6;
    result = c5 + result * t;
    result = c4 + result * t;
    result = c3 + result * t;
    result = c2 + result * t;
    result = c1 + result * t;
    result = c0 + result * t;
    result *= exp_minus_tsq;
  } else {
    result = ripple_broadcast(BS, 0b1, 0.f);
  }

  result = is_neg ? 2.f - result : result;
  return _RIPPLE_TO_VEC(32, float, BS, result);
}

#undef _RIPPLE_TO_VEC
#undef _VEC_TO_RIPPLE
