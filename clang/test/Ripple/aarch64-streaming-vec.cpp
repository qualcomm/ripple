// REQUIRES: aarch64-registered-target
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm %s -o - | FileCheck %s --check-prefixes=CHECK,O0 --implicit-check-not="call{{.*}} @llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O1 -Werror -S -emit-llvm %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O3 -Werror -S -emit-llvm %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -Os -Werror -S -emit-llvm %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -Og -Werror -S -emit-llvm %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm -DSTREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,O0 --implicit-check-not="call{{.*}} @llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O1 -Werror -S -emit-llvm -DSTREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm -DSTREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O3 -Werror -S -emit-llvm -DSTREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -Os -Werror -S -emit-llvm -DSTREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -Og -Werror -S -emit-llvm -DSTREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm -DSTREAMING_COMPATIBLE %s -o - | FileCheck %s --check-prefixes=CHECK,O0 --implicit-check-not="call{{.*}} @llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O1 -Werror -S -emit-llvm -DSTREAMING_COMPATIBLE %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm -DSTREAMING_COMPATIBLE %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O3 -Werror -S -emit-llvm -DSTREAMING_COMPATIBLE %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -Os -Werror -S -emit-llvm -DSTREAMING_COMPATIBLE %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -Og -Werror -S -emit-llvm -DSTREAMING_COMPATIBLE %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,O0 --implicit-check-not="call{{.*}} @llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O1 -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O3 -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -Os -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -Og -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9.2-a+sve2+sme -msve-streaming-vector-bits=512 -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,O0 --implicit-check-not="call{{.*}} @llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9.2-a+sve2+sme -msve-streaming-vector-bits=512 -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O1 -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9.2-a+sve2+sme -msve-streaming-vector-bits=512 -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9.2-a+sve2+sme -msve-streaming-vector-bits=512 -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O3 -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9.2-a+sve2+sme -msve-streaming-vector-bits=512 -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -Os -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9.2-a+sve2+sme -msve-streaming-vector-bits=512 -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -Og -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --check-prefixes=CHECK,OPT --implicit-check-not="@ripple.specialization" --implicit-check-not="@llvm.ripple" --implicit-check-not="call{{.*}} @_Z"

#include <ripple.h>

#if defined(STREAMING)
#define FN_TYPE_ATTR __arm_streaming
#elif defined(STREAMING_COMPATIBLE)
#define FN_TYPE_ATTR __arm_streaming_compatible
#else
#define FN_TYPE_ATTR
#endif

#if defined(LOCALLY_STREAMING)
#define FN_DECL_ATTR __arm_locally_streaming
#else
#define FN_DECL_ATTR
#endif

// Exercise the C++ overloads, including the char and half-precision helpers.
// Always-inline wrappers must inline without streaming-attribute warnings, and
// The operations must lower to native vector IR in every caller mode.
#define BLOCK_HELPERS(T, NAME)                                                 \
  extern "C" FN_DECL_ATTR void NAME(const T *input, T *output, T *slice)       \
      FN_TYPE_ATTR {                                                           \
    auto BS = ripple_set_block_shape(0, 4);                                    \
    T value = input[ripple_id(BS, 0)];                                         \
    T sum = ripple_reduceadd(1, value);                                        \
    T repeated = ripple_broadcast(BS, 1, sum);                                 \
    auto stackedBS = ripple_set_block_shape(0, 4, 2);                          \
    T stacked = ripple_stack(stackedBS, value, repeated);                      \
    slice[ripple_id(BS, 0)] = ripple_slice(stacked, -1, 1);                    \
    auto flatBS = ripple_set_block_shape(0, 8);                                \
    output[ripple_id(flatBS, 0)] = ripple_reshape(flatBS, stacked);            \
  }

// CHECK-LABEL: define{{.*}} @block_int(
// CHECK: call i32 @llvm.vector.reduce.add.v4i32
// CHECK: store <8 x i32>
BLOCK_HELPERS(int, block_int)

// CHECK-LABEL: define{{.*}} @block_char(
// CHECK: call i8 @llvm.vector.reduce.add.v4i8
// CHECK: store <8 x i8>
BLOCK_HELPERS(char, block_char)

// CHECK-LABEL: define{{.*}} @block_float(
// CHECK: call{{.*}} float @llvm.vector.reduce.fadd.v4f32
// CHECK: store <8 x float>
BLOCK_HELPERS(float, block_float)

// CHECK-LABEL: define{{.*}} @block_double(
// CHECK: call{{.*}} double @llvm.vector.reduce.fadd.v4f64
// CHECK: store <8 x double>
BLOCK_HELPERS(double, block_double)

// CHECK-LABEL: define{{.*}} @block_f16(
// CHECK: store <8 x half>
BLOCK_HELPERS(_Float16, block_f16)

// CHECK-LABEL: define{{.*}} @block_bf16(
// CHECK: store <8 x bfloat>
BLOCK_HELPERS(__bf16, block_bf16)

// Unlike the other wrappers, ripple_reinterp does not use always_inline. The
// normal inliner removes it when optimizing; at O0 its retained specialization
// must have a streaming-compatible interface.
// CHECK-LABEL: define{{.*}} @reinterp(
// OPT: load <4 x i32>
// OPT: store <4 x i32>
// O0: call fastcc <4 x i32> @ripple.specialization{{.*}}ripple_reinterp
// O0: call void @llvm.masked.scatter.v4i32
extern "C" FN_DECL_ATTR void reinterp(const float *input,
                                      int *output) FN_TYPE_ATTR {
  auto BS = ripple_set_block_shape(0, 4);
  auto idx = ripple_id(BS, 0);
  output[idx] = ripple_reinterp<int>(BS, input[idx]);
}

using int4 = int __attribute__((vector_size(16)));

// CHECK-LABEL: define{{.*}} @vectors(
// CHECK: add <4 x i32>
// CHECK: ret <4 x i32>
extern "C" FN_DECL_ATTR int4 vectors(int4 input) FN_TYPE_ATTR {
  auto BS = ripple_set_block_shape(0, 4);
  return ripple_to_vec<4>(vec_to_ripple(BS, input) + 1);
}

// CHECK-LABEL: define{{.*}} @saturating_add(
// CHECK: call <4 x i32> @llvm.sadd.sat.v4i32
// OPT: store <4 x i32>
// O0: call void @llvm.masked.scatter.v4i32
extern "C" FN_DECL_ATTR void saturating_add(const int *input,
                                            int *output) FN_TYPE_ATTR {
  auto BS = ripple_set_block_shape(0, 4);
  auto idx = ripple_id(BS, 0);
  output[idx] = ripple_add_sat(input[idx], 1);
}

// This callback runs at compile time. LLVM's Evaluator cannot interpret the
// llvm.fake.use liveness markers emitted by -Og, so omit debug instrumentation
// for the callback while keeping it enabled for the helpers and callers.
static __attribute__((nodebug)) __SIZE_TYPE__ reverse(__SIZE_TYPE__ index,
                                                      __SIZE_TYPE__ size) {
  return size - index - 1;
}

// The _Generic shuffle macros call conversion helpers for f16 and bf16.
#define SHUFFLE(T, NAME)                                                       \
  extern "C" FN_DECL_ATTR void NAME(const T *input, T *output) FN_TYPE_ATTR {  \
    auto BS = ripple_set_block_shape(0, 4);                                    \
    auto idx = ripple_id(BS, 0);                                               \
    output[idx] = ripple_shuffle(input[idx], reverse);                         \
  }

// CHECK-LABEL: define{{.*}} @shuffle_f16(
// CHECK: shufflevector <4 x half>
// OPT: store <4 x half>
// O0: call void @llvm.masked.scatter.v4f16
SHUFFLE(_Float16, shuffle_f16)

// CHECK-LABEL: define{{.*}} @shuffle_bf16(
// CHECK: shufflevector <4 x bfloat>
// OPT: store <4 x bfloat>
// O0: call void @llvm.masked.scatter.v4bf16
SHUFFLE(__bf16, shuffle_bf16)

// O0-LABEL: define internal fastcc <4 x i32> @ripple.specialization{{.*}}ripple_reinterp
// O0-SAME: #[[REINTERP_ATTR:[0-9]+]]
// O0: bitcast <4 x float> {{.*}} to <4 x i32>
// O0: attributes #[[REINTERP_ATTR]] = { {{.*}}"aarch64_pstate_sm_compatible"
