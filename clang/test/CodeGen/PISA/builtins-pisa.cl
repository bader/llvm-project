// RUN: %clang_cc1 -triple pisa-unknown-unknown -target-cpu igca_100 -cl-std=CL2.0 -O1 -emit-llvm %s -o - | FileCheck %s

// CHECK: define {{.*}}pisa_kernel void @k(ptr addrspace(1)
// CHECK: call i32 @llvm.pisa.local.id.x()
// CHECK: call i32 @llvm.pisa.local.size.y()
// CHECK: call i32 @llvm.pisa.group.id.z()
// CHECK: call i64 @llvm.pisa.global.size.x()
// CHECK: call void @llvm.pisa.workgroup.barrier()
// CHECK: attributes {{.*}}"target-cpu"="100"
__kernel void k(__global unsigned long *out) {
  out[0] = __builtin_pisa_local_id_x();
  out[1] = __builtin_pisa_local_size_y();
  out[2] = __builtin_pisa_group_id_z();
  out[3] = __builtin_pisa_global_size_x();
  __builtin_pisa_workgroup_barrier();
}
