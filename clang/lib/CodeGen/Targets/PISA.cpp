//===- PISA.cpp -----------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "ABIInfoImpl.h"
#include "TargetInfo.h"

using namespace clang;
using namespace clang::CodeGen;

namespace {

class PISAABIInfo : public DefaultABIInfo {
public:
  PISAABIInfo(CodeGenTypes &CGT) : DefaultABIInfo(CGT) {}

  void computeInfo(CGFunctionInfo &FI) const override {
    if (!getCXXABI().classifyReturnType(FI))
      FI.getReturnInfo() = classifyReturnType(FI.getReturnType());
    bool IsKernel =
        FI.getCallingConvention() == llvm::CallingConv::PISA_KERNEL;
    for (auto &Arg : FI.arguments())
      Arg.info = IsKernel ? classifyKernelArgumentType(Arg.type)
                          : classifyArgumentType(Arg.type);
  }

private:
  ABIArgInfo classifyKernelArgumentType(QualType Ty) const {
    Ty = useFirstFieldIfTransparentUnion(Ty);
    // The runtime copies the bytes of aggregate kernel arguments (e.g. the
    // SYCL kernel object) into the argument buffer, so pass them byval.
    if (getContext().getLangOpts().isTargetDevice() &&
        isAggregateTypeForABI(Ty))
      return getNaturalAlignIndirect(Ty, getDataLayout().getAllocaAddrSpace(),
                                     /*ByVal=*/true);
    return classifyArgumentType(Ty);
  }
};

class PISATargetCodeGenInfo : public TargetCodeGenInfo {
public:
  PISATargetCodeGenInfo(CodeGenTypes &CGT)
      : TargetCodeGenInfo(std::make_unique<PISAABIInfo>(CGT)) {}

  unsigned getDeviceKernelCallingConv() const override {
    return llvm::CallingConv::PISA_KERNEL;
  }

  // Null is all-ones in the shared and private address spaces. LLVM assumes
  // null is zero, so emit a generic null cast to the target address space.
  llvm::Constant *getNullPointer(const CodeGenModule &CGM,
                                 llvm::PointerType *PT,
                                 QualType QT) const override {
    ASTContext &Ctx = CGM.getContext();
    if (Ctx.getTargetNullPointerValue(QT) == 0)
      return llvm::ConstantPointerNull::get(PT);
    auto *GenericPT = llvm::PointerType::get(
        PT->getContext(), Ctx.getTargetAddressSpace(LangAS::Default));
    return llvm::ConstantExpr::getAddrSpaceCast(
        llvm::ConstantPointerNull::get(GenericPT), PT);
  }

  LangAS getGlobalVarAddressSpace(CodeGenModule &CGM,
                                  const VarDecl *D) const override {
    if (D) {
      LangAS AS = D->getType().getAddressSpace();
      if (AS != LangAS::Default)
        return AS;
    }
    return getLangASFromTargetAS(CGM.getContext().getTargetAddressSpace(
        CGM.getLangOpts().OpenCL ? LangAS::opencl_global : LangAS::sycl_global));
  }

  StringRef getLLVMSyncScopeStr(const LangOptions &, SyncScope Scope,
                                llvm::AtomicOrdering) const override {
    switch (Scope) {
    case SyncScope::SingleScope:
    case SyncScope::HIPSingleThread:
      return "singlethread";
    case SyncScope::OpenCLSubGroup:
    case SyncScope::WavefrontScope:
    case SyncScope::HIPWavefront:
      return "subgroup";
    case SyncScope::OpenCLWorkGroup:
    case SyncScope::WorkgroupScope:
    case SyncScope::HIPWorkgroup:
    case SyncScope::ClusterScope:
    case SyncScope::HIPCluster:
      return "workgroup";
    case SyncScope::OpenCLDevice:
    case SyncScope::DeviceScope:
    case SyncScope::HIPAgent:
      return "gpu";
    default:
      return "";
    }
  }
};

} // namespace

std::unique_ptr<TargetCodeGenInfo>
CodeGen::createPISATargetCodeGenInfo(CodeGenModule &CGM) {
  return std::make_unique<PISATargetCodeGenInfo>(CGM.getTypes());
}
