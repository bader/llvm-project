//===--- PISA.cpp - Implement PISA target feature support -----------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// This file implements the PISA TargetInfo object.
//
//===----------------------------------------------------------------------===//

#include "PISA.h"
#include "Targets.h"
#include "clang/Basic/MacroBuilder.h"
#include "clang/Basic/TargetBuiltins.h"
#include "llvm/TargetParser/PISATargetParser.h"

using namespace clang;
using namespace clang::targets;

static constexpr int NumBuiltins =
    clang::PISA::LastTSBuiltin - Builtin::FirstTSBuiltin;

#define GET_BUILTIN_STR_TABLE
#include "clang/Basic/BuiltinsPISA.inc"
#undef GET_BUILTIN_STR_TABLE

static constexpr Builtin::Info BuiltinInfos[] = {
#define GET_BUILTIN_INFOS
#include "clang/Basic/BuiltinsPISA.inc"
#undef GET_BUILTIN_INFOS
};
static_assert(std::size(BuiltinInfos) == NumBuiltins);

PISATargetInfo::PISATargetInfo(const llvm::Triple &Triple,
                               const TargetOptions &Opts)
    : TargetInfo(Triple) {
  assert(Triple.isPISA() && "Invalid architecture for PISA");
  TLSSupported = false;
  VLASupported = false;
  NoAsmVariants = true;
  AddrSpaceMap = &PISAAddrSpaceMap;
  UseAddrSpaceMapMangling = true;

  PointerWidth = PointerAlign = 64;
  LongWidth = LongAlign = 64;
  SizeType = UnsignedLong;
  PtrDiffType = IntPtrType = SignedLong;
  Int64Type = SignedLong;

  HasFastHalfType = true;
  HasFloat16 = true;
  HasBFloat16 = HasFullBFloat16 = true;
  BFloat16Width = BFloat16Align = 16;
  BFloat16Format = &llvm::APFloat::BFloat();
  HasStrictFP = true;

  MaxAtomicPromoteWidth = MaxAtomicInlineWidth = 64;

  resetDataLayout();
}

llvm::SmallVector<Builtin::InfosShard>
PISATargetInfo::getTargetBuiltins() const {
  return {{&BuiltinStrings, BuiltinInfos}};
}

void PISATargetInfo::getTargetDefines(const LangOptions &Opts,
                                      MacroBuilder &Builder) const {
  DefineStd(Builder, "PISA", Opts);
  Builder.defineMacro("__PISA64__");
}

bool PISATargetInfo::isValidCPUName(StringRef Name) const {
  return llvm::PISA::isValidCPU(Name);
}

void PISATargetInfo::fillValidCPUList(SmallVectorImpl<StringRef> &Values) const {
  llvm::PISA::fillValidCPUList(Values);
}

bool PISATargetInfo::setCPU(StringRef Name) {
  if (!isValidCPUName(Name))
    return false;
  // The backend uses the bare PISA version ("100") as its CPU name.
  getTargetOpts().CPU = llvm::PISA::stripCPUPrefix(Name).str();
  return true;
}

bool PISATargetInfo::isAddressSpaceSupersetOf(LangAS A, LangAS B) const {
  if (A == B)
    return true;
  // The generic address space is a superset of global, constant, shared and
  // private.
  auto ToTarget = [this](LangAS AS) -> std::optional<unsigned> {
    if (AS == LangAS::Default)
      return 0;
    if (isTargetAddressSpace(AS))
      return toTargetAddressSpace(AS);
    return (*AddrSpaceMap)[AS];
  };
  std::optional<unsigned> TA = ToTarget(A), TB = ToTarget(B);
  if (!TA || !TB)
    return false;
  using llvm::PISAAS::AddressSpace;
  return *TA == static_cast<unsigned>(AddressSpace::GENERIC) &&
         *TB <= static_cast<unsigned>(AddressSpace::PRIVATE);
}

void PISATargetInfo::setAuxTarget(const TargetInfo *Aux) {
  assert(Aux && "Cannot invoke setAuxTarget without a valid auxiliary target");
  assert(PointerWidth == Aux->getPointerWidth(LangAS::Default) &&
         "PISA requires a 64-bit host");
  // Match the host type layout so that types shared between host and device
  // (e.g. SYCL kernel arguments) agree. Keep the device's own long double and
  // __float128 representation; the device does not support x87/fp128.
  auto SaveLongDoubleFormat = LongDoubleFormat;
  auto SaveLongDoubleWidth = LongDoubleWidth;
  auto SaveLongDoubleAlign = LongDoubleAlign;
  auto SaveFloat128Format = Float128Format;
  copyAuxTarget(Aux);
  LongDoubleFormat = SaveLongDoubleFormat;
  LongDoubleWidth = SaveLongDoubleWidth;
  LongDoubleAlign = SaveLongDoubleAlign;
  Float128Format = SaveFloat128Format;
  // Accept host-only builtin types during device compilation of host code.
  if (Aux->hasFloat128Type()) {
    HasFloat128 = true;
    Float128Format = DoubleFormat;
  }
}
