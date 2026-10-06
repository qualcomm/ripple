// ---------------------------------------------------------------------------
// Tests for the hvx qfloat target feature and backend flag if -mhvx-ieee-fp is
// passed on v79 and above.
// ---------------------------------------------------------------------------

// Test for v79, the removed IEEE hardware feature is not passed, QFloat is
// enabled, and IEEE mode is passed to the backend for -mhvx-ieee-fp.
// CHECK-IEEE-NOT:  "-target-feature" "{{[+-]}}hvx-ieee-fp"
// CHECK-IEEE:      "-target-feature" "+hvx-qfloat"
// CHECK-IEEE-SAME: "-mllvm" "-hexagon-qfloat-mode=ieee"
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv79 -mhvx \
// RUN:   -mhvx-ieee-fp 2>&1 | FileCheck -check-prefix=CHECK-IEEE %s

// Test for arches lower than v79 does not pass any backend flag.
// CHECK-MODE-NOT: "-mllvm" "-hexagon-qfloat-mode="
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv75 -mhvx \
// RUN:   -mhvx-ieee-fp 2>&1 | FileCheck -check-prefix=CHECK-MODE %s

// Test for v79, the QFloat target feature is enabled and the removed IEEE
// hardware extension is not passed when -mhvx-ieee-fp is passed.
// CHECK-HVX-QFLOAT-ON-NOT: "-target-feature" "{{[+-]}}hvx-ieee-fp"
// CHECK-HVX-QFLOAT-ON:     "-target-feature" "+hvx-qfloat"
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv79 -mhvx \
// RUN:   -mhvx-ieee-fp 2>&1 | FileCheck -check-prefix=CHECK-HVX-QFLOAT-ON %s

// A later -mno-hvx-ieee-fp disables both the hardware feature and the
// compatibility IEEE mode.
// CHECK-HVX-IEEE-OFF:     "-target-feature" "-hvx-ieee-fp"
// CHECK-HVX-IEEE-OFF-NOT: "+hvx-qfloat"
// CHECK-HVX-IEEE-OFF-NOT: "-hexagon-qfloat-mode=ieee"
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv79 -mhvx \
// RUN: -mhvx-ieee-fp -mno-hvx-ieee-fp 2>&1 | FileCheck \
// RUN: -check-prefix=CHECK-HVX-IEEE-OFF %s

// Test for arches lower than v79 does not set the qfloat target feature.
// CHECK-FEATURE-NOT: "-target-feature" "+hvx-qfloat"
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv75 -mhvx \
// RUN:   -mhvx-ieee-fp 2>&1 | FileCheck -check-prefix=CHECK-FEATURE %s

// On v79 and later, IEEE compatibility mode requires QFloat. Reject the
// conflicting effective options in either order.
// CHECK-CONFLICT: error: invalid argument '-mhvx-ieee-fp' not allowed with '-mno-hvx-qfloat'
// RUN: not %clang -c %s -### -target hexagon-unknown-elf -mv79 -mhvx \
// RUN: -mhvx-ieee-fp -mno-hvx-qfloat 2>&1 | FileCheck -check-prefix=CHECK-CONFLICT %s
// RUN: not %clang -c %s -### -target hexagon-unknown-elf -mv79 -mhvx \
// RUN: -mno-hvx-qfloat -mhvx-ieee-fp 2>&1 | FileCheck -check-prefix=CHECK-CONFLICT %s
// RUN: not %clang -c %s -### -target hexagon-unknown-elf -mv81 -mhvx \
// RUN: -mhvx-ieee-fp -mno-hvx-qfloat 2>&1 | FileCheck -check-prefix=CHECK-CONFLICT %s
// RUN: not %clang -c %s -### -target hexagon-unknown-elf -mv75 -mhvx=v79 \
// RUN: -mhvx-ieee-fp -mno-hvx-qfloat 2>&1 | FileCheck -check-prefix=CHECK-CONFLICT %s

// Re-enabling QFloat with either spelling overrides an earlier disable flag.
// CHECK-QFLOAT-REENABLED-NOT: error:
// CHECK-QFLOAT-REENABLED: "-target-feature" "+hvx-qfloat"
// CHECK-QFLOAT-REENABLED-SAME: "-mllvm" "-hexagon-qfloat-mode=ieee"
// CHECK-QFLOAT-REENABLED-NOT: error:
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv79 -mhvx \
// RUN: -mno-hvx-qfloat -mhvx-qfloat -mhvx-ieee-fp 2>&1 | FileCheck \
// RUN: -check-prefix=CHECK-QFLOAT-REENABLED %s
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv79 -mhvx \
// RUN: -mhvx-ieee-fp -mno-hvx-qfloat -mhvx-qfloat=ieee 2>&1 | FileCheck \
// RUN: -check-prefix=CHECK-QFLOAT-REENABLED %s

// Disabling IEEE mode overrides an earlier enable flag without conflicting
// with an effective QFloat disable flag.
// CHECK-BOTH-OFF-NOT: error:
// CHECK-BOTH-OFF: "-target-feature" "-hvx-qfloat"
// CHECK-BOTH-OFF-SAME: "-target-feature" "-hvx-ieee-fp"
// CHECK-BOTH-OFF-NOT: "-hexagon-qfloat-mode="
// CHECK-BOTH-OFF-NOT: error:
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv79 -mhvx \
// RUN: -mhvx-ieee-fp -mno-hvx-qfloat -mno-hvx-ieee-fp 2>&1 | FileCheck \
// RUN: -check-prefix=CHECK-BOTH-OFF %s
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv79 -mhvx \
// RUN: -mhvx-ieee-fp -mno-hvx-ieee-fp -mno-hvx-qfloat 2>&1 | FileCheck \
// RUN: -check-prefix=CHECK-BOTH-OFF %s

// Before v79, IEEE and QFloat are independent instruction extensions.
// CHECK-PRE-V79-NOT: error:
// CHECK-PRE-V79: "-target-feature" "-hvx-qfloat"
// CHECK-PRE-V79-SAME: "-target-feature" "+hvx-ieee-fp"
// CHECK-PRE-V79-NOT: "-hexagon-qfloat-mode="
// CHECK-PRE-V79-NOT: error:
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv75 -mhvx \
// RUN: -mhvx-ieee-fp -mno-hvx-qfloat 2>&1 | FileCheck -check-prefix=CHECK-PRE-V79 %s
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv75 -mhvx \
// RUN: -mno-hvx-qfloat -mhvx-ieee-fp 2>&1 | FileCheck -check-prefix=CHECK-PRE-V79 %s
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv79 -mhvx=v75 \
// RUN: -mhvx-ieee-fp -mno-hvx-qfloat 2>&1 | FileCheck -check-prefix=CHECK-PRE-V79 %s

// Lossy QFloat sets the target mode and frontend fast-math flags, without
// forwarding the removed LLVM -fast-math option.
// CHECK-LOSSY: "-mllvm" "-hexagon-qfloat-mode=lossy"
// CHECK-LOSSY-NOT: "-fast-math=true"
// RUN: %clang -c %s -### -target hexagon-unknown-elf -mv79 -mhvx \
// RUN:   -mhvx-qfloat=lossy 2>&1 | FileCheck -check-prefix=CHECK-LOSSY %s
// RUN: %clang -c %s -target hexagon-unknown-elf -mv79 -mhvx \
// RUN:   -mhvx-qfloat=lossy -o %t.o
