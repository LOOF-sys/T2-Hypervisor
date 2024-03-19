#include "..\Source.hpp"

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

namespace Functions
{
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
			DbgPrintEx(0, 0, "[WARNING]: FORGETTING TO INITALIZE THE GLOBAL MEMORY TABLES, NON-RELIABLE AUTO INITALIZATION HAS SAVED YOU FROM BSOD\n");
			InitalizeGlobalMemoryTables();
		}
		GlobalPoolsTable[GlobalPoolsTableIndex++] = VirtualAddress;
	}

	void RegisterContiguousMemory(PVOID VirtualAddress)
	{
		if (!GlobalContiguousMemoryTable)
		{
			DbgPrintEx(0, 0, "[WARNING]: FORGETTING TO INITALIZE THE GLOBAL MEMORY TABLES, NON-RELIABLE AUTO INITALIZATION HAS SAVED YOU FROM BSOD\n");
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

	void wcstombs(char* Destination, wchar_t* Source, uintptr_t length)
	{
		for (uint64_t i = 0; i < length; i++) Source[i] = (Destination[i] << 8);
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

	DETAILED_MEMORY AllocateAlignedMemory(POOL_TYPE AllocationProtect, uint64_t Size, uint64_t AlignTo, INITALIZE_WITH_REFERENCE InitalizeWithReference)
	{
		PVOID Address = ExAllocatePool(AllocationProtect, Size + AlignTo);
		if (!Address) return {};
		RtlZeroMemory(Address, Size + AlignTo);
		RegisterMemoryPool(Address);

		DETAILED_MEMORY DetailedMemory = {};
		DetailedMemory.VirtualAddress = Address;
		Address = (PVOID)((uint64_t)Address + AlignTo);
		Address = (PVOID)((uint64_t)Address & (~AlignTo)); // align to 4 KB boundary
		DetailedMemory.AlignedVirtualAddr = Address;

		if (InitalizeWithReference.Enabled)
		{
			DETAILED_MEMORY ReferenceToTargetPool = {};
			Address = ExAllocatePool(NonPagedPool, 0x2000);
			if (!Address) return DetailedMemory;
			RtlZeroMemory(Address, 0x2000);
			RegisterMemoryPool(Address);
			ReferenceToTargetPool.VirtualAddress = Address;
			Address = (PVOID)((uint64_t)Address + 0x1000);
			Address = (PVOID)((uint64_t)Address & (~0x1000));
			ReferenceToTargetPool.AlignedVirtualAddr = Address;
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

	uint32_t AutoSetReservedBits32(uint32_t Fields, uint32_t Lower, uint32_t Upper)
	{
		return (Fields & Upper) | Lower;
	}

	uint64_t AutoSetReservedBits64(uint32_t Fields, uint64_t MSR)
	{
		return Fields | MSR;
	}

	void AnalyzeControls32(uint64_t MSR)
	{
		uint32_t Lower = LOWER_QWORD(MSR); // controls all to be set to zero
		uint32_t Upper = UPPER_QWORD(MSR); // controls all to be set to one
		BitSpecificInt32 FieldBits = (uint64_t)0;
		BitSpecificInt32 LowerBits = Lower;
		BitSpecificInt32 UpperBits = Upper;
		for (uint8_t i = 0; i < 32; i++)
		{
			if (!LowerBits[i] && !UpperBits[i])
			{
				DbgPrintEx(0, 0, "%lu (Reserved Bit): 0\n", i);
				continue;
			}
			if ((!LowerBits[i] && UpperBits[i]) || (LowerBits[i] && !UpperBits[i]))
			{
				DbgPrintEx(0, 0, "%lu  (Control Bit): 1|0\n", i);
				continue;
			}
			if (LowerBits[i] && UpperBits[i])
			{
				DbgPrintEx(0, 0, "%lu (Reserved Bit): 1\n", i);
				continue;
			}
		}
	}

	/* old method that doesnt work anymore
	uint64_t AutoSetReservedBits(uint32_t Fields, uint32_t Lower, uint32_t Upper)
	{
		BitSpecificInt32 FieldBits = Fields;
		BitSpecificInt32 LowerBits = Lower;
		BitSpecificInt32 UpperBits = Upper;
		for (uint8_t i = 0; i < 32; i++)
		{
			if (!LowerBits[i] && !UpperBits[i]) FieldBits.setbit(i, 0);
			// if (!LowerBits[i] && UpperBits[i]) 1 and 0 are both allowed
			// if (LowerBits[i] && !UpperBits[i]) 1 and 0 are both allowed
			if (LowerBits[i] && UpperBits[i]) FieldBits.setbit(i, 1);
		}
		return FieldBits.value();
	}
	*/

	void AutoSetupVMCSField64(uint32_t MSRCode, uint64_t* Field)
	{
		uint32_t ReturnValue = AutoSetReservedBits64(0, __readmsr(MSRCode));
		memcpy(Field, &ReturnValue, sizeof(ReturnValue));
	}

	void AutoSetupVMCSField32(uint32_t MSRCode, uint32_t* Field)
	{
		uint64_t BitIndicators = __readmsr(MSRCode);
		uint32_t Upper = UPPER_QWORD(BitIndicators);
		uint32_t Lower = LOWER_QWORD(BitIndicators);
		uint32_t ReturnValue = AutoSetReservedBits32(0, Lower, Upper);
		memcpy(Field, &ReturnValue, sizeof(ReturnValue));
	}

	// using the documented "all" bit msrs to show every reserved bits exact value
	void InitalizeVmControlStructure(PVM_CONTROL_STRUCTURE ControlStructure)
	{
		ControlStructure->RevisionId = (readvmxbasic() & 0x7FFFFFFF);

		/*
		// Pin Based Vm Execution Controls
		AutoSetupVMCSField(0x48D, (uint32_t*)&ControlStructure->VmExectionControlFields.PinBasedVmExecutionControls);

		// Primary Processor Based Vm Execution Controls
		AutoSetupVMCSField(0x48E, (uint32_t*)&ControlStructure->VmExectionControlFields.PrimaryProcessorBasedVmExecutionControls);

		// Secondary Processor Based Vm Execution Controls
		AutoSetupVMCSField(0x48B, (uint32_t*)&ControlStructure->VmExectionControlFields.SecondaryProcessorBasedVmExecutionControls);

		// Teritary Processor Based Vm Execution Controls
		AutoSetupVMCSField(0x492, (uint32_t*)&ControlStructure->VmExectionControlFields.TeritaryProcessorBasedVmExecutionControls);

		// Primary VM Exit Controls
		AutoSetupVMCSField(0x48F, (uint32_t*)&ControlStructure->VmExitControlFields.PrimaryVmExitControls);

		// Secondary VM Exit Controls
		AutoSetupVMCSField(0x493, (uint32_t*)&ControlStructure->VmExitControlFields.SecondaryVmExitControls);

		// Vm Entry Controls
		AutoSetupVMCSField(0x490, (uint32_t*)&ControlStructure->VmEntryControlFields.VmEntryControls);
		*/
		//DbgPrintEx(0, 0, "Test: %lu\n", ControlStructure->VmExectionControlFields.SecondaryProcessorBasedVmExecutionControls);
		// continue to finish the auto reserved bit settings of all of the fields that have reserved bits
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
				DbgPrintEx(0, 0, "Failed to get IDT [1]\n");
				return;
			}
			getidt(IDT);
			DbgPrintEx(0, 0, "IDT Info: {\n     BaseAddress: %p\n     Limit: %ul\n}\n", (PVOID)IDT->BaseAddress, (uint32_t)IDT->Limit);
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
				DbgPrintEx(0, 0, "Failed to get IDT [1]\n");
				return;
			}
			getidt(IDT);
			DbgPrintEx(0, 0, "IDT Info: {\n     BaseAddress: %p\n     Limit: %ul\n}\n", (PVOID)IDT->BaseAddress, (uint32_t)IDT->Limit);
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

		uint64_t BaseAddress = (LDTDescriptor->BaseAddressLower24 | LDTDescriptor->BaseAddressUpper40);
		uint64_t Limit = (LDTDescriptor->SegmentLimit | LDTDescriptor->SegementLimitUpper4);
		LDT.BaseAddress = BaseAddress;
		LDT.Limit = Limit;
		return LDT;
	}

	GDT_SEGMENT_REGISTER GetSegmentRegister(SEGMENT_SELECTOR Selector)
	{
		DESCRIPTOR_TABLE_REGISTER GDT = {}, LDT = {};
		getgdt(&GDT);
		
		PSEGMENT_DESCRIPTOR Descriptor = {};
		if (!getldtselector().Selector) // LDT is disabled, therefore can only be in the gdt
		{
			LDT = GetLocalDescriptorTable((void**)GDT.BaseAddress, getldtselector().Selector);
			Descriptor = (!Selector.TableIndicator ? (PSEGMENT_DESCRIPTOR) & ((void**)GDT.BaseAddress)[Selector.Selector] : (PSEGMENT_DESCRIPTOR) & ((void**)LDT.BaseAddress)[Selector.Selector]);
		}
		Descriptor = (PSEGMENT_DESCRIPTOR)&((void**)GDT.BaseAddress)[Selector.Selector];

		GDT_SEGMENT_REGISTER SegmentRegister = {};
		SegmentRegister.Selector = Selector;
		SegmentRegister.BaseAddress = (uint64_t)Descriptor;
		SegmentRegister.SegmentLimit = (Descriptor->SegementLimit | Descriptor->SegementLimitUpper4);

		ACCESS_RIGHTS AccessRights = {};
		AccessRights.Available = Descriptor->Available;
		AccessRights.Present = Descriptor->Present;
		AccessRights.DPL = Descriptor->DPL;
		AccessRights.CodeSegmentTypeFlag = Descriptor->CodeSegementTypeFlag;
		AccessRights.Big = Descriptor->OperationSize;
		AccessRights.Granularity = Descriptor->Granularity;
		AccessRights.DescriptorType = Descriptor->DescriptorType;
		AccessRights.SegmentType = (Descriptor->Type | Descriptor->Accessed | Descriptor->SegmentType);
		//AccessRights.Usable = 0; wtf is this flag?
		SegmentRegister.AccessRights = AccessRights;
		return SegmentRegister;
	}

	PSEGMENT_DESCRIPTOR GetSegmentDescriptor(SEGMENT_SELECTOR Selector)
	{
		DESCRIPTOR_TABLE_REGISTER GDT = {}, LDT = {};
		getgdt(&GDT);
		LDT = GetLocalDescriptorTable((void**)GDT.BaseAddress, getldtselector().Selector);

		auto Descriptor = (!Selector.Selector ? (PSEGMENT_DESCRIPTOR)&((void**)GDT.BaseAddress)[Selector.Selector] : (PSEGMENT_DESCRIPTOR)&((void**)LDT.BaseAddress)[Selector.Selector]);
		return Descriptor;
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

	void CheckVmcsFailureReason(PVM_CONTROL_STRUCTURE Vmcs)
	{
		PVOID RIP = nullptr;
		uint32_t InstructionErrorField = 0;
		EXIT_REASON ExitReason = {};

		uint8_t ErrorCode = __vmx_vmread(VMX_EXITINFORMATION_EXIT_REASON, (size_t*)&ExitReason);
		if (!ASM_SUCCESS(ErrorCode)) DbgPrintEx(0, 0, "(1) vmread failed %lu\n", ErrorCode);

		ErrorCode = __vmx_vmread(VMX_GUESTSTATE_RIP, (size_t*)&RIP);
		if (!ASM_SUCCESS(ErrorCode)) DbgPrintEx(0, 0, "(2) vmread failed %lu\n", ErrorCode);

		ErrorCode = __vmx_vmread(VMX_EXITINFORMATION_INSTRUCTION_ERROR, (size_t*)&InstructionErrorField);
		if (!ASM_SUCCESS(ErrorCode)) DbgPrintEx(0, 0, "(3) vmread failed %lu\n", ErrorCode);
		 
		DbgPrintEx(0, 0, "RIP: %p, Vmcs Revision Id: %lu, Instruction Error Code: %lu\n", (PVOID)RIP, Vmcs->RevisionId, InstructionErrorField);
		DbgPrintEx(0, 0, "VM-Exit Reason: %lu, Vmcs Entry Failed: %lu\n", (ExitReason.BasicExitReason & 0xff), (ExitReason.VmEntryFailure & 1));
	}
	/* Vmx Functions End */
}