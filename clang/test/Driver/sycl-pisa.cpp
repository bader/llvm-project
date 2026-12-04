// Check that SYCL offloading to the generic PISA target is supported (JIT).

// RUN: %clangxx -### --target=x86_64-unknown-linux-gnu -fsycl \
// RUN:   --offload-targets=pisa -nogpulib %s 2>&1 | FileCheck %s

// CHECK: "-cc1" "-triple" "pisa-unknown-unknown" "-aux-triple" "x86_64-unknown-linux-gnu"
// CHECK-SAME: "-fsycl-is-device"
// CHECK-SAME: "-target-cpu" "igca_100"
// CHECK: llvm-offload-binary{{.*}}triple=pisa-unknown-unknown
// CHECK: "-cc1" "-triple" "x86_64-unknown-linux-gnu" "-aux-triple" "pisa-unknown-unknown"
