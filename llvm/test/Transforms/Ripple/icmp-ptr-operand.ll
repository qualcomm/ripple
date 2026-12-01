; REQUIRES: hexagon-registered-target
; Pointer compares (e.g. Polly alias checks) have no EVT. They must lower to a
; generic vector compare instead of crashing in MVT::getVT.
; RUN: opt -passes='module(ripple)' -S < %s | FileCheck %s --implicit-check-not=get.active.lane.mask

target triple = "hexagon"

define void @icmp_ule_ptr(ptr noalias %A, ptr noalias %B, ptr noalias %C) {
; CHECK-LABEL: define void @icmp_ule_ptr(
; CHECK:         %cmp.ripple.LS.instance.not = icmp ugt <32 x ptr> %pa.ripple.LS.instance, %pb.ripple.LS.instance
; CHECK-NEXT:    %a = load <32 x float>, ptr %A, align 4
; CHECK-NEXT:    %sel.ripple.vectorized = select <32 x i1> %cmp.ripple.LS.instance.not, <32 x float> zeroinitializer, <32 x float> %a
; CHECK-NEXT:    store <32 x float> %sel.ripple.vectorized, ptr %C, align 4
; CHECK-NEXT:    ret void
entry:
  %BS = call ptr @llvm.ripple.block.setshape.i32(i32 0, i32 32, i32 1, i32 1, i32 1, i32 1, i32 1, i32 1, i32 1, i32 1, i32 1)
  %idx = call i32 @llvm.ripple.block.index.i32(ptr %BS, i32 0)
  %pa = getelementptr inbounds float, ptr %A, i32 %idx
  %pb = getelementptr inbounds float, ptr %B, i32 %idx
  %pc = getelementptr inbounds float, ptr %C, i32 %idx
  %cmp = icmp ule ptr %pa, %pb
  %a = load float, ptr %pa, align 4
  %sel = select i1 %cmp, float %a, float 0.000000e+00
  store float %sel, ptr %pc, align 4
  ret void
}

define void @icmp_ult_ptr(ptr noalias %A, ptr noalias %B, ptr noalias %C) {
; CHECK-LABEL: define void @icmp_ult_ptr(
; CHECK:         %cmp.ripple.LS.instance = icmp ult <32 x ptr> %pa.ripple.LS.instance, %pb.ripple.LS.instance
; CHECK-NEXT:    %a = load <32 x float>, ptr %A, align 4
; CHECK-NEXT:    %sel.ripple.vectorized = select <32 x i1> %cmp.ripple.LS.instance, <32 x float> %a, <32 x float> zeroinitializer
; CHECK-NEXT:    store <32 x float> %sel.ripple.vectorized, ptr %C, align 4
; CHECK-NEXT:    ret void
entry:
  %BS = call ptr @llvm.ripple.block.setshape.i32(i32 0, i32 32, i32 1, i32 1, i32 1, i32 1, i32 1, i32 1, i32 1, i32 1, i32 1)
  %idx = call i32 @llvm.ripple.block.index.i32(ptr %BS, i32 0)
  %pa = getelementptr inbounds float, ptr %A, i32 %idx
  %pb = getelementptr inbounds float, ptr %B, i32 %idx
  %pc = getelementptr inbounds float, ptr %C, i32 %idx
  %cmp = icmp ult ptr %pa, %pb
  %a = load float, ptr %pa, align 4
  %sel = select i1 %cmp, float %a, float 0.000000e+00
  store float %sel, ptr %pc, align 4
  ret void
}

declare ptr @llvm.ripple.block.setshape.i32(i32 immarg, i32, i32, i32, i32, i32, i32, i32, i32, i32, i32)
declare i32 @llvm.ripple.block.index.i32(ptr, i32 immarg)
