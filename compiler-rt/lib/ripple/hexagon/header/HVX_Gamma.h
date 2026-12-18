//===---------------------------- HVX_Gamma.h -----------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Declarations and definitions for tgammaf and lgammaf.
//
//===----------------------------------------------------------------------===//

#pragma once

#include "__ripple_func_attribs.h"
#include <hexagon_protos.h>
#include <ripple.h>
#include <ripple_hvx.h>
#include <stdint.h>

// Candidate bodies use 128-byte HVX vectors and require -fenable-ripple.
#if defined(__HVX_LENGTH__) && __HVX_LENGTH__ != 128
#error "HVX_Gamma.h requires -mhvx-length=128B"
#endif

#include "ripple_div_f32_f16_hvx.h"
#include "ripple_trunc_round_f32_f16.h"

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
float tgammaf(float);
float lgammaf(float);
#ifdef __cplusplus
}
#endif

// Coefficients computed using Sollya.
// Run with: `sollya --nocolor tgammaf.sollya` to find FP32 polynomials for
// Gamma(1+a), its small log2 residual, sin(pi*h)/(pi*h), and 2^v.
// Fit errors alone do not prove a ULP bound. The target is <=6 ULP with
// round-to-nearest FP32 operations and gradual underflow; validate device
// arithmetic too. Compile without fast math or reassociation.
// Host validation: 110,358,676 evaluations, maximum 4.577435 ULP, with MPFR
// confirmation of the worst inputs. Both signs were swept exhaustively for
// 0.5 <= abs(x) <= 42; smaller magnitudes were sampled. This is not full-domain
// certification.
// -------------------- tgammaf.sollya ----------------------------
// prec=200!;
// bernoulli=[|1/6,-1/30,1/42,-1/30,5/66,-691/2730,7/6,-3617/510,
//              43867/798,-174611/330,854513/138,-236364091/2730|];
// z=x+32;
// lg=(z-1/2)*log(z)-z+log(2*pi)/2;
// for k from 1 to 12 do {lg=lg+bernoulli[k-1]/((2*k)*(2*k-1)*z^(2*k-1));};
// for k from 0 to 31 do {lg=lg-log(x+k);};
// origins=[|1/2,1,2,3,4,5,6,7|];
// for j from 0 to 7 do {
//   c=origins[j]; e=nearestint(substitute(lg,j+3/2)/log(2));
//   i=[j-c;j-c+1]; f=exp(substitute(lg,x+c+1))*2^(-e);
//   p=fpminimax(f,10,[|SG...|],i,relative);
//   print("CORECENTER",j,c); print("COREE",j,e);
//   print("core estimated error",j,dirtyinfnorm(p/f-1,i));
//   for k from 0 to 10 do {print("CORE",j,k,coeff(p,k));};
// };
// b=[|8,10,12.5,15.5,19,23.5,29,35,42|];
// for j from 0 to 7 do {
//   c=(b[j]+b[j+1])/2; e=nearestint(substitute(lg,c+1)/log(2));
//   slope=nearestint(16*log(c)/log(2))/16;
//   i=[b[j]-c;b[j+1]-c]; f=substitute(lg,x+c+1)/log(2)-e-slope*x;
//   p=fpminimax(f,7,[|SG...|],i,absolute);
//   print("LOGCENTER",j,c); print("LOGE",j,e); print("LOGSLOPE",j,slope);
//   print("log estimated error",j,dirtyinfnorm(p-f,i));
//   for k from 0 to 7 do {print("LOG",j,k,coeff(p,k));};
// };
// f=1; v=1;
// for k from 1 to 15 do {v=-v*pi^2/((2*k)*(2*k+1));f=f+v*x^k;};
// p=1+fpminimax(f-1,[|1,...,7|],[|SG...|],[1b-30;1/4],absolute);
// print("sinc estimated error",dirtyinfnorm(p/f-1,[0;1/4]));
// for k from 0 to 7 do {print("SINC",k,coeff(p,k));};
// f=2^x; i=[-1/2-1b-16;1/2+1b-16];
// p=fpminimax(f,7,[|SG...|],i,relative);
// print("exp estimated error",dirtyinfnorm(p/f-1,i));
// for k from 0 to 7 do {print("EXP",k,coeff(p,k));};
// quit;
// ----------------------------------------------------------------

// Transpose the eight pieces: each coefficient column occupies 32 bytes.
// Group four columns into one aligned 128-byte HVX load for vlut32. The
// exponent columns contain int32 values, not floating-point scales.
// The final log group also contains SINC, keeping all loads in bounds.
static const struct {
  float core[11][8];
  int core_exp[8];
  float log[8][8];
  float log_center[8];
  float log_slope[8];
  int log_exp[8];
  float sinc[8];
  float exp[8];
} TGAMMAF_COEFFS __attribute__((aligned(128))) = {
    // CORE[k][j], j <= a < j+1. Origins are {0.5, 1, ..., 7}.
    {{0.886226952075958251953125f, 1.0f, 0.5f, 0.375f, 0.375f, 0.46875f,
      0.3515625f, 0.3076171875f},
     {3.23382914066314697265625e-2f, 0.422784328460693359375f,
      0.4613921642303466796875f, 0.471044123172760009765625f,
      0.564794123172760009765625f, 0.799742639064788818359375f,
      0.658400714397430419921875f, 0.620045959949493408203125f},
     {0.414811551570892333984375f, 0.4118405282497406005859375f,
      0.311616361141204833984375f, 0.3490603268146514892578125f,
      0.466821372509002685546875f, 0.724725782871246337890625f,
      0.643512785434722900390625f, 0.645373046398162841796875f},
     {-0.107286222279071807861328125f, 8.1574857234954833984375e-2f,
      0.14374710619449615478515625f, 0.1857140362262725830078125f,
      0.27297866344451904296875f, 0.45792138576507568359375f,
      0.434022605419158935546875f, 0.4602173864841461181640625f},
     {0.14468117058277130126953125f, 7.4258781969547271728515625e-2f,
      5.7528309524059295654296875e-2f, 7.9086907207965850830078125e-2f,
      0.1255206167697906494140625f, 0.2251968085765838623046875f,
      0.2262059152126312255859375f, 0.25213539600372314453125f},
     {-7.771457731723785400390625e-2f, -2.8602205566130578517913818359375e-4f,
      1.839097402989864349365234375e-2f, 2.815426886081695556640625e-2f,
      4.78953085839748382568359375e-2f, 9.103514254093170166015625e-2f,
      9.61324274539947509765625e-2f, 0.112529270350933074951171875f},
     {5.83770610392093658447265625e-2f, 1.1139486916363239288330078125e-2f,
      5.6040822528302669525146484375e-3f, 8.868449367582798004150390625e-3f,
      1.6012854874134063720703125e-2f, 3.2552398741245269775390625e-2f,
      3.65786515176296234130859375e-2f, 4.38434146344661712646484375e-2f},
     {-3.62879596650600433349609375e-2f, -2.6945560239255428314208984375e-3f,
      1.21240876615047454833984375e-3f, 2.1742093376815319061279296875e-3f,
      4.1658612899482250213623046875e-3f, 8.253994397819042205810546875e-3f,
      8.916087448596954345703125e-3f, 1.23327337205410003662109375e-2f},
     {2.607872150838375091552734375e-2f, 1.7297803424298763275146484375e-3f,
      4.910356365144252777099609375e-4f, 8.44494556076824665069580078125e-4f,
      1.688699820078909397125244140625e-3f, 4.203550517559051513671875e-3f,
      5.65646030008792877197265625e-3f, 6.5294974483549594879150390625e-3f},
     {-2.3696266114711761474609375e-2f, -4.3228213326074182987213134765625e-4f,
      -2.6967381927534006536006927490234375e-5f,
      -3.26798253809101879596710205078125e-5f,
      -6.59999568597413599491119384765625e-5f,
      -3.8089256850071251392364501953125e-4f,
      -7.580748642794787883758544921875e-4f,
      -5.910019390285015106201171875e-4f},
     {1.389797031879425048828125e-2f, 8.50970754981972277164459228515625e-5f,
      4.45256082457490265369415283203125e-5f,
      8.58642742969095706939697265625e-5f, 1.8849945627152919769287109375e-4f,
      4.9919006414711475372314453125e-4f, 7.0742773823440074920654296875e-4f,
      9.046091581694781780242919921875e-4f}},
    {0, 0, 2, 4, 6, 8, 11, 14},
    // LOG[k][j], boundaries {8, 10, 12.5, 15.5, 19, 23.5, 29, 35, 42}.
    {{0.46913301944732666015625f, 0.1353865563869476318359375f,
      0.3432498872280120849609375f, 0.372536480426788330078125f,
      -0.421611487865447998046875f, -0.4343493878841400146484375f,
      -0.3367363512516021728515625f, 0.18978671729564666748046875f},
     {6.1092294752597808837890625e-2f, 5.50236999988555908203125e-2f,
      4.576666653156280517578125e-2f, 2.4937808513641357421875e-2f,
      5.5705192498862743377685546875e-3f, 5.4050974547863006591796875e-2f,
      2.242471463978290557861328125e-2f, 3.54417376220226287841796875e-2f},
     {7.5861476361751556396484375e-2f, 6.13543279469013214111328125e-2f,
      4.97283749282360076904296875e-2f, 4.06285561621189117431640625e-2f,
      3.31595726311206817626953125e-2f, 2.696311287581920623779296875e-2f,
      2.219356037676334381103515625e-2f, 1.849508099257946014404296875e-2f},
     {-2.65693105757236480712890625e-3f, -1.738452236168086528778076171875e-3f,
      -1.14227901212871074676513671875e-3f, -7.625748403370380401611328125e-4f,
      -5.080135888420045375823974609375e-4f,
      -3.3591219107620418071746826171875e-4f,
      -2.27590338909067213535308837890625e-4f,
      -1.5806112787686288356781005859375e-4f},
     {1.3945254613645374774932861328125e-4f,
      7.3826944571919739246368408203125e-5f,
      3.938104418921284377574920654296875e-5f,
      2.146573388017714023590087890625e-5f,
      1.1669295417959801852703094482421875e-5f,
      6.27921190243796445429325103759765625e-6f,
      3.500014599921996705234050750732421875e-6f,
      2.025466301347478292882442474365234375e-6f},
     {-8.762553989072330296039581298828125e-6f,
      -3.765896735785645432770252227783203125e-6f,
      -1.6248931160589563660323619842529296875e-6f,
      -7.2474455237170332111418247222900390625e-7f,
      -3.2181787901208736002445220947265625e-7f,
      -1.40416346994243212975561618804931640625e-7f,
      -6.460328449975349940359592437744140625e-8f,
      -3.104248236240891856141388416290283203125e-8f},
     {6.1808231066606822423636913299560546875e-7f,
      2.20744340140299755148589611053466796875e-7f,
      6.533614538284382433630526065826416015625e-8f,
      2.7075639508211679640226066112518310546875e-8f,
      1.0260730931577199953608214855194091796875e-8f,
      3.3273821475887643828173168003559112548828125e-9f,
      1.3648648877762070696917362511157989501953125e-9f,
      5.63220414750986719809588976204395294189453125e-10f},
     {-5.3035616787155959173105657100677490234375e-8f,
      -1.161721296938367231632582843303680419921875e-8f,
      -3.820982641400405555032193660736083984375e-9f,
      -1.10749998061265841897693462669849395751953125e-9f,
      -3.209912613488796750971232540905475616455078125e-10f,
      -1.14919573857008572304039262235164642333984375e-10f,
      -2.94457062899322608018337632529437541961669921875e-11f,
      -1.49501834523224630402182810939848423004150390625e-11f}},
    {9.0f, 11.25f, 14.0f, 17.25f, 21.25f, 26.25f, 32.0f, 38.5f},
    {3.1875f, 3.5f, 3.8125f, 4.125f, 4.4375f, 4.6875f, 5.0f, 5.25f},
    {18, 26, 36, 49, 67, 90, 118, 151},
    {1.0f, -1.64493405818939208984375f, 0.811741888523101806640625f,
     -0.1907398700714111328125f, 2.602018602192401885986328125e-2f,
     -1.638534362427890300750732421875e-3f,
     -1.814707764424383640289306640625e-3f, 2.1493420936167240142822265625e-3f},
    {1.0f, 0.693147182464599609375f, 0.2402265071868896484375f,
     5.55040575563907623291015625e-2f, 9.618078358471393585205078125e-3f,
     1.333727850578725337982177734375e-3f,
     1.5455947141163051128387451171875e-4f,
     1.447528120479546487331390380859375e-5f}};

RIPPLE_STATIC_ASSERT(sizeof(TGAMMAF_COEFFS) == 800,
                     "tgammaf coefficient tables must occupy 800 bytes");

// Select one of eight words from a 32-byte coefficient column. Column is
// uniform; the Horner loops unroll so the load and vlut selector are constant.
RIPPLE_INTRIN_INLINE HVX_Vector __ripple_gamma_lookup(ripple_block_t BS,
                                                      const void *tables,
                                                      int interval,
                                                      unsigned int column) {
  HVX_Vector table;
  __builtin_memcpy(&table, (const unsigned char *)tables + (column / 4) * 128,
                   sizeof(table));
  // Prepare the natural byte order for the four vlut32 banks.
  HVX_VectorPair tmp = Q6_W_vshuff_VVR(table, table, 64);
  table = Q6_V_lo_W(Q6_W_vshuff_VVR(Q6_V_hi_W(tmp), Q6_V_lo_W(tmp), 127));
  unsigned int base = 4U * (unsigned int)interval + 32U * (column & 3U);
  unsigned int packed =
      base | ((base + 1U) << 8) | ((base + 2U) << 16) | ((base + 3U) << 24);
  HVX_Vector indices = _RIPPLE_TO_VEC(32, unsigned int, BS, packed);
  switch (column & 3U) {
  case 0:
    return Q6_Vb_vlut32_VbVbI(indices, table, 0);
  case 1:
    return Q6_Vb_vlut32_VbVbI(indices, table, 1);
  case 2:
    return Q6_Vb_vlut32_VbVbI(indices, table, 2);
  default:
    return Q6_Vb_vlut32_VbVbI(indices, table, 3);
  }
}

RIPPLE_INTRIN_INLINE float __ripple_gamma_lookup_float(ripple_block_t BS,
                                                       const void *tables,
                                                       int interval,
                                                       unsigned int column) {
  return _VEC_TO_RIPPLE(
      32, float, BS,
      (f32t32)__ripple_gamma_lookup(BS, tables, interval, column));
}

// Truncate only bounded, finite values; exceptional lanes are masked first.
RIPPLE_INTRIN_INLINE int __ripple_gamma_to_int(ripple_block_t BS, float x) {
  return _VEC_TO_RIPPLE(
      32, int, BS,
      _ripple_internal_w_from_sf(_RIPPLE_TO_VEC(32, float, BS, x)));
}

// Per-lane nearest integer, with ties to even, for bounded finite arguments.
RIPPLE_INTRIN_INLINE int __ripple_gamma_nearestint(ripple_block_t BS, float x) {
  int integral = __ripple_gamma_to_int(BS, x);
  float fraction = x - integral;
  float abs_fraction = fraction < 0.0f ? -fraction : fraction;
  // Use lane-wise masks: short-circuit conditions can become uniform branch
  // reductions when Ripple specializes this helper for positive arguments.
  int increment =
      (abs_fraction > 0.5f) | ((abs_fraction == 0.5f) & (integral & 1));
  return integral + (increment ? (x < 0.0f ? -1 : 1) : 0);
}

// Returns x * 2^exp for finite, normal x. Keep the sign and round subnormal
// results to nearest even. Updating the exponent supports exp >= 128 without
// forming an overflowing float power of two.
RIPPLE_INTRIN_INLINE float __ripple_gamma_scalbnf(float x, int exp) {
  unsigned int bits = __builtin_bit_cast(unsigned int, x);
  unsigned int sign = bits & 0x80000000U;
  unsigned int mantissa = bits & 0x7fffffU;
  int new_exp = (int)((bits >> 23) & 0xffU) - 127 + exp;
  unsigned int result_bits;
  if (new_exp > 127) {
    // overflow -> inf.
    result_bits = 0x7f800000U;
  } else if (new_exp < -126) {
    // Clamp the shift before evaluation, including inactive SIMD lanes.
    int shift = -126 - new_exp;
    int safe_shift = shift < 1 ? 1 : (shift <= 24 ? shift : 24);
    unsigned int significand = mantissa | 0x800000U;
    unsigned int halfway = 1U << (safe_shift - 1);
    unsigned int truncated = significand >> safe_shift;
    unsigned int rounded =
        (significand + halfway - 1U + (truncated & 1U)) >> safe_shift;
    result_bits = shift <= 24 ? rounded : 0U;
  } else {
    result_bits = ((unsigned int)(new_exp + 127) << 23) | mantissa;
  }
  result_bits |= sign;
  return __builtin_bit_cast(float, result_bits);
}

RIPPLE_INTRIN_INLINE float
__ripple_gamma_divf(ripple_block_t BS, float numerator, float denominator) {
  return _VEC_TO_RIPPLE(
      32, float, BS,
      (f32t32)ripple_fp32_div_hvx(_RIPPLE_TO_VEC(32, float, BS, numerator),
                                  _RIPPLE_TO_VEC(32, float, BS, denominator)));
}

// Normalize tiny inputs before division so the quotient stays normal and
// finite. Scaling the reciprocal afterward handles subnormal inputs and
// overflow to signed infinity, including values next to the overflow edge.
RIPPLE_INTRIN_INLINE float __ripple_gamma_tiny_recipf(ripple_block_t BS,
                                                      unsigned int bits) {
  unsigned int abs_bits = bits & 0x7fffffffU;
  unsigned int safe_bits =
      ((abs_bits != 0) & (abs_bits < 0x33000000U)) ? abs_bits : 0x3f800000U;
  int biased_exp = (int)(safe_bits >> 23);
  unsigned int mantissa = safe_bits & 0x7fffffU;
  int exp = 127 - biased_exp;
  if (biased_exp == 0) {
    // Give inactive lanes a nonzero significand before clz and shifting.
    unsigned int significand = biased_exp == 0 ? mantissa : 1U;
    int shift = __builtin_clz(significand) - 8;
    mantissa = (significand << shift) & 0x7fffffU;
    exp = 126 + shift;
  }
  unsigned int norm_bits = (bits & 0x80000000U) | 0x3f800000U | mantissa;
  float norm = __builtin_bit_cast(float, norm_bits);
  return __ripple_gamma_scalbnf(__ripple_gamma_divf(BS, 1.0f, norm), exp);
}

// All polynomials use separate FP32 multiply/add Horner steps, without FMA.
RIPPLE_INTRIN_INLINE float __ripple_gamma_horner7(const float *c, float u) {
  float p = c[7];
#pragma unroll
  for (int k = 6; k >= 0; --k) {
    p = p * u;
    p = p + c[k];
  }
  return p;
}

RIPPLE_INTRIN_INLINE float __ripple_gamma_core(ripple_block_t BS, float a,
                                               int *exp) {
  int j = __ripple_gamma_to_int(BS, a);
  float origin = j == 0 ? 0.5f : (float)j;
  float u = a - origin;
  float m = __ripple_gamma_lookup_float(BS, &TGAMMAF_COEFFS, j, 10);
#pragma unroll
  for (int k = 9; k >= 0; --k) {
    m = m * u;
    m = m + __ripple_gamma_lookup_float(BS, &TGAMMAF_COEFFS, j, k);
  }
  *exp = _VEC_TO_RIPPLE(
      32, int, BS, (i32t32)__ripple_gamma_lookup(BS, &TGAMMAF_COEFFS, j, 11));
  return m;
}

RIPPLE_INTRIN_INLINE float __ripple_gamma_large_core(ripple_block_t BS, float a,
                                                     int *exp) {
  int j = (a >= 10.0f) + (a >= 12.5f) + (a >= 15.5f) + (a >= 19.0f) +
          (a >= 23.5f) + (a >= 29.0f) + (a >= 35.0f);
  float center = __ripple_gamma_lookup_float(BS, &TGAMMAF_COEFFS, j, 20);
  float slope = __ripple_gamma_lookup_float(BS, &TGAMMAF_COEFFS, j, 21);
  int E = _VEC_TO_RIPPLE(
      32, int, BS, (i32t32)__ripple_gamma_lookup(BS, &TGAMMAF_COEFFS, j, 22));
  float u = a - center;
  float R = __ripple_gamma_lookup_float(BS, &TGAMMAF_COEFFS, j, 19);
#pragma unroll
  for (int k = 6; k >= 0; --k) {
    R = R * u;
    R = R + __ripple_gamma_lookup_float(BS, &TGAMMAF_COEFFS, j, 12 + k);
  }

  // Reduce the linear term onto a dyadic grid. K has <=7 significant bits;
  // uh is a multiple of 1/16, and ul has <=15 significant bits for a >= 8.
  // Thus K*uh and K*ul are exact, as are base and base-carry. Only the small
  // residual sums and polynomials round; never add the large scale to v.
  float uh = (float)__ripple_gamma_nearestint(BS, 16.0f * u) * 0.0625f;
  float ul = u - uh;
  float T = slope * uh;
  int ei = __ripple_gamma_nearestint(BS, T);
  float base = T - ei;
  float low = slope * ul;
  low = low + R;
  int carry = __ripple_gamma_nearestint(BS, base + low);
  float v = base - carry;
  v = v + low;
  *exp = E + ei + carry;
  return __ripple_gamma_horner7(TGAMMAF_COEFFS.exp, v);
}

RIPPLE_CANDIDATE_INLINE f32t32 ripple_ew_pure_tgammaf(f32t32 vx) {
  // High-level overview.
  // 1. Work with H(a) = Gamma(1+a), a = abs(x), and keep H = m * 2^e.
  //    Classify exceptional lanes first and give inactive work safe a = 1.
  // 2. For a < 8, use eight degree-10 pieces directly, without recurrence
  //    products. Piece 0 is centered at 0.5; the others use u in [0, 1].
  // 3. For 8 <= a < 42, fit eight small log2 residuals instead of rounding
  //    the full logarithm. Split the linear term on a dyadic grid, evaluate
  //    2^v, and accumulate the large scale as an integer exponent.
  // 4. For positive x, Gamma(x) = H(a)/a, so scale m/a by 2^e.
  // 5. For negative nonpoles, N = nearestint(a), h = a-N is signed and
  //    exact. Reflection gives (-1)^(N+1)/(h*SINC(h*h)*m), scaled by 2^-e.
  //    H cancels the extra factor a; no unscaled Gamma or sin(pi*a) is formed.
  ripple_block_t BS = ripple_set_block_shape(0, 32);
  float x = _VEC_TO_RIPPLE(32, float, BS, vx);
  unsigned int bits = __builtin_bit_cast(unsigned int, x);
  unsigned int abs_bits = bits & 0x7fffffffU;
  int is_neg = (bits >> 31) != 0;
  float abs_x = __builtin_bit_cast(float, abs_bits);

  // Clamp BEFORE integer conversion. All binary32 values at or above 2^23
  // are integral, and floor/parity below that limit are exact.
  float pole_a = abs_x < 0x1p23f ? abs_x : 0x1p23f;
  int floor_a = __ripple_gamma_to_int(BS, pole_a);
  int is_pole = is_neg & (pole_a == (float)floor_a);
  int active =
      (abs_x >= 0x1p-25f) & !is_pole & (is_neg ? abs_x < 42.0f : abs_x < 36.0f);
  float a = active ? abs_x : 1.0f;

  // Both fixed-degree cores may run in every lane. Their safe inputs keep
  // indices in [0, 7]; selects choose the appropriate mantissa and exponent.
  int small_exp, large_exp;
  float small_m = __ripple_gamma_core(BS, a < 8.0f ? a : 1.0f, &small_exp);
  float large_m =
      __ripple_gamma_large_core(BS, a >= 8.0f ? a : 8.0f, &large_exp);
  float m = a < 8.0f ? small_m : large_m;
  int e = a < 8.0f ? small_exp : large_exp;

  // Feed inactive reflection lanes 0.5, so h is nonzero. Near a pole h is
  // exact, including its sign, and SINC(0) is exactly 1.
  int reflect = active & is_neg;
  float reflection_a = reflect ? a : 0.5f;
  int N = __ripple_gamma_nearestint(BS, reflection_a);
  float h = reflection_a - N;
  float t = h * h;
  float S = __ripple_gamma_horner7(TGAMMAF_COEFFS.sinc, t);
  float d = h * S;
  d = d * m;
  float numerator = reflect ? ((N & 1) != 0 ? 1.0f : -1.0f) : m;
  float denominator = reflect ? d : a;
  float q = __ripple_gamma_divf(BS, numerator, denominator);
  float y = __ripple_gamma_scalbnf(q, reflect ? -e : e);

  // Apply special-value selections to the ORIGINAL input. Tiny magnitudes
  // use 1/x; the EulerGamma correction is below the output error budget.
  float tiny_y = __ripple_gamma_tiny_recipf(BS, bits);
  unsigned int result_bits = __builtin_bit_cast(unsigned int, y);
  unsigned int tiny_bits = __builtin_bit_cast(unsigned int, tiny_y);
  result_bits = abs_bits < 0x33000000U ? tiny_bits : result_bits;
  result_bits = (!is_neg & (abs_x >= 36.0f)) ? 0x7f800000U : result_bits;
  // Nonpoles here are >=2^-18 from an integer and round to signed zero:
  // negative for even floor(a), positive for odd floor(a).
  unsigned int zero_bits = (floor_a & 1) != 0 ? 0U : 0x80000000U;
  result_bits = (is_neg & (abs_x >= 42.0f)) ? zero_bits : result_bits;
  result_bits = is_pole ? 0x7fc00000U : result_bits;
  unsigned int infinity_bits = (bits & 0x80000000U) | 0x7f800000U;
  result_bits = abs_bits == 0 ? infinity_bits : result_bits;
  unsigned int nonfinite_bits = is_neg ? 0x7fc00000U : 0x7f800000U;
  result_bits = abs_bits == 0x7f800000U ? nonfinite_bits : result_bits;
  result_bits = abs_bits > 0x7f800000U ? bits : result_bits;
  y = __builtin_bit_cast(float, result_bits);
  return _RIPPLE_TO_VEC(32, float, BS, y);
}

// Coefficients computed using Sollya.
// Run the Sollya script below with `sollya --nocolor lgammaf.sollya`.
// The compact reference is shared with tgammaf; local series helpers
// regularize only zero-factored fitting targets.
// Only the degree-6/7 fits, fixed root factors and constants run on the device.
// Target <=6 ULP with ordinary round-to-nearest FP32 and gradual underflow.
// Host validation: 105,531,843 evaluations, maximum 3.734227 ULP, with MPFR
// confirmation of the worst inputs. Both signs were swept exhaustively for
// 0.5 <= abs(x) <= 32; other finite ranges were sampled. This is not a
// full-domain/device error proof.
// clang-format off
// -------------------- lgammaf.sollya ----------------------------
// prec=256!;
// bernoulli=[|1/6,-1/30,1/42,-1/30,5/66,-691/2730,7/6,-3617/510,43867/798,-174611/330,854513/138,-236364091/2730|];
// z=x+32;
// lg=(z-1/2)*log(z)-z+log(2*pi)/2;
// for k from 1 to 12 do {lg=lg+bernoulli[k-1]/((2*k)*(2*k-1)*z^(2*k-1));};
// for k from 0 to 31 do {lg=lg-log(x+k);};
// // Fixed zero locations; 30 decimal digits suffice for the FP32 root splits.
// rootsL=[|2.45702473822080062303945414765,3.14358088834998005869435878182,
// 4.03936183974053687423457709638,5.00821816832259352155236813739,
// 6.00138529445315509726198165374,7.00019833340732475160698104644,
// 8.00002480027068195969771010379,9.00000275571482265034636076739|];
// rootsR=[|2.74768264672741260139148848269,3.95529428485859792853279728325,
// 4.99154464056004772234526012281,5.99860748008087562944240791137,
// 6.99980150789063769789209741187,7.99997519709582066415433614717,
// 8.99999724425097746819435742391,9.99999972442662916646835214442|];
// overflow_input=0x1.895f1cp+121;
//
// // These series ONLY regularize the zero-factored fitting targets.
// // They expand the same compact shifted-Stirling lg reference above.
// // No symbolic high-order differentiation or external reference file.
// procedure round_poly(p,n) {
//   var i,q;q=0;
//   for i from 0 to n do {q=q+round(coeff(p,i),256,RN)*x^i;};
//   return q;
// };
// procedure log_series(c,s,n) {
//   var i,p,v;
//   p=round(log(c),256,RN);v=s/c;
//   for i from 1 to n do {
//     if i>1 then {v=-v*(i-1)*s/(i*c);};
//     v=round(v,256,RN);p=p+v*x^i;
//   };
//   return p;
// };
// procedure inverse_series(c,s,m,n) {
//   var i,p,v;
//   v=round(c^(-m),256,RN);p=v;
//   for i from 1 to n do {
//     v=round(-v*(m+i-1)*s/(i*c),256,RN);p=p+v*x^i;
//   };
//   return p;
// };
// procedure lg_series(c,s,n) {
//   var z,p,k;
//   z=c+32;
//   p=round_poly((z-1/2+s*x)*log_series(z,s,n)-(z+s*x)+log(2*pi)/2,n);
//   for k from 1 to 12 do {
//     p=round_poly(p+bernoulli[k-1]/((2*k)*(2*k-1))*inverse_series(z,s,2*k-1,n),n);
//   };
//   for k from 0 to 31 do {p=round_poly(p-log_series(c+k,s,n),n);};
//   return round_poly(p,n);
// };
// procedure negative_series(c,s,n) {
//   var m,p,k;
//   m=floor(c)+1;
//   // Gamma(m-a)=Gamma(-a)*product(k-a), k=0,...,m-1.
//   p=lg_series(m-c,-s,n);
//   for k from 0 to m-1 do {p=round_poly(p-log_series(c-k,s,n),n);};
//   return round_poly(p,n);
// };
// procedure factor_zero(p) {
//   var k,q;q=0;
//   // Drop the tiny reference residual at the known zero, then divide by x.
//   for k from 1 to degree(p) do {q=q+coeff(p,k)*x^(k-1);};
//   return q;
// };
// procedure divide_root(p,r) {
//   var n,k,q,v;
//   n=degree(p);v=coeff(p,n);q=v*x^(n-1);
//   for k from n-1 to 1 by -1 do {
//     v=round(coeff(p,k)+r*v,256,RN);q=q+v*x^(k-1);
//   };
//   return q;
// };
// procedure sinc_log_series(n) {
//   var k,s,v,w,p,power;
//   s=1;v=1;
//   for k from 1 to 15 do {v=-v*pi^2/((2*k)*(2*k+1));s=s+v*x^k;};
//   w=round_poly(s-1,n);p=0;power=1;
//   for k from 1 to n do {
//     power=round_poly(power*w,n);p=round_poly(p+(-1)^(k+1)*power/k,n);
//   };
//   return factor_zero(round_poly(p/log(2),n));
// };
//
// ln2hi=round(log(2),16,RN);ln2lo=round(log(2)-ln2hi,SG,RN);
// print("CONST LN2HI",ln2hi);print("CONST LN2LO",ln2lo);
// print("CONST LN2",round(log(2),SG,RN));print("CONST STC",round(log(2*pi)/2-1/2,SG,RN));
// print("CONST OVERFLOW",overflow_input);
//
// // Positive roots: factor x-1 or x-2 before fitting.
// for root from 1 to 2 do {
//   q=factor_zero(lg_series(root,1,80));
//   for j from 0 to 3 do {
//     c=-3/8+j/4;f=substitute(q,x+c);i=[-1/8;1/8];
//     p=fpminimax(f,6,[|SG...|],i,relative);
//     print("PROOTERROR",root,j,dirtyinfnorm(p/f-1,i));
//     for k from 0 to 6 do {print("PROOT",4*(root-1)+j,k,coeff(p,k));};
//   };
// };
//
// b=[|2.5,3,3.5,4,4.75,5.5,6.5,7.25,8|];
// for j from 0 to 7 do {
//   c=(b[j]+b[j+1])/2;i=[b[j]-c;b[j+1]-c];f=substitute(lg,x+c);
//   p=fpminimax(f,6,[|SG...|],i,relative);
//   print("POSCENTER",j,c);print("POSERROR",j,dirtyinfnorm(p/f-1,i));
//   for k from 0 to 6 do {print("POS",j,k,coeff(p,k));};
// };
//
// for j from 0 to 7 do {
//   c=1+(2*j+1)/16;i=[-1/16;1/16];f=log(x+c)/log(2);
//   p=fpminimax(f,6,[|SG...|],i,absolute);
//   print("LOGERROR",j,dirtyinfnorm(p-f,i));
//   for k from 0 to 6 do {print("LOG",j,k,coeff(p,k));};
// };
//
// b=[|0.5,1,2,3,5,8,12,20,32|];
// for j from 0 to 7 do {
//   c=(b[j]+b[j+1])/2;e=nearestint(substitute(lg,c+1)/log(2));
//   slope=nearestint(16*log(c)/log(2))/16;i=[b[j]-c;b[j+1]-c];
//   f=substitute(lg,x+c+1)/log(2)-e-slope*x;
//   p=fpminimax(f,7,[|SG...|],i,absolute);
//   print("HCENTER",j,c);print("HE",j,e);print("HSLOPE",j,slope);
//   print("HERROR",j,dirtyinfnorm(p-f,i));
//   for k from 0 to 7 do {print("H",j,k,coeff(p,k));};
// };
//
// q=sinc_log_series(30);
// p=fpminimax(q,5,[|SG...|],[0;1/4],relative);
// print("SERROR",dirtyinfnorm(p/q-1,[0;1/4]));
// for k from 0 to 5 do {print("S",k,coeff(p,k));};
// p=roundcoefficients(x/12-x^3/360+x^5/1260,[|SG...|]);
// for k from 0 to 5 do {print("CORR",k,coeff(p,k));};
//
// // Root constants and normalized root patches.
// for side from 0 to 1 do {
//   for j from 0 to 7 do {
//     r=rootsL[j];delta=r-(j+2);
//     if side==1 then {r=rootsR[j];delta=j+3-r;};
//     hi=round(r,SG,RN);lo=round(r-hi,SG,RN);d=round(delta,SG,RN);
//     print("RHI",side,j,hi);print("RLO",side,j,lo);print("RD",side,j,d);
//     q=factor_zero(negative_series(r,d,100));
//     for piece from 0 to 3 do {
//       c=-3/8+piece/4;i=[-1/8;1/8];f=substitute(q,x+c);
//       p=fpminimax(f,6,[|SG...|],i,relative);
//       print("RERROR",side,j,piece,dirtyinfnorm(p/f-1,i));
//       for k from 0 to 6 do {print("R",side,piece,j,k,coeff(p,k));};
//     };
//   };
// };
//
// // Joint factor for both zeros in (-3,-2), on 2.25<=a<=2.875.
// c=2.5625;qq=negative_series(c,1,240);
// qq=divide_root(divide_root(qq,rootsL[0]-c),rootsR[0]-c);
// for j from 0 to 7 do {
//   cc=2.25+(2*j+1)*(5/128);i=[-5/128;5/128];f=substitute(qq,x+cc-c);
//   p=fpminimax(f,6,[|SG...|],i,relative);
//   print("JCENTER",j,cc);print("JERROR",j,dirtyinfnorm(p/f-1,i));
//   for k from 0 to 6 do {print("J",j,k,coeff(p,k));};
// };
// print("Use ordinary FP32 Horner with separate multiply/add; no FMA.");
// print("Use the zero factors, integer-log reflection and Stirling form above.");
// print("Validate all kernels together on the target device; fits alone are not a ULP proof.");
// quit;
// ----------------------------------------------------------------
// clang-format on

// Transpose each bank: eight coefficients occupy one 32-byte column.
// Four columns share an aligned HVX load. The last column read by vlut is
// joint_center (102); s (103) completes that load. corr/constants are scalar
// polynomial constants, so the 3392-byte object needs no extra load padding.
static const struct {
  float proot[7][8];
  float pos[7][8];
  float pos_center[8];
  float log[7][8];
  float h[8][8];
  float h_center[8];
  float h_slope[8];
  int h_exp[8];
  float root_meta[3][2][8];
  float root[2][4][7][8];
  float joint[7][8];
  float joint_center[8];
  float s[8];
  float corr[8];
  float constants[8];
} LGAMMAF_COEFFS __attribute__((aligned(128))) = {
    {{-0.96221196651458740234375f, -0.686869680881500244140625f,
      -0.4801854789257049560546875f, -0.3140140473842620849609375f,
      0.29113101959228515625f, 0.3813814818859100341796875f,
      0.4620788097381591796875f, 0.535195887088775634765625f},
     {1.3079929351806640625f, 0.93717944622039794921875f,
      0.733542501926422119140625f, 0.60448443889617919921875f,
      0.383572757244110107421875f, 0.3403312861919403076171875f,
      0.3065392971038818359375f, 0.2793185412883758544921875f},
     {-1.046947002410888671875f, -0.525517642498016357421875f,
      -0.3158030211925506591796875f, -0.21107375621795654296875f,
      -9.87149775028228759765625e-2f, -7.582302391529083251953125e-2f,
      -6.0273237526416778564453125e-2f, -4.9191176891326904296875e-2f},
     {1.148981571197509765625f, 0.40762436389923095703125f,
      0.1886521279811859130859375f, 0.102325804531574249267578125f,
      3.7459790706634521484375e-2f, 2.4778306484222412109375e-2f,
      1.72990299761295318603515625e-2f, 1.2586654163897037506103515625e-2f},
     {-1.4170773029327392578125f, -0.359523832798004150390625f,
      -0.12855379283428192138671875f, -5.6076608598232269287109375e-2f,
      -1.69349573552608489990234375e-2f, -9.592584334313869476318359375e-3f,
      -5.9875505976378917694091796875e-3f, -4.25301492214202880859375e-3f},
     {1.95919525623321533203125f, 0.3439247906208038330078125f,
      9.4544731080532073974609375e-2f, 3.35823409259319305419921875e-2f,
      8.0594606697559356689453125e-3f, 3.9157490245997905731201171875e-3f,
      2.0585395395755767822265625e-3f, 1.30379130132496356964111328125e-3f},
     {-2.7169363498687744140625f, -0.278721392154693603515625f,
      -5.716507136821746826171875e-2f, -3.82645614445209503173828125e-2f,
      4.3480475433170795440673828125e-3f, 1.193611999042332172393798828125e-3f,
      4.999174736440181732177734375e-3f, 1.695519126951694488525390625e-2f}},
    {{0.475214660167694091796875f, 0.935801923274993896484375f,
      1.48681557178497314453125f, 2.2820911407470703125f,
      3.368031978607177734375f, 4.78749179840087890625f,
      6.346360683441162109375f, 7.778816699981689453125f},
     {0.818901002407073974609375f, 1.0169909000396728515625f,
      1.18253743648529052734375f, 1.35728931427001953125f,
      1.53340876102447509765625f, 1.7061176300048828125f, 1.853404998779296875f,
      1.9644277095794677734375f},
     {0.21878640353679656982421875f, 0.179900109767913818359375f,
      0.15267087519168853759765625f, 0.1283366680145263671875f,
      0.107692427933216094970703125f, 9.0659685432910919189453125e-2f,
      7.8260131180286407470703125e-2f, 7.005293667316436767578125e-2f},
     {-3.145097196102142333984375e-2f, -2.135882712900638580322265625e-2f,
      -1.5426813624799251556396484375e-2f, -1.0922332294285297393798828125e-2f,
      -7.704171352088451385498046875e-3f, -5.4644360207021236419677734375e-3f,
      -4.076565615832805633544921875e-3f, -3.2674991525709629058837890625e-3f},
     {6.6692023538053035736083984375e-3f, 3.73790389858186244964599609375e-3f,
      2.2892164997756481170654296875e-3f, 1.321341725997626781463623046875e-3f,
      8.39383923448622226715087890625e-4f, 5.072216154076159000396728515625e-4f,
      4.848447279073297977447509765625e-4f,
      3.4295677323825657367706298828125e-4f},
     {-1.714638783596456050872802734375e-3f, -8.01407732069492340087890625e-4f,
      -3.89781896956264972686767578125e-4f, -2.069002948701381683349609375e-4f,
      -9.90123371593654155731201171875e-5f,
      -5.490805415320210158824920654296875e-5f,
      -2.7413419957156293094158172607421875e-5f,
      -1.6962401787168346345424652099609375e-5f},
     {6.717887590639293193817138671875e-4f,
      4.5481181587092578411102294921875e-4f,
      3.8268163916654884815216064453125e-4f,
      3.0231141136027872562408447265625e-4f,
      -4.840390829485841095447540283203125e-5f,
      -2.659787060110829770565032958984375e-5f,
      -6.7466101609170436859130859375e-4f,
      -4.6403260785154998302459716796875e-4f}},
    {2.75f, 3.25f, 3.75f, 4.375f, 5.125f, 6.0f, 6.875f, 7.625f},
    {{8.7462842464447021484375e-2f, 0.2479275166988372802734375f,
      0.39231741428375244140625f, 0.523561954498291015625f,
      0.64385616779327392578125f, 0.754887521266937255859375f,
      0.8579809665679931640625f, 0.95419633388519287109375f},
     {1.35783064365386962890625f, 1.21490108966827392578125f,
      1.0991961956024169921875f, 1.003613948822021484375f,
      0.9233248233795166015625f, 0.854930400848388671875f,
      0.795969665050506591796875f, 0.744616806507110595703125f},
     {-0.6389815807342529296875f, -0.5115439891815185546875f,
      -0.4187240302562713623046875f, -0.349079906940460205078125f,
      -0.295418918132781982421875f, -0.2533518373966217041015625f,
      -0.2195193469524383544921875f, -0.19220729172229766845703125f},
     {0.40091311931610107421875f, 0.287176191806793212890625f,
      0.21271513402462005615234375f, 0.16188748180866241455078125f,
      0.1260668337345123291015625f, 0.100068993866443634033203125f,
      8.0774627625942230224609375e-2f, 6.611008942127227783203125e-2f},
     {-0.28175175189971923828125f, -0.1779457032680511474609375f,
      -0.13043935596942901611328125f, -8.6108617484569549560546875e-2f,
      -8.3566486835479736328125e-2f, -2.44428478181362152099609375e-2f,
      -6.33705556392669677734375e-2f, -9.588907123543322086334228515625e-4f},
     {0.21641694009304046630859375f, 0.1229474246501922607421875f,
      7.0361115038394927978515625e-2f, 4.8200130462646484375e-2f,
      3.061552532017230987548828125e-2f, 2.205319888889789581298828125e-2f,
      1.2869662605226039886474609375e-2f, 1.2258141301572322845458984375e-2f},
     {-0.35100185871124267578125f, -0.58820056915283203125f,
      1.25460052490234375f, 0.21316327154636383056640625f,
      3.356322765350341796875f, -2.94129085540771484375f,
      4.374714374542236328125f, -3.6083126068115234375f}},
    {{-0.121765077114105224609375f, 0.4107105731964111328125f,
      -0.267361342906951904296875f, -0.41503751277923583984375f,
      -0.13021008670330047607421875f, -0.20893888175487518310546875f,
      0.2501404285430908203125f, 0.381953299045562744140625f},
     {0.7945272922515869140625f, 0.451940596103668212890625f,
      0.2790186107158660888671875f, 0.17286850512027740478515625f,
      0.12107737362384796142578125f, 8.036179840564727783203125e-2f,
      4.46147918701171875e-2f, 4.0506042540073394775390625e-2f},
     {0.55118286609649658203125f, 0.3537184894084930419921875f,
      0.238302886486053466796875f, 0.15965099632740020751953125f,
      0.102875716984272003173828125f, 6.8648017942905426025390625e-2f,
      4.37047518789768218994140625e-2f, 2.721746452152729034423828125e-2f},
     {-0.13510771095752716064453125f, -5.67952506244182586669921875e-2f,
      -2.6017487049102783203125e-2f, -1.17315687239170074462890625e-2f,
      -4.8824078403413295745849609375e-3f, -2.17602937482297420501708984375e-3f,
      -8.823943207971751689910888671875e-4f,
      -3.422793815843760967254638671875e-4f},
     {4.8108629882335662841796875e-2f, 1.345212571322917938232421875e-2f,
      4.224668256938457489013671875e-3f, 1.287125982344150543212890625e-3f,
      3.46792279742658138275146484375e-4f,
      1.033555381582118570804595947265625e-4f,
      2.668807064765132963657379150390625e-5f,
      6.451111403293907642364501953125e-6f},
     {-1.9979797303676605224609375e-2f, -3.7680673412978649139404296875e-3f,
      -8.17948370240628719329833984375e-4f,
      -1.68768063304014503955841064453125e-4f,
      -2.95080608339048922061920166015625e-5f,
      -5.88633110965020023286342620849609375e-6f,
      -9.68125959843746386468410491943359375e-7f,
      -1.458521552422098466195166110992431640625e-7f},
     {9.238280355930328369140625e-3f, 1.21859158389270305633544921875e-3f,
      1.811246038414537906646728515625e-4f,
      2.593457247712649405002593994140625e-5f,
      2.931202516265329904854297637939453125e-6f,
      3.86611958447247161529958248138427734375e-7f,
      4.173084988678965601138770580291748046875e-8f,
      3.881213128664739997475408017635345458984375e-9f},
     {-4.686630330979824066162109375e-3f, -4.018315230496227741241455078125e-4f,
      -3.94381131627596914768218994140625e-5f,
      -4.12120289183803834021091461181640625e-6f,
      -3.0116729021756327711045742034912109375e-7f,
      -2.64942077166097078588791191577911376953125e-8f,
      -1.8448755856326215507579036056995391845703125e-9f,
      -1.06798909993432999954166007228195667266845703125e-10f}},
    {0.75f, 1.5f, 2.5f, 4.0f, 6.5f, 10.0f, 16.0f, 26.0f},
    {-0.4375f, 0.5625f, 1.3125f, 2.0f, 2.6875f, 3.3125f, 4.0f, 4.6875f},
    {0, 0, 2, 5, 11, 22, 44, 88},
    {{{2.4570248126983642578125f, 3.143580913543701171875f,
       4.0393619537353515625f, 5.008218288421630859375f,
       6.001385211944580078125f, 7.0001983642578125f, 8.0000247955322265625f,
       9.00000286102294921875f},
      {2.7476825714111328125f, 3.9552943706512451171875f,
       4.9915447235107421875f, 5.998607635498046875f, 6.9998016357421875f,
       7.9999752044677734375f, 8.99999713897705078125f, 10.0f}},
     {{-7.447756189549181726761162281036376953125e-8f,
       -2.519372088727322989143431186676025390625e-8f,
       -1.139948153650038875639438629150390625e-7f,
       -1.20099031164500047452747821807861328125e-7f,
       8.25085777478307136334478855133056640625e-8f,
       -3.0850486609779181890189647674560546875e-8f,
       4.738455405828290167846716940402984619140625e-9f,
       -1.0530812488696028594858944416046142578125e-7f},
      {7.53162794353556819260120391845703125e-8f,
       -8.57926494290950358845293521881103515625e-8f,
       -8.2950691648875363171100616455078125e-8f,
       -1.554171689122085808776319026947021484375e-7f,
       -1.278515497915577725507318973541259765625e-7f,
       -7.37195282596303513855673372745513916015625e-9f,
       1.05273926465088152326643466949462890625e-7f,
       -2.755733703452278859913349151611328125e-7f}},
     {{0.457024753093719482421875f, 0.1435808837413787841796875f,
       3.93618382513523101806640625e-2f, 8.218168281018733978271484375e-3f,
       1.385294483043253421783447265625e-3f,
       1.98333407752215862274169921875e-4f,
       2.4800270693958736956119537353515625e-5f,
       2.75571483143721707165241241455078125e-6f},
      {0.2523173391819000244140625f, 4.47057150304317474365234375e-2f,
       8.455359376966953277587890625e-3f, 1.392519916407763957977294921875e-3f,
       1.9849211093969643115997314453125e-4f,
       2.4802904590615071356296539306640625e-5f,
       2.755748937488533556461334228515625e-6f,
       2.755733703452278859913349151611328125e-7f}}},
    {{{{-1.11668121814727783203125f, -1.38274085521697998046875f,
        -1.3087596893310546875f, -1.2671935558319091796875f,
        -1.2559325695037841796875f, -1.253742694854736328125f,
        -1.25339615345001220703125f, -1.25334918498992919921875f},
       {1.331943511962890625f, 0.956294476985931396484375f,
        0.926802814006805419921875f, 0.92452514171600341796875f,
        0.924423277378082275390625f, 0.92442023754119873046875f,
        0.924420177936553955078125f, 0.924420177936553955078125f},
       {-0.847543239593505859375f, -0.947490394115447998046875f,
        -0.94824135303497314453125f, -0.948229312896728515625f,
        -0.948192059993743896484375f, -0.94821453094482421875f,
        -0.94819271564483642578125f, -0.94823944568634033203125f},
       {1.1691539287567138671875f, 1.111766815185546875f,
        1.11151444911956787109375f, 1.111524105072021484375f,
        1.1115148067474365234375f, 1.1115233898162841796875f,
        1.111522197723388671875f, 1.1115233898162841796875f},
       {-1.37670099735260009765625f, -1.40251576900482177734375f,
        -1.39825308322906494140625f, -1.40036356449127197265625f,
        -1.4051501750946044921875f, -1.40226709842681884765625f,
        -1.40506160259246826171875f, -1.3990738391876220703125f},
       {1.96570265293121337890625f, 1.95145428180694580078125f,
        1.95151960849761962890625f, 1.95102787017822265625f,
        1.95146119594573974609375f, 1.95106410980224609375f,
        1.951117992401123046875f, 1.951065540313720703125f},
       {-2.6174256801605224609375f, -2.6371347904205322265625f,
        -2.79359149932861328125f, -2.71614551544189453125f,
        -2.541035175323486328125f, -2.646390438079833984375f,
        -2.54411602020263671875f, -2.7632884979248046875f}},
      {{-0.822397768497467041015625f, -1.18963134288787841796875f,
        -1.1230719089508056640625f, -1.08207547664642333984375f,
        -1.07083988189697265625f, -1.06865084171295166015625f,
        -1.06830418109893798828125f, -1.06825733184814453125f},
       {1.06748473644256591796875f, 0.6291315555572509765625f,
        0.599233150482177734375f, 0.5969531536102294921875f,
        0.596851170063018798828125f, 0.596848189830780029296875f,
        0.59684813022613525390625f, 0.59684813022613525390625f},
       {-0.293149769306182861328125f, -0.4487609565258026123046875f,
        -0.44970977306365966796875f, -0.4496957957744598388671875f,
        -0.4497053921222686767578125f, -0.4496825039386749267578125f,
        -0.44973003864288330078125f, -0.449715077877044677734375f},
       {0.4790512025356292724609375f, 0.3831115067005157470703125f,
        0.38285028934478759765625f, 0.3828447163105010986328125f,
        0.3828517496585845947265625f, 0.3828532695770263671875f,
        0.382852494716644287109375f, 0.382853031158447265625f},
       {-0.293360888957977294921875f, -0.35210514068603515625f,
        -0.3473052084445953369140625f, -0.3497671186923980712890625f,
        -0.3485471308231353759765625f, -0.351475417613983154296875f,
        -0.345386087894439697265625f, -0.3473041951656341552734375f},
       {0.3759511411190032958984375f, 0.3401077091693878173828125f,
        0.33987295627593994140625f, 0.3400702178478240966796875f,
        0.3397502005100250244140625f, 0.3396789729595184326171875f,
        0.339714705944061279296875f, 0.3396902382373809814453125f},
       {-0.301639139652252197265625f, -0.199997246265411376953125f,
        -0.3762255609035491943359375f, -0.2861836254596710205078125f,
        -0.330760300159454345703125f, -0.2236080467700958251953125f,
        -0.4464156627655029296875f, -0.37620842456817626953125f}},
      {{-0.567206084728240966796875f, -1.05551207065582275390625f,
        -0.99648845195770263671875f, -0.956062376499176025390625f,
        -0.944852292537689208984375f, -0.9426639080047607421875f,
        -0.94231736660003662109375f, -0.9422705173492431640625f},
       {0.998279631137847900390625f, 0.4597961604595184326171875f,
        0.429391086101531982421875f, 0.4271081984043121337890625f,
        0.4270062148571014404296875f, 0.42700326442718505859375f,
        0.427003204822540283203125f, 0.427003204822540283203125f},
       {1.2645120732486248016357421875e-3f, -0.254397571086883544921875f,
        -0.255534827709197998046875f, -0.2555196583271026611328125f,
        -0.2555186450481414794921875f, -0.2555399239063262939453125f,
        -0.2555343806743621826171875f, -0.2555192410945892333984375f},
       {0.355318605899810791015625f, 0.1716463565826416015625f,
        0.17135398089885711669921875f, 0.17135362327098846435546875f,
        0.17135648429393768310546875f, 0.1713539659976959228515625f,
        0.17135338485240936279296875f, 0.17135362327098846435546875f},
       {1.2735567986965179443359375e-2f, -0.123528875410556793212890625f,
        -0.1211197674274444580078125f, -0.12385715544223785400390625f,
        -0.12399221956729888916015625f, -0.1212643086910247802734375f,
        -0.121975123882293701171875f, -0.12391279637813568115234375f},
       {0.19923432171344757080078125f, 9.2258132994174957275390625e-2f,
        9.2504970729351043701171875e-2f, 9.246216714382171630859375e-2f,
        9.233178198337554931640625e-2f, 9.244632720947265625e-2f,
        9.2472873628139495849609375e-2f, 9.246213734149932861328125e-2f},
       {-1.5403189696371555328369140625e-2f, -2.6126824319362640380859375e-2f,
        -0.115145884454250335693359375f, -1.502063684165477752685546875e-2f,
        -1.005350612103939056396484375e-2f, -0.109874732792377471923828125f,
        -8.384956419467926025390625e-2f, -1.29915289580821990966796875e-2f}},
      {{-0.311754882335662841796875f, -0.954184591770172119140625f,
        -0.902836740016937255859375f, -0.8629817962646484375f,
        -0.851797163486480712890625f, -0.849609553813934326171875f,
        -0.849263012409210205078125f, -0.849216163158416748046875f},
       {1.07043302059173583984375f, 0.3585767447948455810546875f,
        0.3275571763515472412109375f, 0.325270950794219970703125f,
        0.32516896724700927734375f, 0.3251659870147705078125f,
        0.325165927410125732421875f, 0.325165927410125732421875f},
       {0.3065937459468841552734375f, -0.16052441298961639404296875f,
        -0.1618756353855133056640625f, -0.1618602573871612548828125f,
        -0.16188132762908935546875f, -0.16188471019268035888671875f,
        -0.16188715398311614990234375f, -0.16187189519405364990234375f},
       {0.514057159423828125f, 9.004943072795867919921875e-2f,
        8.9732237160205841064453125e-2f, 8.972920477390289306640625e-2f,
        8.9729107916355133056640625e-2f, 8.9733742177486419677734375e-2f,
        8.9733250439167022705078125e-2f, 8.973334729671478271484375e-2f},
       {0.35477197170257568359375f, -5.27999512851238250732421875e-2f,
        -5.17750270664691925048828125e-2f, -5.46650551259517669677734375e-2f,
        -5.19707463681697845458984375e-2f, -5.15374131500720977783203125e-2f,
        -5.1224432885646820068359375e-2f, -5.31781502068042755126953125e-2f},
       {0.4602266252040863037109375f, 3.24924923479557037353515625e-2f,
        3.265623748302459716796875e-2f, 3.2734565436840057373046875e-2f,
        3.27393747866153717041015625e-2f, 3.252710402011871337890625e-2f,
        3.254960477352142333984375e-2f, 3.25451977550983428955078125e-2f},
       {0.4400279223918914794921875f, -1.871921122074127197265625e-2f,
        -5.73436133563518524169921875e-2f, 4.83670532703399658203125e-2f,
        -5.01841641962528228759765625e-2f, -6.60148561000823974609375e-2f,
        -7.7463805675506591796875e-2f, -6.001922301948070526123046875e-3f}}},
     {{{0.2894335091114044189453125f, 0.774583399295806884765625f,
        0.83452022075653076171875f, 0.84659481048583984375f,
        0.848809719085693359375f, 0.849156856536865234375f,
        0.84920370578765869140625f, 0.849209308624267578125f},
       {0.4444817602634429931640625f, 0.32825005054473876953125f,
        0.3252770602703094482421875f, 0.32516896724700927734375f,
        0.3251659870147705078125f, 0.325165927410125732421875f,
        0.325165927410125732421875f, 0.325165927410125732421875f},
       {0.1461768448352813720703125f, 0.161878168582916259765625f,
        0.161860167980194091796875f, 0.1618884503841400146484375f,
        0.161874830722808837890625f, 0.1618794500827789306640625f,
        0.16188323497772216796875f, 0.16187070310115814208984375f},
       {9.525136649608612060546875e-2f, 8.9732073247432708740234375e-2f,
        8.973230421543121337890625e-2f, 8.973298966884613037109375e-2f,
        8.973439037799835205078125e-2f, 8.97350013256072998046875e-2f,
        8.9729644358158111572265625e-2f, 8.9732803404331207275390625e-2f},
       {5.09405024349689483642578125e-2f, 5.10360859334468841552734375e-2f,
        5.467791855335235595703125e-2f, 5.10582737624645233154296875e-2f,
        5.28032518923282623291015625e-2f, 5.2212215960025787353515625e-2f,
        5.17240464687347412109375e-2f, 5.3330771625041961669921875e-2f},
       {3.30852307379245758056640625e-2f, 3.27053405344486236572265625e-2f,
        3.2592952251434326171875e-2f, 3.25614400207996368408203125e-2f,
        3.24975736439228057861328125e-2f, 3.246970474720001220703125e-2f,
        3.27141694724559783935546875e-2f, 3.25700677931308746337890625e-2f},
       {3.27010415494441986083984375e-2f, 8.437232673168182373046875e-2f,
        -4.885952174663543701171875e-2f, 8.3542883396148681640625e-2f,
        1.96993462741374969482421875e-2f, 4.13181483745574951171875e-2f,
        5.92049844563007354736328125e-2f,
        4.1510266601108014583587646484375e-4f}},
      {{0.4114163219928741455078125f, 0.868408143520355224609375f,
        0.927602291107177734375f, 0.93964993953704833984375f,
        0.941864073276519775390625f, 0.942211210727691650390625f,
        0.942258059978485107421875f, 0.942263662815093994140625f},
       {0.539418518543243408203125f, 0.430082499980926513671875f,
        0.427114307880401611328125f, 0.427006244659423828125f,
        0.42700326442718505859375f, 0.427003204822540283203125f,
        0.4270031750202178955078125f, 0.427003204822540283203125f},
       {0.24347986280918121337890625f, 0.255536377429962158203125f,
        0.2555406987667083740234375f, 0.25552785396575927734375f,
        0.255530536174774169921875f, 0.255528032779693603515625f,
        0.2555277347564697265625f, 0.2555176317691802978515625f},
       {0.17564268410205841064453125f, 0.17135609686374664306640625f,
        0.17135711014270782470703125f, 0.17135298252105712890625f,
        0.1713549196720123291015625f, 0.1713559925556182861328125f,
        0.17135418951511383056640625f, 0.17135281860828399658203125f},
       {0.12096904218196868896484375f, 0.120593346655368804931640625f,
        0.12116529047489166259765625f, 0.122809894382953643798828125f,
        0.12246763706207275390625f, 0.122789077460765838623046875f,
        0.1228229105472564697265625f, 0.124118812382221221923828125f},
       {9.2730112373828887939453125e-2f, 9.244994819164276123046875e-2f,
        9.2302501201629638671875e-2f, 9.2491410672664642333984375e-2f,
        9.24030840396881103515625e-2f, 9.235431253910064697265625e-2f,
        9.2435427010059356689453125e-2f, 9.24986898899078369140625e-2f},
       {8.3968974649906158447265625e-2f, 0.134410083293914794921875f,
        0.113447822630405426025390625f, 5.332863330841064453125e-2f,
        6.58402740955352783203125e-2f, 5.40784560143947601318359375e-2f,
        5.28428293764591217041015625e-2f, 5.4481443949043750762939453125e-3f}},
      {{0.564817011356353759765625f, 0.995164334774017333984375f,
        1.053617000579833984375f, 1.0656375885009765625f,
        1.06785094738006591796875f, 1.06819808483123779296875f,
        1.06824493408203125f, 1.06825053691864013671875f},
       {0.703983485698699951171875f, 0.59992349147796630859375f,
        0.596959292888641357421875f, 0.596851170063018798828125f,
        0.5968482494354248046875f, 0.596848189830780029296875f,
        0.59684813022613525390625f, 0.59684813022613525390625f},
       {0.4405275285243988037109375f, 0.4496992528438568115234375f,
        0.4496771395206451416015625f, 0.44968497753143310546875f,
        0.4497044980525970458984375f, 0.4496952593326568603515625f,
        0.4496886432170867919921875f, 0.449682295322418212890625f},
       {0.386315643787384033203125f, 0.382845401763916015625f,
        0.382842361927032470703125f, 0.3828518390655517578125f,
        0.382842600345611572265625f, 0.382844626903533935546875f,
        0.38284385204315185546875f, 0.3828516900539398193359375f},
       {0.349145412445068359375f, 0.3484122753143310546875f,
        0.3521566092967987060546875f, 0.3511579036712646484375f,
        0.3486552536487579345703125f, 0.34984171390533447265625f,
        0.350678980350494384765625f, 0.351500928401947021484375f},
       {0.339965760707855224609375f, 0.3401390612125396728515625f,
        0.3401776850223541259765625f, 0.339744508266448974609375f,
        0.3401682674884796142578125f, 0.3400755226612091064453125f,
        0.3401074707508087158203125f, 0.3397512137889862060546875f},
       {0.2840029895305633544921875f, 0.335752785205841064453125f,
        0.19876675307750701904296875f, 0.2352254390716552734375f,
        0.3268945515155792236328125f, 0.2834521234035491943359375f,
        0.2528364658355712890625f, 0.22268624603748321533203125f}},
      {{0.776171386241912841796875f, 1.18102467060089111328125f,
        1.238736629486083984375f, 1.25073015689849853515625f,
        1.2529428005218505859375f, 1.2532899379730224609375f,
        1.25333678722381591796875f, 1.2533423900604248046875f},
       {1.02758300304412841796875f, 0.927492320537567138671875f,
        0.924531280994415283203125f, 0.9244232177734375f,
        0.924420297145843505859375f, 0.92442023754119873046875f,
        0.9244201183319091796875f, 0.924420177936553955078125f},
       {0.941434383392333984375f, 0.948190748691558837890625f,
        0.948201477527618408203125f, 0.948231160640716552734375f,
        0.948237955570220947265625f, 0.948222935199737548828125f,
        0.94820487499237060546875f, 0.948205471038818359375f},
       {1.11442124843597412109375f, 1.1115267276763916015625f,
        1.11152160167694091796875f, 1.11152088642120361328125f,
        1.11151421070098876953125f, 1.11151850223541259765625f,
        1.11151754856109619140625f, 1.1115207672119140625f},
       {1.40048420429229736328125f, 1.4046151638031005859375f,
        1.40393352508544921875f, 1.4001319408416748046875f,
        1.39926230907440185546875f, 1.401192188262939453125f,
        1.40348398685455322265625f, 1.4034230709075927734375f},
       {1.9518260955810546875f, 1.95100772380828857421875f,
        1.9511435031890869140625f, 1.95117771625518798828125f,
        1.9514873027801513671875f, 1.95129287242889404296875f,
        1.951321125030517578125f, 1.95118343830108642578125f},
       {2.69304752349853515625f, 2.5602569580078125f, 2.5854051113128662109375f,
        2.7245800495147705078125f, 2.7565147876739501953125f,
        2.6858654022216796875f, 2.601908206939697265625f,
        2.604145050048828125f}}}},
    {{5.28030109405517578125f, 5.178293704986572265625f,
      5.201283931732177734375f, 5.336575984954833984375f,
      5.59559154510498046875f, 6.01762485504150390625f,
      6.694004535675048828125f, 7.8534030914306640625f},
     {-2.26049709320068359375f, -0.44909703731536865234375f,
      1.012915134429931640625f, 2.4741952419281005859375f,
      4.23610973358154296875f, 6.748767852783203125f, 10.9992275238037109375f,
      19.9873104095458984375f},
     {13.8403987884521484375f, 10.01196956634521484375f, 9.0479564666748046875f,
      9.959369659423828125f, 13.03937816619873046875f, 20.0667934417724609375f,
      36.991252899169921875f, 88.89129638671875f},
     {-26.279453277587890625f, -8.8918476104736328125f,
      6.4839713275432586669921875e-2f, 7.913440704345703125f,
      19.4867076873779296875f, 44.042400360107421875f, 113.801971435546875f,
      405.98260498046875f},
     {86.1460113525390625f, 35.839893341064453125f, 24.4245319366455078125f,
      29.2453746795654296875f, 50.05187225341796875f, 119.11437225341796875f,
      388.4034423828125f, 1996.0997314453125f},
     {-239.0302886962890625f, -61.367588043212890625f, -7.99130535125732421875f,
      28.393177032470703125f, 96.701904296875f, 319.53192138671875f,
      1405.3619384765625f, 11000.3994140625f},
     {612.85577392578125f, 340.363433837890625f, 62.73584747314453125f,
      -319.650726318359375f, 283.83984375f, 1468.543701171875f,
      5664.16357421875f, 58354.30859375f}},
    {2.2890625f, 2.3671875f, 2.4453125f, 2.5234375f, 2.6015625f, 2.6796875f,
     2.7578125f, 2.8359375f},
    {-2.3731381893157958984375f, -0.780744731426239013671875f,
     -0.488584220409393310546875f, -0.37310898303985595703125f,
     -0.20900909602642059326171875f, -0.4887549579143524169921875f, 0.0f, 0.0f},
    {0.0f, 8.3333335816860198974609375e-2f, 0.0f,
     -2.77777784503996372222900390625e-3f, 0.0f,
     7.936508045531809329986572265625e-4f, 0.0f, 0.0f},
    {0.693145751953125f, 1.428606765330187045037746429443359375e-6f,
     0.693147182464599609375f, 0.4189385473728179931640625f,
     4085003425410169132208425330972557312.0f, 0.0f, 0.0f, 0.0f}};

RIPPLE_STATIC_ASSERT(sizeof(LGAMMAF_COEFFS) == 3392,
                     "lgammaf coefficient tables must occupy 3392 bytes");

// Evaluate a transposed, fixed-degree polynomial with ordinary FP32 Horner.
RIPPLE_INTRIN_INLINE float __ripple_lgamma_horner(ripple_block_t BS, int j,
                                                  unsigned int first,
                                                  int degree, float u) {
  float p = __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, first + degree);
#pragma unroll
  for (int k = degree - 1; k >= 0; --k) {
    p = p * u;
    p = p + __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, first + k);
  }
  return p;
}

// Returns log2(a) as an integer exponent and a small mantissa logarithm.
// Normalize subnormals first; inactive lanes must supply a positive argument.
RIPPLE_INTRIN_INLINE float __ripple_lgamma_log2_parts(ripple_block_t BS,
                                                      float a, int *exp) {
  int subnormal = a < 0x1p-126f;
  float normalized = subnormal ? a * 0x1p24f : a;
  unsigned int bits = __builtin_bit_cast(unsigned int, normalized);
  *exp = (int)(bits >> 23) - 127 - (subnormal ? 24 : 0);
  int j = (int)((bits >> 20) & 7U);
  unsigned int mantissa_bits = (bits & 0x7fffffU) | 0x3f800000U;
  float m = __builtin_bit_cast(float, mantissa_bits);
  float center = 1.0f + (float)(2 * j + 1) * 0.0625f;
  return __ripple_lgamma_horner(BS, j, 15, 6, m - center);
}

RIPPLE_INTRIN_INLINE float __ripple_lgamma_logf(ripple_block_t BS, float a) {
  int e;
  float l = __ripple_lgamma_log2_parts(BS, a, &e);
  // LN2HI has 16 significant bits, so e*LN2HI is exact for |e| <= 149.
  // This is a fixed constant split, without a product residual or pair math.
  float hi = (float)e * LGAMMAF_COEFFS.constants[0];
  float lo = (float)e * LGAMMAF_COEFFS.constants[1];
  float t = LGAMMAF_COEFFS.constants[2] * l;
  lo = lo + t;
  return hi + lo;
}

// Factor the exact positive zeros before evaluating log(Gamma(root+u)).
RIPPLE_INTRIN_INLINE float __ripple_lgamma_proot(ripple_block_t BS, float u,
                                                 int root) {
  int local = __ripple_gamma_to_int(BS, 4.0f * (u + 0.5f));
  local = local < 0 ? 0 : (local > 3 ? 3 : local);
  int j = 4 * (root - 1) + local;
  float center = -0.375f + (float)local * 0.25f;
  float p = __ripple_lgamma_horner(BS, j, 0, 6, u - center);
  return u * p;
}

// Returns log(Gamma(a)) for a >= 8 without subtracting large rounded terms.
RIPPLE_INTRIN_INLINE float __ripple_lgamma_stirling(ripple_block_t BS,
                                                    float a) {
  float l = __ripple_lgamma_logf(BS, a);
  float b = l - 1.0f;
  float t = a - 0.5f;
  float y = t * b;
  float inv = __ripple_gamma_divf(BS, 1.0f, a);
  // CORR(inv) = inv/12 - inv^3/360 + inv^5/1260.
  float c = LGAMMAF_COEFFS.corr[5];
#pragma unroll
  for (int k = 4; k >= 0; --k) {
    c = c * inv;
    c = c + LGAMMAF_COEFFS.corr[k];
  }
  c = c + LGAMMAF_COEFFS.constants[3];
  return y + c;
}

// Reflect through log2(Gamma(1+a)), cancelling large scales as integers.
RIPPLE_INTRIN_INLINE float __ripple_lgamma_reflect(ripple_block_t BS, float a,
                                                   float abs_h, float s) {
  int j = (a >= 1.0f) + (a >= 2.0f) + (a >= 3.0f) + (a >= 5.0f) + (a >= 8.0f) +
          (a >= 12.0f) + (a >= 20.0f);
  float center = __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, 30);
  float K = __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, 31);
  int E = _VEC_TO_RIPPLE(
      32, int, BS, (i32t32)__ripple_gamma_lookup(BS, &LGAMMAF_COEFFS, j, 32));
  float u = a - center;
  float R = __ripple_lgamma_horner(BS, j, 22, 7, u);
  // The dyadic products are exact on these pieces. Keep the operation order
  // of the small residual sums; cancellation of scales happens as integers.
  float uh = (float)__ripple_gamma_nearestint(BS, 16.0f * u) * 0.0625f;
  float ul = u - uh;
  float T = K * uh;
  int ei = __ripple_gamma_nearestint(BS, T);
  float base = T - ei;
  int eh;
  float lh = __ripple_lgamma_log2_parts(BS, abs_h, &eh);
  float low = K * ul;
  low = low + R;
  low = low + lh;
  low = low + s;
  int ie = E + ei + eh;
  float z = (float)ie + base;
  z = z + low;
  return -LGAMMAF_COEFFS.constants[2] * z;
}

// Select a coefficient bank by side/local-piece masks; each vlut gathers
// one of eight roots. Both loops have fixed counts and unroll completely.
RIPPLE_INTRIN_INLINE float __ripple_lgamma_root_coef(ripple_block_t BS, int j,
                                                     int bank, unsigned int k) {
  float c = __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, 39 + k);
#pragma unroll
  for (int b = 1; b < 8; ++b) {
    float next =
        __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, 39 + 7 * b + k);
    c = bank == b ? next : c;
  }
  return c;
}

// Protect the distance from a fixed zero with (a-rhi)-rlo. RD is the same
// rounded FP32 constant used to normalize the offline fit's argument.
RIPPLE_INTRIN_INLINE float
__ripple_lgamma_root_window(ripple_block_t BS, float a, int *in_window) {
  int n = __ripple_gamma_to_int(BS, a);
  int j = n - 2;
  int side = a - (float)n > 0.5f;
  float rhi0 = __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, 33);
  float rhi1 = __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, 34);
  float rlo0 = __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, 35);
  float rlo1 = __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, 36);
  float rd0 = __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, 37);
  float rd1 = __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, 38);
  float d = a - (side ? rhi1 : rhi0);
  d = d - (side ? rlo1 : rlo0);
  float v = __ripple_gamma_divf(BS, d, side ? rd1 : rd0);
  float abs_v = v < 0.0f ? -v : v;
  *in_window = abs_v <= 0.5f;
  v = *in_window ? v : 0.0f;
  int local = __ripple_gamma_to_int(BS, 4.0f * (v + 0.5f));
  local = local > 3 ? 3 : local;
  int bank = 4 * side + local;
  float center = -0.375f + (float)local * 0.25f;
  float u = v - center;
  float p = __ripple_lgamma_root_coef(BS, j, bank, 6);
#pragma unroll
  for (int k = 5; k >= 0; --k) {
    p = p * u;
    p = p + __ripple_lgamma_root_coef(BS, j, bank, k);
  }
  return v * p;
}

// Cover both negative zeros in (2,3) with explicit linear factors.
RIPPLE_INTRIN_INLINE float __ripple_lgamma_joint(ripple_block_t BS, float a) {
  int j = (a >= 2.328125f) + (a >= 2.40625f) + (a >= 2.484375f) +
          (a >= 2.5625f) + (a >= 2.640625f) + (a >= 2.71875f) +
          (a >= 2.796875f);
  float center = __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, 102);
  float dL = a - LGAMMAF_COEFFS.root_meta[0][0][0];
  dL = dL - LGAMMAF_COEFFS.root_meta[1][0][0];
  float dR = a - LGAMMAF_COEFFS.root_meta[0][1][0];
  dR = dR - LGAMMAF_COEFFS.root_meta[1][1][0];
  float p = __ripple_lgamma_horner(BS, j, 95, 6, a - center);
  float y = dL * dR;
  return y * p;
}

RIPPLE_CANDIDATE_INLINE f32t32 ripple_ew_pure_lgammaf(f32t32 vx) {
  // High-level overview.
  // 1. Classify exceptional lanes and sanitize all arguments before any
  //    integer conversion. Extract the shared logarithm from exponent bits.
  // 2. Factor the exact positive zeros at 1 and 2; use eight degree-6 pieces
  //    for [2.5,8), and the cancellation-avoiding Stirling form above 8.
  // 3. For negative nonpoles below 32, reflect with integer exponent sums
  //    and a small log2(sinc) polynomial. Above 32, use Stirling(a+1).
  // 4. Override reflection near the negative zeros: two explicit factors
  //    on [2.25,2.875], and normalized root windows on [2,10) elsewhere.
  ripple_block_t BS = ripple_set_block_shape(0, 32);
  float x = _VEC_TO_RIPPLE(32, float, BS, vx);
  unsigned int bits = __builtin_bit_cast(unsigned int, x);
  unsigned int abs_bits = bits & 0x7fffffffU;
  int negative = (bits >> 31) != 0;
  float abs_x = __builtin_bit_cast(float, abs_bits);
  float pole_a = abs_x < 0x1p23f ? abs_x : 0x1p23f;
  int floor_a = __ripple_gamma_to_int(BS, pole_a);
  int pole = negative & (pole_a == (float)floor_a);
  int active = (abs_bits != 0) & (abs_bits < 0x7f800000U) & !pole;
  // Bound large positive work before Stirling's multiplication overflows.
  int overflow = !negative & (abs_x >= 0x1.895f1cp+121f);
  float a = (active & !overflow) ? abs_x : 1.0f;
  int positive = active & !negative;
  int reflection = active & negative & (a >= 0.5f);

  int root = a < 1.5f ? 1 : 2;
  float u = a < 0.5f ? (negative ? -a : a)
                     : ((positive & (a < 2.5f)) ? a - (float)root : 0.0f);
  root = a < 0.5f ? 1 : root;
  float near = __ripple_lgamma_proot(BS, u, root);
  float ln_a = __ripple_lgamma_logf(BS, a < 0.5f ? a : 1.0f);
  float small = near - ln_a;

  float pos_a = (positive & (a >= 2.5f) & (a < 8.0f)) ? a : 3.25f;
  int j = (pos_a >= 3.0f) + (pos_a >= 3.5f) + (pos_a >= 4.0f) +
          (pos_a >= 4.75f) + (pos_a >= 5.5f) + (pos_a >= 6.5f) +
          (pos_a >= 7.25f);
  float center = __ripple_gamma_lookup_float(BS, &LGAMMAF_COEFFS, j, 14);
  float pos = __ripple_lgamma_horner(BS, j, 7, 6, pos_a - center);
  float large =
      __ripple_lgamma_stirling(BS, (positive & (a >= 8.0f)) ? a : 8.0f);
  // Below the exact overflow boundary, clamp a rounded overflow to FLT_MAX.
  large = large > 0x1.fffffep+127f ? 0x1.fffffep+127f : large;
  float y = a < 0.5f ? small : (a < 2.5f ? near : (a < 8.0f ? pos : large));

  float reflection_a = reflection ? a : 0.75f;
  float h = reflection_a - (float)__ripple_gamma_nearestint(BS, reflection_a);
  float abs_h = h < 0.0f ? -h : h;
  abs_h = reflection ? abs_h : 0.25f;
  float t = h * h;
  float s = LGAMMAF_COEFFS.s[5];
#pragma unroll
  for (int k = 4; k >= 0; --k) {
    s = s * t;
    s = s + LGAMMAF_COEFFS.s[k];
  }
  s = t * s;
  float reflected = __ripple_lgamma_reflect(
      BS, (reflection & (a < 32.0f)) ? a : 0.75f, abs_h, s);
  float H = __ripple_lgamma_stirling(BS, (reflection & (a >= 32.0f)) ? a + 1.0f
                                                                     : 33.0f);
  float c = __ripple_lgamma_logf(BS, abs_h);
  float sn = LGAMMAF_COEFFS.constants[2] * s;
  c = c + sn;
  float far = -H - c;
  float neg = a < 0.5f ? small : (a < 32.0f ? reflected : far);
  y = negative ? neg : y;

  int window_active = reflection & (a >= 2.0f) & (a < 10.0f);
  int in_window;
  float window =
      __ripple_lgamma_root_window(BS, window_active ? a : 2.5f, &in_window);
  y = (window_active & in_window) ? window : y;
  int joint_active = reflection & (a >= 2.25f) & (a <= 2.875f);
  float joint = __ripple_lgamma_joint(BS, joint_active ? a : 2.5625f);
  y = joint_active ? joint : y;

  // Select special values using the ORIGINAL bits, including positive zero
  // at both exact positive roots. This function has no signgam/errno effects.
  unsigned int result_bits = __builtin_bit_cast(unsigned int, y);
  int exact_zero = !negative & ((abs_x == 1.0f) | (abs_x == 2.0f));
  result_bits = exact_zero ? 0U : result_bits;
  result_bits = ((abs_bits == 0) | pole | overflow | (abs_bits == 0x7f800000U))
                    ? 0x7f800000U
                    : result_bits;
  result_bits = abs_bits > 0x7f800000U ? bits : result_bits;
  y = __builtin_bit_cast(float, result_bits);
  return _RIPPLE_TO_VEC(32, float, BS, y);
}

#undef _RIPPLE_TO_VEC
#undef _VEC_TO_RIPPLE
