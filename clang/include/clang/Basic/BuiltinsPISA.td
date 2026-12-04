//===- BuiltinsPISA.td - PISA Builtin function database ----------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// PISA builtins. Each __builtin_pisa_<name> maps to the llvm.pisa.<name>
// intrinsic through the ClangBuiltin names in IntrinsicsPISA.td.
//
//===----------------------------------------------------------------------===//

include "clang/Basic/BuiltinsBase.td"

class PISABuiltin<string prototype, list<Attribute> Attr = []> : TargetBuiltin {
  let Spellings = ["__builtin_pisa_"#NAME];
  let Prototype = prototype;
  let Attributes = !listconcat([NoThrow], Attr);
}

multiclass PISABuiltinXYZ<string prototype> {
  def _x : PISABuiltin<prototype, [Const]>;
  def _y : PISABuiltin<prototype, [Const]>;
  def _z : PISABuiltin<prototype, [Const]>;
}

// Work-item and work-group queries.
defm local_id : PISABuiltinXYZ<"uint32_t()">;
defm local_size : PISABuiltinXYZ<"uint32_t()">;
defm enqueued_local_size : PISABuiltinXYZ<"uint32_t()">;
defm group_id : PISABuiltinXYZ<"uint32_t()">;
defm group_count : PISABuiltinXYZ<"uint32_t()">;
defm global_size : PISABuiltinXYZ<"uint64_t()">;
defm global_offset : PISABuiltinXYZ<"uint64_t()">;

def lane_id : PISABuiltin<"uint32_t()", [Const]>;
def subgroup_size : PISABuiltin<"uint32_t()", [Const]>;
def work_dim : PISABuiltin<"uint32_t()", [Const]>;

// Synchronization.
def workgroup_barrier : PISABuiltin<"void()">;
