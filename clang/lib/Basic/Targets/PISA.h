//===--- PISA.h - Declare PISA target feature support -----------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// This file declares the PISA TargetInfo object.
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_BASIC_TARGETS_PISA_H
#define LLVM_CLANG_LIB_BASIC_TARGETS_PISA_H

#include "clang/Basic/AddressSpaces.h"
#include "clang/Basic/TargetInfo.h"
#include "clang/Basic/TargetOptions.h"
#include "llvm/Support/Compiler.h"
#include "llvm/Support/PISAAddrSpace.h"
#include "llvm/TargetParser/Triple.h"
#include <optional>

namespace clang {
namespace targets {

// The default (unqualified) address space is generic, as required by SYCL 2020
// (section 5.9.3).
static constexpr LangASMap PISAAddrSpaceMap = [] {
  using AS = llvm::PISAAS::AddressSpace;
  auto ToTargetAS = [](AS Value) { return static_cast<unsigned>(Value); };
  return LangASMap{
      {LangAS::Default, ToTargetAS(AS::GENERIC)},
      {LangAS::opencl_global, ToTargetAS(AS::GLOBAL)},
      {LangAS::opencl_local, ToTargetAS(AS::SHARED)},
      {LangAS::opencl_constant, ToTargetAS(AS::CONSTANT)},
      {LangAS::opencl_private, ToTargetAS(AS::PRIVATE)},
      {LangAS::opencl_generic, ToTargetAS(AS::GENERIC)},
      {LangAS::opencl_global_device, ToTargetAS(AS::GLOBAL)},
      {LangAS::opencl_global_host, ToTargetAS(AS::GLOBAL)},
      {LangAS::cuda_device, ToTargetAS(AS::GLOBAL)},
      {LangAS::cuda_constant, ToTargetAS(AS::CONSTANT)},
      {LangAS::cuda_shared, ToTargetAS(AS::SHARED)},
      {LangAS::sycl_global, ToTargetAS(AS::GLOBAL)},
      {LangAS::sycl_global_device, ToTargetAS(AS::GLOBAL)},
      {LangAS::sycl_global_host, ToTargetAS(AS::GLOBAL)},
      {LangAS::sycl_local, ToTargetAS(AS::SHARED)},
      {LangAS::sycl_private, ToTargetAS(AS::PRIVATE)},
      {LangAS::sycl_generic, ToTargetAS(AS::GENERIC)},
      {LangAS::sycl_constant, ToTargetAS(AS::CONSTANT)},
  };
}();

class LLVM_LIBRARY_VISIBILITY PISATargetInfo : public TargetInfo {
public:
  PISATargetInfo(const llvm::Triple &Triple, const TargetOptions &Opts);

  llvm::SmallVector<Builtin::InfosShard> getTargetBuiltins() const override;

  void getTargetDefines(const LangOptions &Opts,
                        MacroBuilder &Builder) const override;

  bool isValidCPUName(StringRef Name) const override;
  void fillValidCPUList(SmallVectorImpl<StringRef> &Values) const override;
  bool setCPU(StringRef Name) override;

  std::string_view getClobbers() const override { return ""; }
  ArrayRef<const char *> getGCCRegNames() const override { return {}; }
  ArrayRef<TargetInfo::GCCRegAlias> getGCCRegAliases() const override {
    return {};
  }
  bool validateAsmConstraint(const char *&Name,
                             TargetInfo::ConstraintInfo &Info) const override {
    return true;
  }

  BuiltinVaListKind getBuiltinVaListKind() const override {
    return TargetInfo::CharPtrBuiltinVaList;
  }

  CallingConvCheckResult checkCallingConvention(CallingConv CC) const override {
    return (CC == CC_C || CC == CC_DeviceKernel) ? CCCR_OK : CCCR_Warning;
  }

  bool isAddressSpaceSupersetOf(LangAS A, LangAS B) const override;

  std::optional<unsigned>
  getDWARFAddressSpace(unsigned AddressSpace) const override {
    int DwarfAS = llvm::PISAAS::mapToDWARFAddrSpace(AddressSpace);
    if (DwarfAS == -1)
      return std::nullopt;
    return DwarfAS;
  }

  // Null pointers in the 32-bit shared and private address spaces are
  // all-ones, so that address 0 stays usable.
  uint64_t getNullPointerValue(LangAS AS) const override {
    return (AS == LangAS::opencl_local || AS == LangAS::opencl_private ||
            AS == LangAS::sycl_local || AS == LangAS::sycl_private ||
            AS == LangAS::cuda_shared)
               ? ~0ULL
               : 0;
  }

  std::optional<LangAS> getConstantAddressSpace() const override {
    return getLangASFromTargetAS(
        static_cast<unsigned>(llvm::PISAAS::AddressSpace::CONSTANT));
  }

  void setSupportedOpenCLOpts() override { supportAllOpenCLOpts(); }

  void setAuxTarget(const TargetInfo *Aux) override;

  bool hasBitIntType() const override { return true; }
  bool hasInt128Type() const override { return true; }
};

} // namespace targets
} // namespace clang

#endif // LLVM_CLANG_LIB_BASIC_TARGETS_PISA_H
