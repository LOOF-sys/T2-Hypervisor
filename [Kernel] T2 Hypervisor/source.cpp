#include "source.hpp"
#include "functions.hpp"
#include "vmx.hpp"
#include "vmexits.hpp"

using namespace functions;
HANDLE Thread = {};

// gets all apic ids to use for pages since u cant allocate during an IPI
uint64_t IpiSetupVmx()
{
	AddToApicIdTable(get_xapic_id());
	return 0;
}

unsigned char __dbg_vmwrite(size_t Field, size_t FieldValue)
{
	if (__vmx_vmwrite(Field, FieldValue))
	{
		size_t Error = 0;
		__vmx_vmread(VMX_EXITINFORMATION_INSTRUCTION_ERROR, &Error);
		KernelPrint("Error: %llu, Field: 0x%08x\n", Error, Field);
	}
	return 0;
}

//#define __vmx_vmwrite(Field, FieldValue) __dbg_vmwrite(Field, FieldValue)

void PrintAndCrash()
{
	KernelPrint("Hi]\n");
}

// use all allocated pages and enter vmx
KSPIN_LOCK DebugLock = false;
uint64_t IpiVirtualize(uint64_t RSP)
{
	// vmxon region is initalized when the memory is created
	VMX_POINTER_TABLE_ENTRY VmxPointerTableEntry = GetVmxPointerTableEntry(get_xapic_id());
	int Code = enable_vmx(VmxPointerTableEntry.VMXONReference);
	if (!ASM_SUCCESS(Code))
	{
		KernelPrint("Vmx could not be enabled with error code: %i\n", Code);
		return HV_VMX_COULDNT_BE_ENABLED;
	}

	// this sets up all of the fields in the vmcs (including reserved bits and revision id)
	VM_CONTROL_STRUCTURE Vmcs = {};
	Vmcs.RevisionId = (readvmxbasic() & 0x7FFFFFFF);

	// IDTR from cpu
	DESCRIPTOR_TABLE_REGISTER IDTR = {};
	getidt(&IDTR);

	// GDTR from cpu
	DESCRIPTOR_TABLE_REGISTER GDTR = {};
	getgdt(&GDTR);

	// get all segment registers and sanitize there selectors according to intel's docs
	GDT_SEGMENT_REGISTER CS = GetSegmentRegister(__readcs());
	GDT_SEGMENT_REGISTER SS = GetSegmentRegister(__readss());
	GDT_SEGMENT_REGISTER DS = GetSegmentRegister(__readds());
	GDT_SEGMENT_REGISTER ES = GetSegmentRegister(__reades());
	GDT_SEGMENT_REGISTER FS = GetSegmentRegister(__readfs());
	GDT_SEGMENT_REGISTER GS = GetSegmentRegister(__readgs());
	GDT_SEGMENT_REGISTER TR = GetSegmentRegister(__readtr()); // LDTR not included because the LDT is not used
	SanitizeSelectorForVmx(&CS.Selector);
	SanitizeSelectorForVmx(&SS.Selector);
	SanitizeSelectorForVmx(&DS.Selector);
	SanitizeSelectorForVmx(&ES.Selector);
	SanitizeSelectorForVmx(&FS.Selector);
	SanitizeSelectorForVmx(&GS.Selector);
	SanitizeSelectorForVmx(&TR.Selector);

	// all used structures in the vmcs
	PIN_BASED_VM_EXECUTION_CONTROLS PinBasedVmExecutionControls = {};
	PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS PrimaryProcessorBasedVmExecutionControls = {};
	SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS SecondaryProcessorBasedVmExecutionControls = {};
	PRIMARY_VM_EXIT_CONTROLS PrimaryVmExitControls = {};
	VM_ENTRY_CONTROLS VmEntryControls = {};
	INTERRUPTIBILITY_STATE InterruptabilityState = {};
	EXCEPTION_BITMAP ExceptionBitmap = {};

	// set all reserved bits of the controls fields
	uint64_t VmxBasicBit55 = readvmxbasic();
	VmxBasicBit55 = (VmxBasicBit55 & IA32_VMX_BASIC_BIT55) != 0;
	AutoSetupVMCSField(VmxBasicBit55 ? MSR_IA32_VMX_TRUE_PINBASED_CTLS : MSR_IA32_VMX_PINBASED_CTLS, (uint32_t*)&PinBasedVmExecutionControls);
	AutoSetupVMCSField(VmxBasicBit55 ? MSR_IA32_VMX_TRUE_PROCBASED_CTLS : MSR_IA32_VMX_PROCBASED_CTLS, (uint32_t*)&PrimaryProcessorBasedVmExecutionControls);
	AutoSetupVMCSField(MSR_IA32_VMX_PROCBASED_CTLS2, (uint32_t*)&SecondaryProcessorBasedVmExecutionControls);
	AutoSetupVMCSField(VmxBasicBit55 ? MSR_IA32_VMX_TRUE_EXIT_CTLS : MSR_IA32_VMX_EXIT_CTLS, (uint32_t*)&PrimaryVmExitControls);
	AutoSetupVMCSField(VmxBasicBit55 ? MSR_IA32_VMX_TRUE_ENTRY_CTLS : MSR_IA32_VMX_ENTRY_CTLS, (uint32_t*)&VmEntryControls);

	// setup cpu controls
	PrimaryVmExitControls.HostAddressSpaceSize = true; // required cause indicates the cpu is x64
	PrimaryProcessorBasedVmExecutionControls.UseMSRBitmaps = __USE_MSR_BITMAPS__; // msrs spoofing
	if (ControlIsValid32(SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_UNRESTRICTED_GUEST, MSR_IA32_VMX_PROCBASED_CTLS2)) SecondaryProcessorBasedVmExecutionControls.UnrestrictedGuest = true;
	if (ControlIsValid32(VM_ENTRY_CONTROLS_DEACTIVATE_DUAL_MONITOR_TREATMENT, VmxBasicBit55 ? MSR_IA32_VMX_TRUE_ENTRY_CTLS : MSR_IA32_VMX_ENTRY_CTLS)) VmEntryControls.DeactivateDualMonitorTreatment = false;
	if (ControlIsValid32(PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ACTIVATE_SECONDARY_CONTROLS, VmxBasicBit55 ? MSR_IA32_VMX_TRUE_PROCBASED_CTLS : MSR_IA32_VMX_TRUE_PROCBASED_CTLS)) PrimaryProcessorBasedVmExecutionControls.ActivateSecondaryControls = true;
	memset(&ExceptionBitmap, 0xFF, sizeof(ExceptionBitmap)); // enable all exceptions

	// setup VMCS in memory for usage
	memcpy(VmxPointerTableEntry.VMCS, &Vmcs, sizeof(uint32_t)); // copy the revision id
	uint64_t VmcsCode = set_vmcs(VmxPointerTableEntry.VMCSReference);
	if (!ASM_SUCCESS(VmcsCode))
	{
		KernelPrint("Failed to set the VMCS with code %llu\n", VmcsCode);
		__vmx_off();
		return HV_FAILED_TO_SET_VMCS;
	}
		
	// Controls Fields
	__vmx_vmwrite(VMX_CONTROLS_PIN_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&PinBasedVmExecutionControls));
	__vmx_vmwrite(VMX_CONTROLS_PRIMARY_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&PrimaryProcessorBasedVmExecutionControls));
	__vmx_vmwrite(VMX_CONTROLS_SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&SecondaryProcessorBasedVmExecutionControls));
	__vmx_vmwrite(VMX_CONTROLS_PRIMARY_VM_EXIT_CONTROLS, ReferenceAsNewType<size_t>(&PrimaryVmExitControls));
	__vmx_vmwrite(VMX_CONTROLS_VM_ENTRY_CONTROLS, ReferenceAsNewType<size_t>(&VmEntryControls));
	__vmx_vmwrite(VMX_CONTROLS_CR0_READSHADOW, ControlRegisterSetReservedBits(__readcr0(), MSR_IA32_VMX_CR0_FIXED0, MSR_IA32_VMX_CR0_FIXED1));
	__vmx_vmwrite(VMX_CONTROLS_CR4_READSHADOW, ControlRegisterSetReservedBits(__readcr4(), MSR_IA32_VMX_CR4_FIXED0, MSR_IA32_VMX_CR4_FIXED1));
	__vmx_vmwrite(VMX_CONTROLS_CR0_GH_MASK, ControlRegisterSetReservedBits(__readcr0(), MSR_IA32_VMX_CR0_FIXED0, MSR_IA32_VMX_CR0_FIXED1));
	__vmx_vmwrite(VMX_CONTROLS_CR4_GH_MASK, ControlRegisterSetReservedBits(__readcr4(), MSR_IA32_VMX_CR4_FIXED0, MSR_IA32_VMX_CR4_FIXED1));
	__vmx_vmwrite(VMX_CONTROLS_CR3_TARGET_COUNT, 1);
	__vmx_vmwrite(VMX_CONTROLS_CR3_TARGET_VALUE_0, __readcr3());
	__vmx_vmwrite(VMX_CONTROLS_EXCEPTION_BITMAP, ~(uint32_t)0);

	vmx::InitalizeHostState(&VmxPointerTableEntry);
	vmx::InitalizeGuestState((uint64_t)return_routine, RSP, InterruptabilityState);

	// if we pass this then hypervisor failed, problems debugging this because the hypervisor will not provide enough debug info from crashes (likely an invalid return instruction using a nullptr causing the page fault so try and check)
	bool ErrorCode = start_vm();
	if (!ErrorCode) KernelPrint("Failure occured with error code (post-launch checks)\n"); else KernelPrint("Failure occured with no error code (pre-launch checks\n");
	CheckVmcsFailureReason((PVM_CONTROL_STRUCTURE)VmxPointerTableEntry.VMCS);
	__vmx_off();
	return HV_VMX_ENTRY_FAILED;
}

void MainFunction(PVOID Args)
{
	disable_interrupts();
	if (!InitalizeGlobalMemoryTables())
	{
		KernelPrint("Memory Tables could not be created\n");
		enable_interrupts();
		ExitThread(0);
		return;
	}

	if (!InitalizeApicIdTable())
	{
		KernelPrint("APIC Id Table could not be created\n");
		DeallocateAllDriverMemory();
		enable_interrupts();
		ExitThread(0);
		return;
	}

	if (!SetupVmxPointerTable())
	{
		KernelPrint("Vmx Pointer Table could not be created\n");
		DeallocateAllDriverMemory();
		enable_interrupts();
		ExitThread(0);
		return;
	}

	/* Processor supports x2Apic mode and is an xApic processor (32 bit apic id) */
	// First IPI to send out is to retrieve all APIC Ids
	enable_interrupts();
	uint64_t ErrorCode = 0;
	if (ErrorCode = KeIpiGenericCall((PKIPI_BROADCAST_WORKER)IpiSetupVmx, NULL) != 0)
	{
		KernelPrint("Could not setup APIC linkage %llu\n", ErrorCode);
		DeallocateAllDriverMemory();
		ExitThread(0);
		return;
	}
	disable_interrupts();

	PAPIC_ID ApicIdTable = GetApicIdTable();
	for (uint16_t i = 0; i < GetApicIdTableSize(); i++)
	{
		APIC_ID Entry = ApicIdTable[i];
		VMX_POINTER_TABLE_ENTRY VmxPointerTableEntry = {};
		DETAILED_MEMORY VmcsDetailedMemory = AllocateContiguousAlignedMemory(0x1000, 0, { true, AT_PHYSICAL, 0x1000 });
		if (!VmcsDetailedMemory.PhysicalAddress || !VmcsDetailedMemory.VirtualAddress || !VmcsDetailedMemory.AlignedVirtualAddr)
		{
			KernelPrint("Failed to create VMX entry [1], aborting process\n");
			DeallocateAllDriverMemory();
			enable_interrupts();
			ExitThread(0);
			return;
		}
		VmxPointerTableEntry.VMCS = VmcsDetailedMemory.AlignedVirtualAddr;
		VmxPointerTableEntry.VMCSReference = VmcsDetailedMemory.Reference.AlignedVirtualAddr;

		DETAILED_MEMORY VmxOnDetailedMemory = AllocateContiguousAlignedMemory(0x1000, 0, { true, AT_PHYSICAL, 0x1000 });
		if (!VmxOnDetailedMemory.PhysicalAddress || !VmxOnDetailedMemory.VirtualAddress || !VmxOnDetailedMemory.AlignedVirtualAddr)
		{
			KernelPrint("Failed to create VMX entry [2], aborting process\n");
			DeallocateAllDriverMemory();
			enable_interrupts();
			ExitThread(0);
			return;
		}
		uint32_t RevisionId = (readvmxbasic() & 0x7FFFFFFF);
		memcpy(VmxOnDetailedMemory.AlignedVirtualAddr, &RevisionId, sizeof(RevisionId));
		VmxPointerTableEntry.VMXON = VmxOnDetailedMemory.AlignedVirtualAddr;
		VmxPointerTableEntry.VMXONReference = VmxOnDetailedMemory.Reference.AlignedVirtualAddr;
		VmxPointerTableEntry.ApicId = Entry.ApicId;

		DETAILED_MEMORY HostStackPointer = AllocateAlignedMemory(NonPagedPool, 0x10000);
		if (!HostStackPointer.VirtualAddress || !HostStackPointer.AlignedVirtualAddr)
		{
			KernelPrint("Failed to create Host Stack Pointer, aborting process\n");
			DeallocateAllDriverMemory();
			enable_interrupts();
			ExitThread(0);
			return;
		}
		VmxPointerTableEntry.RSP = (PVOID)((uint64_t)HostStackPointer.AlignedVirtualAddr + 0x1FE0); // add 8192 - 32 so that it acts like the top of the stack + some padding
		AddToVmxPointerTable(VmxPointerTableEntry);
	}

	setvirtipi(IpiVirtualize);
	enable_interrupts();
	if (ErrorCode = KeIpiGenericCall((PKIPI_BROADCAST_WORKER)ipi_entry, NULL) != 0)
	{
		//KernelPrint("Could not virtualize the processor with code: %llu\n", ErrorCode);
		DeallocateAllDriverMemory();
		ExitThread(0);
		return;
	}

	KernelPrint("Completed virtualization\n");
	ExitThread(0);
	return;
}

void DriverUnload(PDRIVER_OBJECT DriverObject) { KernelPrint("Driver unloaded\n"); }
// first 2 parameters will be ignored as this driver is going to be manual mapped
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	if (DriverObject) DriverObject->DriverUnload = DriverUnload;

	/*
	uint64_t VmxBasic = readvmxbasic();
	KernelPrint("Vmx Basic: %llu\n", VmxBasic);
	AnalyzeControls32(MSR_IA32_VMX_TRUE_PINBASED_CTLS);
	AnalyzeControls32(MSR_IA32_VMX_TRUE_PROCBASED_CTLS);
	AnalyzeControls32(MSR_IA32_VMX_PROCBASED_CTLS2);
	AnalyzeControls32(MSR_IA32_VMX_TRUE_EXIT_CTLS);
	AnalyzeControls32(MSR_IA32_VMX_TRUE_ENTRY_CTLS);
	return;
	*/

	NTSTATUS Code = 0;
	if (!NT_SUCCESS(Code = CreateThread(&Thread, MainFunction, NULL)))
	{
		KernelPrint("Driver Entry failed with code: 0x%08x\n", Code);
		return 0;
	}
	KernelPrint("Driver Entry Successful\n");
	return 0;
}