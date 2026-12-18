//==============================================================================
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//==============================================================================
//
// Part of the Ripple vector library to support the HVX fdim functions.
//
//==============================================================================

#pragma once

#include "__ripple_func_attribs.h"
#include <hexagon_protos.h>
#include <ripple.h>
#include <ripple_hvx.h>

#if defined(__HVX_LENGTH__) && __HVX_LENGTH__ != 128
#error "HVX_fdim.h requires -mhvx-length=128B"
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
float fdimf(float, float);
#if __has_Float16__
_Float16 fdimf16(_Float16, _Float16);
#endif // __has_Float16__
#ifdef __cplusplus
}
#endif

RIPPLE_CANDIDATE_INLINE f32t32 ripple_ew_pure_fdimf(f32t32 vx, f32t32 vy) {
  ripple_block_t BS = ripple_set_block_shape(0, 32);
  float x = _VEC_TO_RIPPLE(32, float, BS, vx);
  float y = _VEC_TO_RIPPLE(32, float, BS, vy);
  float result = ripple_broadcast(BS, 0b1, 0.0f);

  if (x > y) {
    result = x - y;
  }
  // Otherwise +0, including for equal infinities and signed zeros.

  // HVX computes in qf32, which has no infinities, so the subtraction above
  // returns garbage whenever either operand is infinite. The comparison is
  // still meaningful there, so redo the selection without subtracting.
  if (__builtin_isinf(x) || __builtin_isinf(y)) {
    result = x > y ? __builtin_inff() : 0.0f;
  }

  // HVX only has ordered float compares, so a NaN operand falls through the
  // comparison above into the +0 result.
  if (__builtin_isnan(x) || __builtin_isnan(y)) {
    result = __builtin_nanf("");
  }

  return _RIPPLE_TO_VEC(32, float, BS, result);
}

#if __has_Float16__
RIPPLE_CANDIDATE_INLINE f16t64 ripple_ew_pure_fdimf16(f16t64 vx, f16t64 vy) {
  ripple_block_t BS = ripple_set_block_shape(0, 64);
  _Float16 x = _VEC_TO_RIPPLE(64, _Float16, BS, vx);
  _Float16 y = _VEC_TO_RIPPLE(64, _Float16, BS, vy);
  _Float16 result = ripple_broadcast(BS, 0b1, (_Float16)0.0f);

  if (x > y) {
    result = x - y;
  }
  // Otherwise +0, including for equal infinities and signed zeros.

  // See ripple_ew_pure_fdimf: infinities cannot survive the qf16 subtraction
  // and NaNs cannot survive the ordered comparison.
  if (__builtin_isinf(x) || __builtin_isinf(y)) {
    result = x > y ? (_Float16)__builtin_inff() : (_Float16)0.0f;
  }

  if (__builtin_isnan(x) || __builtin_isnan(y)) {
    result = (_Float16)__builtin_nanf("");
  }

  return _RIPPLE_TO_VEC(64, _Float16, BS, result);
}
#endif // __has_Float16__

#undef _RIPPLE_TO_VEC
#undef _VEC_TO_RIPPLE
