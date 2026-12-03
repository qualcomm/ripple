// REQUIRES: aarch64-registered-target
// The C interface expands to builtins through macros rather than the C++
// overloads covered by aarch64-streaming-vec.cpp.
// RUN: %clang --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm %s -o - | FileCheck %s
// RUN: %clang --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm %s -o - | FileCheck %s --implicit-check-not="@llvm.ripple"
// RUN: %clang --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm -DSTREAMING %s -o - | FileCheck %s
// RUN: %clang --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm -DSTREAMING %s -o - | FileCheck %s --implicit-check-not="@llvm.ripple"
// RUN: %clang --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm -DSTREAMING_COMPATIBLE %s -o - | FileCheck %s
// RUN: %clang --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm -DSTREAMING_COMPATIBLE %s -o - | FileCheck %s --implicit-check-not="@llvm.ripple"
// RUN: %clang --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s
// RUN: %clang --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --implicit-check-not="@llvm.ripple"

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

// The C macros must lower to native vector IR in every caller mode.
#define BLOCK_HELPERS(T, NAME)                                                 \
  FN_DECL_ATTR void NAME(const T *input, T *output, T *slice) FN_TYPE_ATTR {   \
    ripple_block_t BS = ripple_set_block_shape(0, 4);                          \
    T value = input[ripple_id(BS, 0)];                                         \
    T sum = ripple_reduceadd(1, value);                                        \
    T repeated = ripple_broadcast(BS, 1, sum);                                 \
    ripple_block_t stackedBS = ripple_set_block_shape(0, 4, 2);                \
    T stacked = ripple_stack(stackedBS, value, repeated);                      \
    slice[ripple_id(BS, 0)] = ripple_slice(stacked, -1, 1);                    \
    ripple_block_t flatBS = ripple_set_block_shape(0, 8);                      \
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

// CHECK-LABEL: define{{.*}} @block_f16(
// CHECK: store <8 x half>
BLOCK_HELPERS(_Float16, block_f16)

// CHECK-LABEL: define{{.*}} @block_bf16(
// CHECK: store <8 x bfloat>
BLOCK_HELPERS(__bf16, block_bf16)

// CHECK-LABEL: define{{.*}} @saturating_add(
// CHECK: call <4 x i16> @llvm.sadd.sat.v4i16
// CHECK: call <4 x i8> @{{llvm.[su]add.sat.v4i8}}
FN_DECL_ATTR void saturating_add(const short *input, short *output,
                                 const char *cinput,
                                 char *coutput) FN_TYPE_ATTR {
  ripple_block_t BS = ripple_set_block_shape(0, 4);
  int idx = ripple_id(BS, 0);
  output[idx] = ripple_add_sat(input[idx], (short)1);
  coutput[idx] = ripple_add_sat(cinput[idx], (char)1);
}

static __SIZE_TYPE__ reverse(__SIZE_TYPE__ index, __SIZE_TYPE__ size) {
  return size - index - 1;
}

// The _Generic shuffle macro calls conversion helpers for f16 and bf16.
// CHECK-LABEL: define{{.*}} @shuffle_bf16(
// CHECK: shufflevector <4 x bfloat>
FN_DECL_ATTR void shuffle_bf16(const __bf16 *input,
                               __bf16 *output) FN_TYPE_ATTR {
  ripple_block_t BS = ripple_set_block_shape(0, 4);
  int idx = ripple_id(BS, 0);
  output[idx] = ripple_shuffle(input[idx], reverse);
}
