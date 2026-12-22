// SPDX-License-Identifier: GPL-2.0-or-later
// What LLVM's process-bound units give the libraries the AIR compiler links:
// the image has no signals, no processes and no difference of text from binary,
// reads no profiles and parses no assembly. Each entry stands for a unit that
// would pull in a file format or a code generator the compiler never runs.
#include "llvm/TargetParser/Triple.h"
#include "llvm/CodeGen/AssignmentTrackingAnalysis.h"
#include "llvm/CodeGen/Passes.h"
#include "llvm/ExecutionEngine/JITEventListener.h"
#include "llvm/IR/Module.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Object/IRSymtab.h"
#include "llvm/Object/ModuleSymbolTable.h"
#include "llvm/ProfileData/InstrProfReader.h"
#include "llvm/Support/CrashRecoveryContext.h"
#include "llvm/Support/DynamicLibrary.h"
#include "llvm/Support/Errc.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/Memory.h"
#include "llvm/Support/Program.h"
#include "llvm/Support/Signals.h"
#include "llvm/TargetParser/PPCTargetParser.h"
#include "llvm/TargetParser/RISCVISAInfo.h"
#include "llvm/TargetParser/RISCVTargetParser.h"
#include <setu/host.h>
#include <system_error>

using namespace llvm;

namespace llvm {
void initSignalsOptions();
}

void llvm::initSignalsOptions() {}

void sys::RunInterruptHandlers() {}

bool sys::RemoveFileOnSignal(StringRef, std::string *)
{
	return false;
}

void sys::DontRemoveFileOnSignal(StringRef) {}

std::error_code sys::ChangeStdinMode(fs::OpenFlags)
{
	return {};
}

std::error_code sys::ChangeStdoutMode(fs::OpenFlags)
{
	return {};
}

ErrorOr<std::string> sys::findProgramByName(StringRef, ArrayRef<StringRef>)
{
	return errc::no_such_file_or_directory;
}

int sys::ExecuteAndWait(StringRef, ArrayRef<StringRef>, std::optional<ArrayRef<StringRef>>,
			ArrayRef<std::optional<StringRef>>, unsigned, unsigned, std::string *message,
			bool *failed, std::optional<ProcessStatistics> *, BitVector *)
{
	if (message)
		*message = "the image runs no processes";
	if (failed)
		*failed = true;
	return -1;
}

sys::ProcessInfo::ProcessInfo() : Pid(0), Process(0), ReturnCode(0) {}

sys::ProcessInfo sys::ExecuteNoWait(StringRef, ArrayRef<StringRef>, std::optional<ArrayRef<StringRef>>,
				    ArrayRef<std::optional<StringRef>>, unsigned, std::string *message,
				    bool *failed, BitVector *, bool)
{
	if (message)
		*message = "the image runs no processes";
	if (failed)
		*failed = true;
	return {};
}

CrashRecoveryContext *CrashRecoveryContext::GetCurrent()
{
	return nullptr;
}

void CrashRecoveryContext::HandleExit(int)
{
	setu_libc_fatal("LLVM exited");
}

/* AIR has no inline assembly; a module that did would need a target's parser. */
void ModuleSymbolTable::CollectAsmSymvers(const Module &module,
					  function_ref<void(StringRef, StringRef)>)
{
	if (!module.getModuleInlineAsm().empty())
		report_fatal_error("module assembly in AIR");
}

/* The bitcode writer's symbol table serves linkers of bitcode files, and LLVM
 * writes a module without one when this declines. */
Error irsymtab::build(ArrayRef<Module *>, SmallVector<char, 0> &, StringTableBuilder &,
		      BumpPtrAllocator &)
{
	return createStringError(errc::not_supported, "the image writes no symbol tables");
}

/* The writer asks this only of a module with assembly. */
#if !LLVM_HAS_X86_TARGET
const Target *TargetRegistry::lookupTarget(const Triple &, std::string &error)
{
	error = "the program has no targets";
	return nullptr;
}
#endif

Expected<std::unique_ptr<InstrProfReader>>
InstrProfReader::create(const Twine &, vfs::FileSystem &, const InstrProfCorrelator *,
			const object::BuildIDFetcher *, InstrProfCorrelator::ProfCorrelatorKind,
			std::function<void(Error)>)
{
	return createStringError(errc::not_supported, "the image reads no profiles");
}

void InstrProfReader::accumulateCounts(CountSumOrPercent &, bool)
{
	report_fatal_error("the image reads no profiles");
}

/* The JIT's target registry names every target, but the image's LLVM holds
 * X86 alone: PPC keeps its CPU names as given, and RISC-V parses nothing. */
StringRef PPC::normalizeCPUName(StringRef name)
{
	return name;
}

Expected<std::unique_ptr<RISCVISAInfo>> RISCVISAInfo::parseNormalizedArchString(StringRef)
{
	return createStringError(errc::not_supported, "the image has no RISC-V target");
}

std::vector<std::string> RISCVISAInfo::toFeatures(bool, bool) const
{
	report_fatal_error("a RISC-V ISA in AIR");
}

/* Value tracking asks this of RISC-V's intrinsics alone. */
unsigned RISCVVType::getSEWLMULRatio(unsigned, VLMUL)
{
	report_fatal_error("a RISC-V vector type in AIR");
}

/* The image loads no dynamic libraries: every symbol the JIT resolves is
 * already linked into it, through `SearchForAddressOfSymbol` above. */
namespace llvm::sys {
char DynamicLibrary::Invalid;

DynamicLibrary DynamicLibrary::getPermanentLibrary(const char *, std::string *error)
{
	if (error)
		*error = "the image loads no dynamic libraries";
	return DynamicLibrary();
}

void *DynamicLibrary::SearchForAddressOfSymbol(const char *)
{
	return nullptr;
}
} // namespace llvm::sys

namespace llvm {
/* The image keeps debug information in the old DBG_VALUE form: no debug
 * location list is built for a JITed module it would describe. */
bool debuginfoShouldUseDebugInstrRef(const Triple &)
{
	return false;
}

/* Pass registration for the passes the image never runs, and no GDB JIT
 * interface for the one listener that would register modules with a
 * debugger. */
char AssignmentTrackingAnalysis::ID = 0;
AnalysisKey DebugAssignmentTrackingAnalysis::Key;
static char live_debug_values_id;
char &LiveDebugValuesID = live_debug_values_id;

void initializeAssignmentTrackingAnalysisPass(PassRegistry &) {}
void initializeLiveDebugValuesLegacyPass(PassRegistry &) {}

JITEventListener *JITEventListener::createGDBRegistrationListener()
{
	return nullptr;
}
} // namespace llvm

/* Executable memory for the JIT, from the image's heap. The firmware's pages
 * are executable as it hands them out (no W^X split here), so a block needs no
 * separate permission change, and x86 reads its instruction stream coherently. */
namespace llvm::sys {
namespace {
constexpr std::size_t PAGE = 4096;
}

MemoryBlock Memory::allocateMappedMemory(std::size_t bytes, const MemoryBlock *,
					 unsigned, std::error_code &error)
{
	error.clear();
	if (bytes == 0)
		return MemoryBlock();
	std::size_t rounded = (bytes + PAGE - 1) & ~(PAGE - 1);
	void *memory = aligned_alloc(PAGE, rounded);
	if (!memory) {
		error = std::make_error_code(std::errc::not_enough_memory);
		return MemoryBlock();
	}
	return MemoryBlock(memory, rounded);
}

std::error_code Memory::releaseMappedMemory(MemoryBlock &block)
{
	free(block.base());
	block = MemoryBlock();
	return {};
}

std::error_code Memory::protectMappedMemory(const MemoryBlock &, unsigned)
{
	return {};
}

void Memory::InvalidateInstructionCache(const void *, std::size_t) {}
} // namespace llvm::sys
