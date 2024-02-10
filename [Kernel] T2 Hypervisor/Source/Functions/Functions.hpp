#include <ntifs.h>
#include <windef.h>
#include <ntstrsafe.h>
#include <initguid.h>
#include <wdm.h>

#if (!defined CPP_COMPATABILITY)
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned long uint32_t;
typedef unsigned long long uint64_t;
typedef char int8_t;
typedef short int16_t;
typedef long int32_t;
typedef long long int64_t;
typedef struct VM_CONTROL_STRUCTURE* PVM_CONTROL_STRUCTURE;
typedef struct SEGMENT_SELECTOR* PSEGMENT_SELECTOR;
#define CPP_COMPATABILITY
#endif

#define ExitThread(Code) PsTerminateSystemThread(Code);

namespace Functions
{
	// asm functions
	extern "C" int enable_vmx(PVOID VmxOnRegion);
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
	void mbstowcs(wchar_t* Destination, const char* Source, uintptr_t length);
	void wcstombs(char* Destination, wchar_t* Source, uintptr_t length);
	uintptr_t wstrlen(wchar_t* string);
	uintptr_t strlen(const char* string);
	void DeallocateAllDriverMemory();
	bool InitalizeGlobalMemoryTables();
	PVOID AllocateMemory(POOL_TYPE AllocationProtect, uint64_t Size);
	DETAILED_MEMORY AllocateAlignedMemory(POOL_TYPE AllocationProtect, uint64_t Size, uint64_t AlignTo = 0x1000, INITALIZE_WITH_REFERENCE InitalizeWithReference = { false, AT_VIRTUAL, 0x1000 });
	DETAILED_MEMORY AllocateContiguousAlignedMemory(uint64_t Size, uint64_t AlignTo = 0x1000, INITALIZE_WITH_REFERENCE InitalizeWithReference = { false, AT_VIRTUAL, 0x1000 });
	PVOID GetPhysicalAddressFromVirtual(PVOID VirtualAddress);
	void InitalizeVmControlStructure(PVM_CONTROL_STRUCTURE ControlStructure);
	uint64_t ReadVMCS(VM_OPERAND_ENCODING_FIELD EncodingField);
	NTSTATUS CreateThread(PHANDLE Thread, KSTART_ROUTINE EntryPoint, PVOID Arguments);
	PVOID ToCanocialVirtualAddress(PVOID VirtualAddress, uint64_t AddressBitSize = 48);
	PVOID ToNonCanonicalVirtualAddress(PVOID VirtualAddress, uint64_t AddressBitSize = 48);
	bool InitalizeApicIdTable();
	bool* GetApicIdTable();
}