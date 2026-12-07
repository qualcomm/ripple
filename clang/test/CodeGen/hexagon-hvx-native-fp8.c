// REQUIRES: hexagon-registered-target
// RUN: %clang --target=hexagon -mv79 -mhvx -mhvx-length=64B -mno-hvx-qfloat -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=hexagon -mv79 -mhvx -mhvx-length=64B -mno-hvx-ieee-fp -mno-hvx-qfloat -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=hexagon -mv79 -mhvx -mhvx-length=128B -mno-hvx-qfloat -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=hexagon -mv79 -mhvx -mhvx-length=128B -mno-hvx-ieee-fp -mno-hvx-qfloat -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=hexagon -mv81 -mhvx -mhvx-length=64B -mno-hvx-qfloat -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=hexagon -mv81 -mhvx -mhvx-length=64B -mno-hvx-ieee-fp -mno-hvx-qfloat -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=hexagon -mv81 -mhvx -mhvx-length=128B -mno-hvx-qfloat -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=hexagon -mv81 -mhvx -mhvx-length=128B -mno-hvx-ieee-fp -mno-hvx-qfloat -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=hexagon -mv79 -mhvx -mhvx-length=64B -mno-hvx-qfloat -Xclang -target-feature -Xclang +hvx-ieee-fp -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=hexagon -mv81 -mhvx -mhvx-length=128B -mno-hvx-qfloat -Xclang -target-feature -Xclang +hvx-ieee-fp -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=hexagon -mv81 -mhvx -mhvx-length=128B -mno-hvx-ieee-fp -mno-hvx-qfloat -O2 -c %s -o %t.o

// The retained V79+ IEEE instructions use native selection even when the IEEE
// and QFloat extensions are disabled. Also check the normal IEEE-enabled path.
// Check the native instructions through the public intrinsics at both HVX lengths.
#include <hexagon_types.h>

// CHECK-LABEL: abs_f8:
// CHECK: v{{[0-9]+}}.f8 = vabs(v{{[0-9]+}}.f8)
HVX_Vector abs_f8(HVX_Vector x) {
  return Q6_V_vabs_V(x);
}

// CHECK-LABEL: add_f8:
// CHECK: v{{[0-9]+}}:{{[0-9]+}}.hf = vadd(v{{[0-9]+}}.f8,v{{[0-9]+}}.f8)
HVX_VectorPair add_f8(HVX_Vector x, HVX_Vector y) {
  return Q6_Whf_vadd_VV(x, y);
}

// CHECK-LABEL: cvt2_b_hf:
// CHECK: v{{[0-9]+}}.b = vcvt2(v{{[0-9]+}}.hf,v{{[0-9]+}}.hf)
HVX_Vector cvt2_b_hf(HVX_Vector x, HVX_Vector y) {
  return Q6_Vb_vcvt2_VhfVhf(x, y);
}

// CHECK-LABEL: cvt2_hf_b:
// CHECK: v{{[0-9]+}}:{{[0-9]+}}.hf = vcvt2(v{{[0-9]+}}.b)
HVX_VectorPair cvt2_hf_b(HVX_Vector x) {
  return Q6_Whf_vcvt2_Vb(x);
}

// CHECK-LABEL: cvt2_hf_ub:
// CHECK: v{{[0-9]+}}:{{[0-9]+}}.hf = vcvt2(v{{[0-9]+}}.ub)
HVX_VectorPair cvt2_hf_ub(HVX_Vector x) {
  return Q6_Whf_vcvt2_Vub(x);
}

// CHECK-LABEL: cvt2_ub_hf:
// CHECK: v{{[0-9]+}}.ub = vcvt2(v{{[0-9]+}}.hf,v{{[0-9]+}}.hf)
HVX_Vector cvt2_ub_hf(HVX_Vector x, HVX_Vector y) {
  return Q6_Vub_vcvt2_VhfVhf(x, y);
}

// CHECK-LABEL: cvt_f8_hf:
// CHECK: v{{[0-9]+}}.f8 = vcvt(v{{[0-9]+}}.hf,v{{[0-9]+}}.hf)
HVX_Vector cvt_f8_hf(HVX_Vector x, HVX_Vector y) {
  return Q6_V_vcvt_VhfVhf(x, y);
}

// CHECK-LABEL: cvt_hf_f8:
// CHECK: v{{[0-9]+}}:{{[0-9]+}}.hf = vcvt(v{{[0-9]+}}.f8)
HVX_VectorPair cvt_hf_f8(HVX_Vector x) {
  return Q6_Whf_vcvt_V(x);
}

// CHECK-LABEL: max_f8:
// CHECK: v{{[0-9]+}}.f8 = vfmax(v{{[0-9]+}}.f8,v{{[0-9]+}}.f8)
HVX_Vector max_f8(HVX_Vector x, HVX_Vector y) {
  return Q6_V_vfmax_VV(x, y);
}

// CHECK-LABEL: min_f8:
// CHECK: v{{[0-9]+}}.f8 = vfmin(v{{[0-9]+}}.f8,v{{[0-9]+}}.f8)
HVX_Vector min_f8(HVX_Vector x, HVX_Vector y) {
  return Q6_V_vfmin_VV(x, y);
}

// CHECK-LABEL: neg_f8:
// CHECK: v{{[0-9]+}}.f8 = vfneg(v{{[0-9]+}}.f8)
HVX_Vector neg_f8(HVX_Vector x) {
  return Q6_V_vfneg_V(x);
}

// CHECK-LABEL: mpy_f8:
// CHECK: v{{[0-9]+}}:{{[0-9]+}}.hf = vmpy(v{{[0-9]+}}.f8,v{{[0-9]+}}.f8)
HVX_VectorPair mpy_f8(HVX_Vector x, HVX_Vector y) {
  return Q6_Whf_vmpy_VV(x, y);
}

// CHECK-LABEL: mpyacc_f8:
// CHECK: v{{[0-9]+}}:{{[0-9]+}}.hf += vmpy(v{{[0-9]+}}.f8,v{{[0-9]+}}.f8)
HVX_VectorPair mpyacc_f8(HVX_VectorPair a, HVX_Vector x, HVX_Vector y) {
  return Q6_Whf_vmpyacc_WhfVV(a, x, y);
}

// CHECK-LABEL: sub_f8:
// CHECK: v{{[0-9]+}}:{{[0-9]+}}.hf = vsub(v{{[0-9]+}}.f8,v{{[0-9]+}}.f8)
HVX_VectorPair sub_f8(HVX_Vector x, HVX_Vector y) {
  return Q6_Whf_vsub_VV(x, y);
}
