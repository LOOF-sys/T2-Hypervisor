#include <ntifs.h>
#include <windef.h>
#include <ntstrsafe.h>
#include <initguid.h>
#include <wdm.h>

#if (!defined CPP_COMPATABILITY)
#include "source.hpp"
#endif

#define ExitThread(Code) PsTerminateSystemThread(Code);

// asm functions
extern "C" int __stdcall enable_vmx(PVOID VmxOnRegion);
extern "C" void DebugBreakpoint(LPCSTR Reason);
extern "C" int set_vmcs(PVOID ControlStructure);
extern "C" int remove_vmcs(PVOID ControlStructure);
extern "C" PVOID get_vmcs();
extern "C" bool start_vm();
extern "C" uint64_t readvmxbasic();
extern "C" uint8_t getphysicaladdresswidth();
extern "C" void getidt(PDESCRIPTOR_TABLE_REGISTER IDT);
extern "C" bool supportsx2apic();
extern "C" void disable_interrupts();
extern "C" void enable_interrupts();
extern "C" uint64_t __readrsp();
extern "C" uint8_t get_apic_id();
extern "C" void return_routine();
extern "C" void getgdt(PDESCRIPTOR_TABLE_REGISTER GDT);
extern "C" SEGMENT_SELECTOR getldtselector();
extern "C" SEGMENT_SELECTOR __readcs();
extern "C" SEGMENT_SELECTOR __readds();
extern "C" SEGMENT_SELECTOR __reades();
extern "C" SEGMENT_SELECTOR __readfs();
extern "C" SEGMENT_SELECTOR __readgs();
extern "C" SEGMENT_SELECTOR __readss();
extern "C" SEGMENT_SELECTOR __readtr();
extern "C" uint64_t ipi_entry(PVOID);
extern "C" bool is_x2apic_enabled();
extern "C" void setvirtipi(PVOID VirtualizeIpiRoutine);
extern "C" bool is_apic_enabled();
extern "C" uint32_t get_xapic_id();
extern "C" bool obtain_lock(PBYTE SpinLock);
extern "C" void enter_spin_wait(PBYTE SpinLock);
extern "C" uint64_t check_performance_monitoring_version();
extern "C" void emulate_vmlaunch(uint64_t RIP, uint64_t RSP);
extern "C" uint64_t change_irql(uint64_t IRQL);
extern "C" uint64_t __cpuid__(uint64_t rax, uint64_t* rbx, uint64_t* rcx, uint64_t* rdx);
extern "C" uint64_t _getsec(uint64_t rax, uint64_t* rbx, uint64_t* rcx);
extern "C" void _invd();
extern "C" void __crash_with_code__(uint64_t rax);
extern "C" void _throw_dbg_exception_(void* stack, uint64_t code);
extern "C" void _fake_vm_entry();
void mbstowcs(wchar_t* Destination, const char* Source, uintptr_t length);
void wcstombs(char* Destination, wchar_t* Source, uintptr_t length);
uintptr_t wstrlen(wchar_t* string);
uintptr_t strlen(const char* string);

// defined functions in cpp
void DeallocateAllDriverMemory();
bool InitalizeGlobalMemoryTables();
PVOID AllocateMemory(POOL_TYPE AllocationProtect, uint64_t Size);
DETAILED_MEMORY AllocateAlignedMemory(POOL_TYPE AllocationProtect, uint64_t Size, uint64_t AlignTo = 0x1000, INITALIZE_WITH_REFERENCE InitalizeWithReference = { false, AT_VIRTUAL, 0x1000 });
DETAILED_MEMORY AllocateContiguousAlignedMemory(uint64_t Size, uint64_t AlignTo = 0x1000, INITALIZE_WITH_REFERENCE InitalizeWithReference = { false, AT_VIRTUAL, 0x1000 });
PVOID GetPhysicalAddressFromVirtual(PVOID VirtualAddress);
NTSTATUS CreateThread(PHANDLE Thread, KSTART_ROUTINE EntryPoint, PVOID Arguments);
PVOID ToCanocialVirtualAddress(PVOID VirtualAddress, uint64_t AddressBitSize = 48);
PVOID ToNonCanonicalVirtualAddress(PVOID VirtualAddress, uint64_t AddressBitSize = 48);
bool InitalizeApicIdTable();
void AddToApicIdTable(uint32_t ApicId);
uint64_t GetApicIdTableSize();
DESCRIPTOR_TABLE_REGISTER GetLocalDescriptorTable(void** GDT, uint16_t Selector);
GDT_SEGMENT_REGISTER GetSegmentRegister(SEGMENT_SELECTOR Selector);
PSEGMENT_DESCRIPTOR GetSegmentDescriptor(SEGMENT_SELECTOR Selector);
GDT_SEGMENT_REGISTER GetTaskRegister();
bool ObtainLock(PKSPIN_LOCK LockVariable);
void AcquireSpinLock(PKSPIN_LOCK LockVariable);
void ReleaseSpinLock(PKSPIN_LOCK LockVariable);
PAPIC_ID GetApicIdTable();
bool SetupVmxPointerTable();
void AddToVmxPointerTable(VMX_POINTER_TABLE_ENTRY Entry);
VMX_POINTER_TABLE_ENTRY GetVmxPointerTableEntry(uint32_t ApicId);
void CheckVmcsFailureReason(PVM_CONTROL_STRUCTURE Vmcs);
void AutoSetupVMCSField(uint32_t MSRCode, uint32_t* Field);
void AutoSetupVMCSField(uint32_t MSRCode, uint64_t* Field);
bool SetControlInControls(uint32_t* Controls, uint32_t Field, uint64_t MSRCode);
void AnalyzeControls32(uint64_t MSRCode, bool PrintAsNormal = false);
uint64_t ControlRegisterSetReservedBits(uint64_t ControlRegister, uint64_t MSR0, uint64_t MSR1);
void SanitizeSelectorForVmx(SEGMENT_SELECTOR* Selector);
void FullVmxDump();
void __stdcall LogAndCrash(...);
template <typename WantedType, typename TargetType>
__forceinline WantedType ReferenceAsNewType(TargetType PointerToData)
{
	return *(WantedType*)(PointerToData);
}