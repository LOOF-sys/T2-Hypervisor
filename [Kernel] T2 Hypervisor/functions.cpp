#include "source.hpp"

#define DriverDirectory(drivername) "\\SystemRoot\\System32\\drivers\\"##drivername
#define DriverDirectoryA(drivername) "\\SystemRoot\\System32\\drivers\\"##drivername
#define DriverDirectoryW(drivername) L"\\SystemRoot\\System32\\drivers\\"##drivername
#define InitalizeReferenceInDetailedMemory(Target, DetailedMemory) Target.Reference.VirtualAddress = DetailedMemory.VirtualAddress; Target.Reference.PhysicalAddress = DetailedMemory.PhysicalAddress; Target.Reference.AlignedVirtualAddr = DetailedMemory.AlignedVirtualAddr; Target.Reference.AlignedPhysicalAddr = DetailedMemory.AlignedPhysicalAddr
#define ExitThread(Code) PsTerminateSystemThread(Code);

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
extern "C" SEGMENT_SELECTOR __readcs();
extern "C" SEGMENT_SELECTOR __readds();
extern "C" SEGMENT_SELECTOR __reades();
extern "C" SEGMENT_SELECTOR __readfs();
extern "C" SEGMENT_SELECTOR __readgs();
extern "C" SEGMENT_SELECTOR __readss();
extern "C" SEGMENT_SELECTOR __readtr();
extern "C" bool obtain_lock(PBYTE SpinLock);
extern "C" void enter_spin_wait(PBYTE SpinLock);

constexpr uint64_t GlobalMemoryTablesSize = sizeof(PVOID) * 4096;
uint64_t GlobalPoolsTableIndex = 0;
uint64_t GlobalContiguousMemoryTableIndex = 0;
void** GlobalPoolsTable = {};
void** GlobalContiguousMemoryTable = {};
PAPIC_ID ApicIdTable = {};
uint64_t ApicIdIdx = 0;
bool Allocating = false;
KSPIN_LOCK ApicSpinLock = false;

// vmx globals
PVMX_POINTER_TABLE_ENTRY VmxPointerTable = {};
uint64_t VmxPointerTableIdx = 0;
KSPIN_LOCK VmxSpinLock = false;

bool InitalizeGlobalMemoryTables()
{
	GlobalPoolsTable = (void**)ExAllocatePool(NonPagedPool, GlobalMemoryTablesSize);
	if (!GlobalPoolsTable) return false;
	GlobalContiguousMemoryTable = (void**)((uint64_t)GlobalPoolsTable + (GlobalMemoryTablesSize / 2));
	return true;
}

void RegisterMemoryPool(PVOID VirtualAddress)
{
	if (!GlobalPoolsTable)
	{
		KernelPrint("[WARNING]: FORGETTING TO INITALIZE THE GLOBAL MEMORY TABLES, NON-RELIABLE AUTO INITALIZATION HAS SAVED YOU FROM BSOD\n");
		InitalizeGlobalMemoryTables();
	}
	GlobalPoolsTable[GlobalPoolsTableIndex++] = VirtualAddress;
}

void RegisterContiguousMemory(PVOID VirtualAddress)
{
	if (!GlobalContiguousMemoryTable)
	{
		KernelPrint("[WARNING]: FORGETTING TO INITALIZE THE GLOBAL MEMORY TABLES, NON-RELIABLE AUTO INITALIZATION HAS SAVED YOU FROM BSOD\n");
		InitalizeGlobalMemoryTables();
	}
	while (Allocating) {}
	Allocating = true;
	GlobalContiguousMemoryTable[GlobalContiguousMemoryTableIndex++] = VirtualAddress;
	Allocating = false;
}

void DeallocateAllDriverMemory()
{
	if (!GlobalPoolsTableIndex && !GlobalContiguousMemoryTableIndex)
	{
		ExFreePool(GlobalPoolsTable);
		return;
	}

	for (uint64_t i = (GlobalPoolsTableIndex - 1); i > 0; i--)
	{
		if (i > GlobalPoolsTableIndex) break;
		ExFreePool(GlobalPoolsTable[i]);
		if (i == 0) break;
	}

	for (uint64_t i = (GlobalContiguousMemoryTableIndex - 1); i > 0; i--)
	{
		if (i > GlobalContiguousMemoryTableIndex) break;
		MmFreeContiguousMemory(GlobalContiguousMemoryTable[i]);
		if (i == 0) break;
	}

	ExFreePool(GlobalPoolsTable); // reason we only free this one is because this is the base page (both tables are linked to the same page)
}

void mbstowcs(wchar_t* Destination, const char* Source, uintptr_t length)
{
	for (uint64_t i = 0; i < length; i++) Destination[i] = Source[i];
}

// wide character string to multi-byte string
void wcstombs(char* Destination, wchar_t* Source, uintptr_t length)
{
	for (uint64_t i = 0; i < length; i++) Destination[i] = (Source[i] & 0xFF);
}

uintptr_t wstrlen(wchar_t* string)
{
	for (uint64_t i = 0; i < 0x10000; i++) if (!string[i]) return i;
	return 0x10000;
}

uintptr_t strlen(const char* string)
{
	for (uint64_t i = 0; i < 0x10000; i++) if (!string[i]) return i;
	return 0x10000;
}

PVOID AllocateMemory(POOL_TYPE AllocationProtect, uint64_t Size)
{
	PVOID Address = ExAllocatePool(AllocationProtect, Size);
	if (!Address) return nullptr;
	RtlZeroMemory(Address, Size);
	RegisterMemoryPool(Address);
	return Address;
}

/*
* allocates alighned
*/
DETAILED_MEMORY AllocateAlignedMemory(POOL_TYPE AllocationProtect, uint64_t Size, uint64_t AlignTo, INITALIZE_WITH_REFERENCE InitalizeWithReference)
{
	// allocate the pages with windows and clear them
	PVOID Address = ExAllocatePool(AllocationProtect, Size + AlignTo);
	if (!Address) return {};
	RtlZeroMemory(Address, Size + AlignTo);
	RegisterMemoryPool(Address);

	// align the main allocation to the desired alignment
	DETAILED_MEMORY DetailedMemory = {};
	DetailedMemory.VirtualAddress = Address;
	Address = (PVOID)((uint64_t)Address + AlignTo);
	Address = (PVOID)((uint64_t)Address & (~AlignTo)); // align to boundary
	DetailedMemory.AlignedVirtualAddr = Address;

	if (InitalizeWithReference.Enabled)
	{
		// allocate memory and create detailed mem for usage
		DETAILED_MEMORY ReferenceToTargetPool = {};
		Address = ExAllocatePool(NonPagedPool, 0x2000);
		if (!Address) return DetailedMemory;

		// clear any old data still in the pages and register it with the drivers paging system
		RtlZeroMemory(Address, 0x2000);
		RegisterMemoryPool(Address);
		ReferenceToTargetPool.VirtualAddress = Address;

		// align pages to a 4k boundary (this is aligned to 4kb specifically because its used a reference and its for the cpu sake)
		Address = (PVOID)((uint64_t)Address + 0x1000);
		Address = (PVOID)((uint64_t)Address & (~0x1000));
		ReferenceToTargetPool.AlignedVirtualAddr = Address;

		// setup the detailed memory info for usage in VMX or some sorts
		*(void**)(ReferenceToTargetPool.AlignedVirtualAddr) = DetailedMemory.AlignedVirtualAddr;
		InitalizeReferenceInDetailedMemory(DetailedMemory, ReferenceToTargetPool);
	}

	return DetailedMemory;
}

bool ObtainLock(PKSPIN_LOCK LockVariable)
{
	return obtain_lock((PBYTE)&LockVariable);
}

void AcquireSpinLock(PKSPIN_LOCK LockVariable)
{
	return enter_spin_wait((PBYTE)LockVariable);
}

void ReleaseSpinLock(PKSPIN_LOCK LockVariable)
{
	*LockVariable = 0;
}

/* allocates physical memory with the added options of making a reference to it for VMX purposes
* adds the allocated pages to an array located in the driver to be deallocated at the end of the drivers execution
*/
DETAILED_MEMORY AllocateContiguousAlignedMemory(uint64_t Size, uint64_t AlignTo, INITALIZE_WITH_REFERENCE InitalizeWithReference)
{
	if (!Size) return {};
	PHYSICAL_ADDRESS MaxPhysicalAddress = {};
	MaxPhysicalAddress.QuadPart = MAXULONG64;
	// allocate the physical memory and get its virtual address and add the alignment value to the total allocation size so that we can align it properly, then clear its memory contents and register it with the global memory tables
	PVOID VirtualAddress = MmAllocateContiguousMemory(Size + AlignTo, MaxPhysicalAddress);
	if (!VirtualAddress) return {};
	RtlZeroMemory(VirtualAddress, Size + AlignTo);
	RegisterContiguousMemory(VirtualAddress);

	// initalize the detail mem structure to return to the user
	DETAILED_MEMORY DetailedMemory = {};
	DetailedMemory.VirtualAddress = VirtualAddress; // virtual address of the contiguous memory (mainly used for deallocation)
	VirtualAddress = (PVOID)((uint64_t)VirtualAddress + AlignTo); // add the alignment value so that we go past the resulting aligned virtual address
	VirtualAddress = (PVOID)((uint64_t)VirtualAddress & (~AlignTo)); // align the virtual address by inverting the alignment bits and and'ing it with the virtual address
	DetailedMemory.AlignedVirtualAddr = VirtualAddress; // aligned virtual address thats used for operations
	DetailedMemory.PhysicalAddress = (PVOID)MmGetPhysicalAddress(DetailedMemory.AlignedVirtualAddr).QuadPart; // physical address bits 0:11 corrospond to the virtual address so the alignment effects the physical address

	if (InitalizeWithReference.Enabled) // used if we need a reference to the aligned virtual or physical address we just allocated above
	{
		// create detailed memory structure to store all info in, then allocate a page with the size of a pointer + any alignment specified and retrieve its virtual address, then zero out all of its contents
		DETAILED_MEMORY ReferenceToTargetPool = {};
		VirtualAddress = ExAllocatePool(NonPagedPool, sizeof(PVOID) + InitalizeWithReference.Alignment);
		if (!VirtualAddress) return DetailedMemory;
		RtlZeroMemory(VirtualAddress, sizeof(PVOID) + InitalizeWithReference.Alignment);

		// add memory to the global pages for the full deallocation process to function
		RegisterMemoryPool(VirtualAddress);

		// set the virtual address of the detailed memory to the virtual address of the page we allocated above
		ReferenceToTargetPool.VirtualAddress = VirtualAddress;

		// align the virtual address to the specified alignment value and set it in the detailed memory struct as the Aligned Virtual Address
		VirtualAddress = (PVOID)((uint64_t)VirtualAddress + InitalizeWithReference.Alignment);
		VirtualAddress = (PVOID)((uint64_t)VirtualAddress & (~InitalizeWithReference.Alignment));
		ReferenceToTargetPool.AlignedVirtualAddr = VirtualAddress;

		// check if the address type (the address type of what this reference will point to) is physical or virtual
		if (InitalizeWithReference.AddressType == AT_VIRTUAL) *(void**)(ReferenceToTargetPool.AlignedVirtualAddr) = DetailedMemory.AlignedVirtualAddr;
		else if (InitalizeWithReference.AddressType == AT_PHYSICAL) *(void**)(ReferenceToTargetPool.AlignedVirtualAddr) = DetailedMemory.PhysicalAddress;
		InitalizeReferenceInDetailedMemory(DetailedMemory, ReferenceToTargetPool);
	}

	return DetailedMemory;
}

PVOID GetPhysicalAddressFromVirtual(PVOID VirtualAddress)
{
	return (PVOID)MmGetPhysicalAddress(VirtualAddress).QuadPart;
}

void AnalyzeControls32(uint64_t MSRCode, bool PrintAsNormal = false)
{
	uint64_t MSR = __readmsr(MSRCode);
	uint32_t Lower = LOWER_QWORD(MSR); // controls all to be set to zero
	uint32_t Upper = UPPER_QWORD(MSR); // controls all to be set to one
	BitSpecificInt32 LowerBits = Lower;
	BitSpecificInt32 UpperBits = Upper;
	KernelPrint("MSR 0x%08x\nLower: ", (int)MSRCode);
	if (!PrintAsNormal) for (uint8_t i = 0; i < 32; i++) KernelPrint("%lu", LowerBits[i]); else KernelPrint("%lu", Lower);
	KernelPrint("\nUpper: ");
	if (!PrintAsNormal) for (uint8_t i = 0; i < 32; i++) KernelPrint("%lu", UpperBits[i]); else KernelPrint("%lu", Upper);
	KernelPrint("\n");
}

bool IsControlSupported(uint32_t Field, uint64_t MSRCode)
{
	uint64_t MSR = __readmsr(MSRCode);
	uint32_t Lower = LOWER_QWORD(MSR);
	uint32_t Upper = UPPER_QWORD(MSR);
	return (!(Field & Lower) && (Field & Upper));
}

// Lower = all zero settings
// Upper = all 1 settings
bool SetControlInControls(uint32_t* Controls, uint32_t Field, uint64_t MSRCode)
{
	uint64_t MSR = __readmsr(MSRCode);
	uint32_t Lower = LOWER_QWORD(MSR);
	uint32_t Upper = UPPER_QWORD(MSR);
	uint32_t PreControls = *Controls;
	*Controls = (*Controls | ((!(Field & Lower) && (Field & Upper)) ? Field : 0));
	return (!(Field & Lower) && (Field & Upper));
}

void AutoSetupVMCSField(uint32_t MSRCode, uint64_t* Field)
{
	uint32_t ReturnValue = __readmsr(MSRCode);
	memcpy(Field, &ReturnValue, sizeof(ReturnValue));
}

void AutoSetupVMCSField(uint32_t MSRCode, uint32_t* Field)
{
	uint64_t BitIndicators = __readmsr(MSRCode);
	uint32_t Upper = UPPER_QWORD(BitIndicators);
	uint32_t Lower = LOWER_QWORD(BitIndicators);
	uint32_t ReturnValue = Lower & Upper;
	memcpy(Field, &ReturnValue, sizeof(ReturnValue));
}

uint64_t ControlRegisterSetReservedBits(uint64_t ControlRegister, uint64_t MSR0, uint64_t MSR1)
{
	BitSpecificInt64 ControlRegisterBits = ControlRegister;
	BitSpecificInt64 MSR0Value = __readmsr(MSR0);
	BitSpecificInt64 MSR1Value = __readmsr(MSR1);
	for (uint8_t i = 0; i < 64; i++)
	{
		if (!MSR0Value[i] && MSR1Value[i]) continue; // non restricted bit
		if (!MSR0Value[i] && !MSR1Value[i])
		{
			ControlRegisterBits.setbit(i, false);
			continue;
		}
		if (MSR0Value[i] && MSR1Value[i])
		{
			ControlRegisterBits.setbit(i, true);
			continue;
		}
	}
	return ControlRegisterBits.value();
}

NTSTATUS CreateThread(PHANDLE Thread, KSTART_ROUTINE EntryPoint, PVOID Arguments)
{
	OBJECT_ATTRIBUTES ObjectAttributes;
	ObjectAttributes.Attributes = OBJ_KERNEL_HANDLE;
	return PsCreateSystemThread(Thread, DELETE | READ_CONTROL | SYNCHRONIZE | WRITE_DAC | WRITE_OWNER, NULL, NULL, NULL, EntryPoint, Arguments);
}

PVOID ToCanocialVirtualAddress(PVOID VirtualAddress, uint64_t AddressBitSize)
{
	if (((uint64_t)VirtualAddress & ((uint64_t)1 << (AddressBitSize - 1)))) return (PVOID)((uint64_t)VirtualAddress | 0xFFFF000000000000); // 1
	return (PVOID)((uint64_t)VirtualAddress & (ULLONG_MAX >> ((sizeof(VirtualAddress) * 8) - AddressBitSize))); // 0
}

PVOID ToNonCanonicalVirtualAddress(PVOID VirtualAddress, uint64_t AddressBitSize)
{
	return (PVOID)((uint64_t)VirtualAddress & (ULLONG_MAX >> ((sizeof(VirtualAddress) * 8) - AddressBitSize)));
}

void GetIdt(PDESCRIPTOR_TABLE_REGISTER IDT)
{
	if (!IDT)
	{
		IDT = (PDESCRIPTOR_TABLE_REGISTER)AllocateMemory(NonPagedPool, sizeof(DESCRIPTOR_TABLE_REGISTER));
		if (!IDT)
		{
			KernelPrint("Failed to get IDT [1]\n");
			return;
		}
		getidt(IDT);
		KernelPrint("IDT Info: {\n     BaseAddress: %p\n     Limit: %ul\n}\n", (PVOID)IDT->BaseAddress, (uint32_t)IDT->Limit);
	}

	getidt(IDT);
}

void AeGetIdt(PDESCRIPTOR_TABLE_REGISTER IDT)
{
	if (!IDT)
	{
		IDT = (PDESCRIPTOR_TABLE_REGISTER)AllocateMemory(NonPagedPool, sizeof(DESCRIPTOR_TABLE_REGISTER));
		if (!IDT)
		{
			KernelPrint("Failed to get IDT [1]\n");
			return;
		}
		getidt(IDT);
		KernelPrint("IDT Info: {\n     BaseAddress: %p\n     Limit: %ul\n}\n", (PVOID)IDT->BaseAddress, (uint32_t)IDT->Limit);
		ExitThread(0);
		return;
	}

	getidt(IDT);
	ExitThread(0);
}

bool InitalizeApicIdTable()
{
	ApicIdTable = (PAPIC_ID)AllocateAlignedMemory(NonPagedPool, 0x1000, 0x1000, { false, AT_VIRTUAL, 0x1000 }).AlignedVirtualAddr;
	if (!ApicIdTable) return false;
	return true;
}

PAPIC_ID GetApicIdTable()
{
	return ApicIdTable;
}

uint64_t GetApicIdTableSize()
{
	return ApicIdIdx;
}

// create a spinlock system to increment the value and index every entry of each processor into the Apic Id Table
void AddToApicIdTable(uint32_t ApicId)
{
	AcquireSpinLock(&ApicSpinLock);
	ApicIdTable[ApicIdIdx] = { ApicId };
	++ApicIdIdx;
	ReleaseSpinLock(&ApicSpinLock);
}

DESCRIPTOR_TABLE_REGISTER GetLocalDescriptorTable(void** GDT, uint16_t Selector)
{
	DESCRIPTOR_TABLE_REGISTER LDT = {};
	auto LDTDescriptor = (PLDT_DESCRIPTOR)&GDT[Selector];

	uint64_t BaseAddress = (LDTDescriptor->BaseAddressLower24 | (LDTDescriptor->BaseAddressUpper40 << 24));
	uint64_t Limit = (LDTDescriptor->SegmentLimit | (LDTDescriptor->SegementLimitUpper4 << 16));
	LDT.BaseAddress = BaseAddress;
	LDT.Limit = Limit;
	return LDT;
}

GDT_SEGMENT_REGISTER GetTaskRegister()
{
	// get the task register selector then the GDT info
	SEGMENT_SELECTOR Selector = __readtr();
	DESCRIPTOR_TABLE_REGISTER GDT = {}, LDT = {};
	getgdt(&GDT);

	// setup for easier usage
	auto GDTBaseAddress = (uint64_t*)GDT.BaseAddress;
	PTSS_DESCRIPTOR TSSDescriptor = {};
	if (!Selector.TableIndicator)
	{
		// automatically fill in the TSSDescriptor with the contents of the GDT index
		TSSDescriptor = (PTSS_DESCRIPTOR)&GDTBaseAddress[Selector.Selector];
	}
	else
	{
		LDT = GetLocalDescriptorTable((void**)&GDT, getldtselector().Selector);
		auto LDTBaseAddress = (uint64_t*)LDT.BaseAddress;
		TSSDescriptor = (PTSS_DESCRIPTOR)&LDTBaseAddress[Selector.Selector];
	}

	//KernelPrint("%p, %p, %p\n", TSSDescriptor->BaseAddressLower24, TSSDescriptor->BaseAddressUpper40Low8, TSSDescriptor->BaseAddressUpper32);

	// convert to usable struct then return
	uint64_t TSSDescriptorLow64 = *(uint64_t*)TSSDescriptor;
	GDT_SEGMENT_REGISTER Converted = {};
	Converted.AccessRights = (TSSDescriptorLow64 & 0xFFFF0000000000) >> 40;
	Converted.SegmentLimit = TSSDescriptorLow64 & 0xFFFF;
	Converted.Selector = Selector;
	Converted.BaseAddress = (TSSDescriptor->BaseAddressLower24 | (TSSDescriptor->BaseAddressUpper40Low8 << 24) | (TSSDescriptor->BaseAddressUpper32 << 32));
	return Converted;
}

GDT_SEGMENT_REGISTER GetSegmentRegister(SEGMENT_SELECTOR Selector)
{
	DESCRIPTOR_TABLE_REGISTER GDT = {}, LDT = {};
	getgdt(&GDT);

	uint64_t RawDescriptor = 0;
	PSEGMENT_DESCRIPTOR Descriptor = {};
	if (!getldtselector().Selector) // LDT is disabled, therefore can only be in the gdt
	{
		LDT = GetLocalDescriptorTable((void**)GDT.BaseAddress, getldtselector().Selector);
		Descriptor = (!Selector.TableIndicator ? (PSEGMENT_DESCRIPTOR) & ((void**)GDT.BaseAddress)[Selector.Selector] : (PSEGMENT_DESCRIPTOR) & ((void**)LDT.BaseAddress)[Selector.Selector]);
		RawDescriptor = (!Selector.TableIndicator ? ((uint64_t*)GDT.BaseAddress)[Selector.Selector] : ((uint64_t*)LDT.BaseAddress)[Selector.Selector]);
	}
	else
	{
		Descriptor = (PSEGMENT_DESCRIPTOR) & ((void**)GDT.BaseAddress)[Selector.Selector]; // GDT
		RawDescriptor = ((uint64_t*)GDT.BaseAddress)[Selector.Selector];
	}

	GDT_SEGMENT_REGISTER SegmentRegister = {};
	SegmentRegister.Selector = Selector;
	SegmentRegister.BaseAddress = (Descriptor->BaseAddressLower24 | (Descriptor->BaseAddressUpper8 << 24));
	SegmentRegister.SegmentLimit = ((uint32_t)Descriptor->SegementLimit | (uint32_t)(Descriptor->SegementLimitUpper4 << 16));
	SegmentRegister.AccessRights = (RawDescriptor & (0xFFFFull << 40)) >> 40;
	return SegmentRegister;
}

void SanitizeSelectorForVmx(SEGMENT_SELECTOR* Selector)
{
	Selector->CPL = 0;
	Selector->TableIndicator = 0;
}

PSEGMENT_DESCRIPTOR GetSegmentDescriptor(SEGMENT_SELECTOR Selector)
{
	DESCRIPTOR_TABLE_REGISTER GDT = {}, LDT = {};
	getgdt(&GDT);
	LDT = GetLocalDescriptorTable((void**)GDT.BaseAddress, getldtselector().Selector);
	auto Descriptor = (!Selector.Selector ? (PSEGMENT_DESCRIPTOR) & ((void**)GDT.BaseAddress)[Selector.Selector] : (PSEGMENT_DESCRIPTOR) & ((void**)LDT.BaseAddress)[Selector.Selector]);
	return Descriptor;
}

// parameters are pushed onto the stack and registers
void __stdcall LogAndCrash(...)
{
	__debugbreak();
}

/* Vmx Functions Begin */
bool SetupVmxPointerTable()
{
	VmxPointerTable = (PVMX_POINTER_TABLE_ENTRY)AllocateAlignedMemory(NonPagedPool, 0x1000, 0x1000, { false, AT_VIRTUAL, 0x1000 }).AlignedVirtualAddr;
	if (!VmxPointerTable) return false;
	return true;
}

// create a spinlock system to increment the value and index every entry of each processor into the Vmx Pointer Table
void AddToVmxPointerTable(VMX_POINTER_TABLE_ENTRY Entry)
{
	AcquireSpinLock(&VmxSpinLock);
	VmxPointerTable[VmxPointerTableIdx] = Entry;
	++VmxPointerTableIdx;
	ReleaseSpinLock(&VmxSpinLock);
}

VMX_POINTER_TABLE_ENTRY GetVmxPointerTableEntry(uint32_t ApicId)
{
	for (uint64_t i = 0; i < VmxPointerTableIdx; i++) if (VmxPointerTable[i].ApicId == ApicId) return VmxPointerTable[i];
}

// crashes for some reason (test on vm)
void FullVmxDump()
{
	uint64_t StackVariable = 0;
	uint64_t* Value = &StackVariable;//(uint64_t*)AllocateMemory(NonPagedPool, 8);
	KernelPrint("CPU State:\n");
	KernelPrint("RFLAGS: %llu\n", __readeflags());
	KernelPrint("Guest State:\n");
	__vmx_vmread(VMX_GUESTSTATE_CR0, Value);
	KernelPrint("CR0: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_CR3, Value);
	KernelPrint("CR3: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_CR4, Value);
	KernelPrint("CR4: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_CS_BASE, Value);
	KernelPrint("CS Base: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_SS_BASE, Value);
	KernelPrint("SS Base: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_DS_BASE, Value);
	KernelPrint("DS Base: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_ES_BASE, Value);
	KernelPrint("ES BAse: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_FS_BASE, Value);
	KernelPrint("FS Base: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_GS_BASE, Value);
	KernelPrint("GS Base: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_TR_BASE, Value);
	KernelPrint("TR Base: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_GDTR_BASE, Value);
	KernelPrint("GDTR Base: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_IDTR_BASE, Value);
	KernelPrint("IDTR Base: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_DR7, Value);
	KernelPrint("DR7: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_RSP, Value);
	KernelPrint("RSP: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_RIP, Value);
	KernelPrint("RIP: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_RFLAGS, Value);
	KernelPrint("RFLAGS: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_IA32_SYSENTER_ESP, Value);
	KernelPrint("IA32_SYSENTER_ESP: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_IA32_SYSENTER_EIP, Value);
	KernelPrint("IA32_SYSENTER_EIP: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_ES_LIMIT, Value);
	KernelPrint("ES Limit: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_CS_LIMIT, Value);
	KernelPrint("CS Limit: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_SS_LIMIT, Value);
	KernelPrint("SS Limit: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_DS_LIMIT, Value);
	KernelPrint("DS Limit: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_FS_LIMIT, Value);
	KernelPrint("FS Limit: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_GS_LIMIT, Value);
	KernelPrint("GS Limit: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_LDTR_LIMIT, Value); // windows doesnt use LDTR
	KernelPrint("LDTR Limit: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_TR_LIMIT, Value);
	KernelPrint("TR Limit: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_GDTR_LIMIT, Value);
	KernelPrint("GDTR Limit: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_IDTR_LIMIT, Value);
	KernelPrint("IDTR Limit: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_ES_ACCESS_RIGHTS, Value);
	KernelPrint("ES Access Rights: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_CS_ACCESS_RIGHTS, Value);
	KernelPrint("CS Access Rights: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_SS_ACCESS_RIGHTS, Value);
	KernelPrint("SS Access Rights: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_DS_ACCESS_RIGHTS, Value);
	KernelPrint("DS Access Rights: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_FS_ACCESS_RIGHTS, Value);
	KernelPrint("FS Access Rights: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_GS_ACCESS_RIGHTS, Value);
	KernelPrint("GS Access Rights: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_LDTR_ACCESS_RIGHTS, Value);
	KernelPrint("LDTR Access Rights: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_TR_ACCESS_RIGHTS, Value);
	KernelPrint("TR Access Rights: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_INTERRUPTIBILITY_STATE, Value);
	KernelPrint("Interruptability State: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_SMBASE, Value);
	KernelPrint("SMBASE: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_IA32_SYSENTER_CS, Value);
	KernelPrint("IA32_SYSENTER_CS: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATEF_VMCS_LINK_POINTER, Value);
	KernelPrint("VMCS_LINK_POINTER: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_ES_SELECTOR, Value);
	KernelPrint("ES Selector: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_CS_SELECTOR, Value);
	KernelPrint("CS Selector: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_SS_SELECTOR, Value);
	KernelPrint("SS Selector: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_DS_SELECTOR, Value);
	KernelPrint("DS Selector: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_FS_SELECTOR, Value);
	KernelPrint("FS Selector: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_GS_SELECTOR, Value);
	KernelPrint("GS Selector: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_LDTR_SELECTOR, Value);
	KernelPrint("LDTR Selector: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATE_TR_SELECTOR, Value);
	KernelPrint("TR Selector: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATEF_IA32_DEBUGCTL, Value);
	KernelPrint("IA32_DEBUGCTL: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATEF_IA32_PAT, Value);
	KernelPrint("IA32_PAT: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATEF_IA32_EFER, Value);
	KernelPrint("IA32_EFER: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATEF_IA32_DEBUGCTL, Value);
	KernelPrint("IA32_DEBUGCTL: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATEF_IA32_PERF_GLOBAL_CTRL, Value);
	KernelPrint("IA32_PERF_GLOBAL_CTRL: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATEF_IA32_BNDCFGS, Value);
	KernelPrint("IA32_BNDCFGS: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATEF_IA32_RTIT_CTL, Value);
	KernelPrint("IA32_RTIT_CTL: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATEF_IA32_LBR_CTL, Value);
	KernelPrint("IA32_LBR_CTL: %p\n", *Value);
	__vmx_vmread(VMX_GUESTSTATEF_IA32_PKRS, Value);
	KernelPrint("IA32_PKRS: %p\n", *Value);

	KernelPrint("\nHost State:\n");
	__vmx_vmread(VMX_HOSTSTATE_CR0, Value);
	KernelPrint("CR0: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_CR3, Value);
	KernelPrint("CR3: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_CR4, Value);
	KernelPrint("CR4: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_RIP, Value);
	KernelPrint("RIP: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_RSP, Value);
	KernelPrint("RSP: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_CS_SELECTOR, Value);
	KernelPrint("CS Selector: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_SS_SELECTOR, Value);
	KernelPrint("SS Selector: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_DS_SELECTOR, Value);
	KernelPrint("DS Selector: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_ES_SELECTOR, Value);
	KernelPrint("ES Selector: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_FS_SELECTOR, Value);
	KernelPrint("FS Selector: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_GS_SELECTOR, Value);
	KernelPrint("GS Selector: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_TR_SELECTOR, Value);
	KernelPrint("TR Selector: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_FS_BASE, Value);
	KernelPrint("FS Base: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_GS_BASE, Value);
	KernelPrint("GS Base: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_TR_BASE, Value);
	KernelPrint("TR Base: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_GDTR_BASE, Value);
	KernelPrint("GDTR Base: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_IDTR_BASE, Value);
	KernelPrint("IDTR Base: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_IA32_SYSENTER_CS, Value);
	KernelPrint("IA32_SYSENTER_CS: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_IA32_SYSENTER_ESP, Value);
	KernelPrint("IA32_SYSENTER_ESP: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_IA32_SYSENTER_EIP, Value);
	KernelPrint("IA32_SYSENTER_EIP: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATEF_IA32_PAT, Value);
	KernelPrint("IA32_PAT: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATEF_IA32_EFER, Value);
	KernelPrint("IA32_EFER: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATEF_IA32_PERF_GLOBAL_CTRL, Value);
	KernelPrint("IA32_PERF_GLOBAL_CTRL: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATEF_IA32_PKRS, Value);
	KernelPrint("IA32_PKRS: %p\n", *Value);
	__vmx_vmread(VMX_HOSTSTATE_IA32_S_CET, Value);
	KernelPrint("IA32_S_CET: %p\n", *Value);

	KernelPrint("\nControl Fields:\n");
	__vmx_vmread(VMX_CONTROLS_PIN_BASED_VM_EXECUTION_CONTROLS, Value);
	KernelPrint("PIN_BASED_VM_EXECUTION_CONTROLS: %p\n", *Value);
	__vmx_vmread(VMX_CONTROLS_PRIMARY_BASED_VM_EXECUTION_CONTROLS, Value);
	KernelPrint("PRIMARY_BASED_VM_EXECUTION_CONTROLS: %p\n", *Value);
	__vmx_vmread(VMX_CONTROLS_SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS, Value);
	KernelPrint("SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS: %p\n", *Value);
	__vmx_vmread(VMX_CONTROLS_PRIMARY_VM_EXIT_CONTROLS, Value);
	KernelPrint("PRIMARY_VM_EXIT_CONTROLS: %p\n", *Value);
	__vmx_vmread(VMX_CONTROLS_VM_ENTRY_CONTROLS, Value);
	KernelPrint("VM_ENTRY_CONTROLS: %p\n", *Value);
	__vmx_vmread(VMX_CONTROLS_CR0_READSHADOW, Value);
	KernelPrint("CR0_READSHADOW: %p\n", *Value);
	__vmx_vmread(VMX_CONTROLS_CR4_READSHADOW, Value);
	KernelPrint("CR4_READSHADOW: %p\n", *Value);
	__vmx_vmread(VMX_CONTROLS_CR0_GH_MASK, Value);
	KernelPrint("CR0_GH_MASK: %p\n", *Value);
	__vmx_vmread(VMX_CONTROLS_CR4_GH_MASK, Value);
	KernelPrint("CR4_GH_MASK: %p\n", *Value);
	__vmx_vmread(VMX_CONTROLS_CR3_TARGET_COUNT, Value);
	KernelPrint("CR3_TARGET_COUNT: %p\n", *Value);
	__vmx_vmread(VMX_CONTROLS_CR3_TARGET_VALUE_0, Value);
	KernelPrint("CR3_TARGET_VALUE_0: %p\n", *Value);

	uint64_t VmxBasic = readvmxbasic();
	KernelPrint("\nVmx Basic: %p\n", VmxBasic);
	AnalyzeControls32(MSR_IA32_VMX_TRUE_PINBASED_CTLS);
	AnalyzeControls32(MSR_IA32_VMX_TRUE_PROCBASED_CTLS);
	AnalyzeControls32(MSR_IA32_VMX_PROCBASED_CTLS2);
	AnalyzeControls32(MSR_IA32_VMX_TRUE_EXIT_CTLS);
	AnalyzeControls32(MSR_IA32_VMX_TRUE_ENTRY_CTLS);
	/*
	KernelPrint("IA32_VMX_TRUE_PINBASED_CTLS: %p\n", __readmsr(MSR_IA32_VMX_TRUE_PINBASED_CTLS));
	KernelPrint("IA32_VMX_TRUE_PROCBASED_CTLS: %p\n", __readmsr(MSR_IA32_VMX_TRUE_PROCBASED_CTLS));
	KernelPrint("IA32_VMX_PROCBASED_CTLS2: %p\n", __readmsr(MSR_IA32_VMX_PROCBASED_CTLS2));
	KernelPrint("IA32_VMX_TRUE_EXIT_CTLS %p\n", __readmsr(MSR_IA32_VMX_TRUE_EXIT_CTLS));
	KernelPrint("IA32_VMX_TRUE_ENTRY_CTLS: %p\n", __readmsr(MSR_IA32_VMX_TRUE_ENTRY_CTLS));
	*/
}

void CheckVmcsFailureReason(PVM_CONTROL_STRUCTURE Vmcs)
{
	PVOID RIP = nullptr;
	uint32_t InstructionErrorField = 0;
	EXIT_REASON ExitReason = {};

	uint8_t ErrorCode = __vmx_vmread(VMX_EXITINFORMATION_EXIT_REASON, (size_t*)&ExitReason);
	if (!ASM_SUCCESS(ErrorCode)) KernelPrint("(1) vmread failed %lu\n", ErrorCode);

	ErrorCode = __vmx_vmread(VMX_GUESTSTATE_RIP, (size_t*)&RIP);
	if (!ASM_SUCCESS(ErrorCode)) KernelPrint("(2) vmread failed %lu\n", ErrorCode);

	ErrorCode = __vmx_vmread(VMX_EXITINFORMATION_INSTRUCTION_ERROR, (size_t*)&InstructionErrorField);
	if (!ASM_SUCCESS(ErrorCode)) KernelPrint("(3) vmread failed %lu\n", ErrorCode);

	KernelPrint("RIP: %p, Vmcs Revision Id: %lu, Instruction Error Code: %lu\n", (PVOID)RIP, Vmcs->RevisionId, InstructionErrorField);
	KernelPrint("VM-Exit Reason: %lu, Vmcs Entry Failed: %lu\n", (ExitReason.BasicExitReason & 0xff), (ExitReason.VmEntryFailure & 1));
}
/* Vmx Functions End */
