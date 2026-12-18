//==============================================================================
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//==============================================================================
//
// Part of the Ripple vector library to support the HVX ldexp/frexp functions.
//
//==============================================================================

#pragma once

#include "__ripple_func_attribs.h"
#include <hexagon_protos.h>
#include "ripple_trunc_round_f32_f16.h"
#include <ripple.h>
#include <ripple_hvx.h>

#ifdef __cplusplus
extern "C" {
#endif
float modff(float x, float *intptr);
#ifdef __cplusplus
}
#endif

#if defined(__HVX_LENGTH__) && __HVX_LENGTH__ != 128
#error "HVX_ldexp_frexp.h requires -mhvx-length=128B"
#endif

// The vector conversion helpers are templates in C++ and macros in C.
#ifdef __cplusplus
#define _RIPPLE_TO_VEC(N, T, BS, X) ripple_to_vec<N>((T)(X))
#else
#define _RIPPLE_TO_VEC(N, T, BS, X) ripple_to_vec(N, (T)(X))
#endif
#define _VEC_TO_RIPPLE(N, T, BS, X)                                            \
  vec_to_ripple((BS), (T __attribute__((vector_size(sizeof(X)))))(X))

// {{{ modff

RIPPLE_CANDIDATE_INLINE f32t32
ripple_ret_t32f32_t32f32_t32ptr_modff(f32t32 vx, f32t32 *vintptr) {
  ripple_block_t BS = ripple_set_block_shape(0, 32);
  float x = _VEC_TO_RIPPLE(32, float, BS, vx);
  *vintptr = ripple_trunc_f32(vx, false);
  float integral = _VEC_TO_RIPPLE(32, float, BS, *vintptr);

  float result = ripple_broadcast(BS, 0b1, 0.f);
  if (__builtin_isnan(x)) {
    result = x;
  } else if (__builtin_isinf(x) || x == integral) {
    result = __builtin_signbit(x) ? -0.f : +0.f;
  } else {
    result = x - integral;
  }
  return _RIPPLE_TO_VEC(32, float, BS, result);
}

// }}}

#undef _RIPPLE_TO_VEC
#undef _VEC_TO_RIPPLE
