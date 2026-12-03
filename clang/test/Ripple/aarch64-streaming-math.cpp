// REQUIRES: aarch64-registered-target
// Streaming-mode coverage for the always-inline bf16 wrappers in ripple_math.h
// when called from C++; aarch64-streaming-math.c covers C. The
// __ripple_vec.h interface is covered by aarch64-streaming-vec.{c,cpp}.
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm %s -o - | FileCheck %s
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm %s -o - | FileCheck %s --implicit-check-not="@llvm.ripple"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm -DSTREAMING %s -o - | FileCheck %s
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm -DSTREAMING %s -o - | FileCheck %s --implicit-check-not="@llvm.ripple"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm -DSTREAMING_COMPATIBLE %s -o - | FileCheck %s
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm -DSTREAMING_COMPATIBLE %s -o - | FileCheck %s --implicit-check-not="@llvm.ripple"
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O0 -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s
// RUN: %clangxx --target=aarch64-unknown-linux-gnu -march=armv9-a+sme -ffreestanding -I %S/../../lib/Headers/ripple_include -fenable-ripple -O2 -Werror -S -emit-llvm -DLOCALLY_STREAMING %s -o - | FileCheck %s --implicit-check-not="@llvm.ripple"

// ripple_math.h can be included on its own; include it before ripple.h so its
// copy of the streaming-compatible macro is the one that takes effect.
#include <ripple_math.h>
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

// The bf16 wrappers come from two macros, one unary and one binary. Both must
// inline without streaming-attribute warnings in every caller mode.
// CHECK-LABEL: define{{.*}} @math_bf16(
// CHECK: call{{.*}} <4 x bfloat> @llvm.sqrt.v4bf16
// CHECK: call{{.*}} <4 x bfloat> @llvm.pow.v4bf16
extern "C" FN_DECL_ATTR void math_bf16(const __bf16 *input,
                                     __bf16 *output) FN_TYPE_ATTR {
  auto BS = ripple_set_block_shape(0, 4);
  int idx = ripple_id(BS, 0);
  output[idx] = powbf16(sqrtbf16(input[idx]), input[idx]);
}
