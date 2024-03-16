#include "Source.hpp"
#include "Functions/Functions.hpp"
#include "vmexits/vmexits.hpp"
using namespace Functions;
HANDLE Thread = {};

// gets all apic ids to use for pages since u cant allocate during an IPI
uint64_t IpiSetupVmx()
{
	AddToApicIdTable(get_xapic_id());
	return 0;
}

// use all allocated pages and enter vmx
uint64_t IpiVirtualize(uint64_t RSP)
{
	// vmxon region is initalized when the memory is created
	VMX_POINTER_TABLE_ENTRY VmxPointerTableEntry = GetVmxPointerTableEntry(get_xapic_id());
	int Code = enable_vmx(VmxPointerTableEntry.VMXONReference);
	if (!ASM_SUCCESS(Code))
	{
		DbgPrintEx(0, 0, "Vmx could not be enabled with error code: %llu\n", Code);
		return HV_VMX_COULDNT_BE_ENABLED;
	}

	// this sets up all of the fields in the vmcs (including reserved bits and revision id)
	VM_CONTROL_STRUCTURE Vmcs = {};
	InitalizeVmControlStructure(&Vmcs);

	// IDTR from cpu
	DESCRIPTOR_TABLE_REGISTER IDTR = {};
	getidt(&IDTR);

	// GDTR from cpu
	DESCRIPTOR_TABLE_REGISTER GDTR = {};
	getgdt(&GDTR);

	GDT_SEGMENT_REGISTER CS = GetSegmentRegister(__readcs());
	GDT_SEGMENT_REGISTER SS = GetSegmentRegister(__readss());
	GDT_SEGMENT_REGISTER DS = GetSegmentRegister(__readds());
	GDT_SEGMENT_REGISTER ES = GetSegmentRegister(__reades());
	GDT_SEGMENT_REGISTER FS = GetSegmentRegister(__readfs());
	GDT_SEGMENT_REGISTER GS = GetSegmentRegister(__readgs());
	GDT_SEGMENT_REGISTER TR = GetSegmentRegister(__readtr()); // LDTR not included because the LDT is not used

	// all used structures in the vmcs
	PIN_BASED_VM_EXECUTION_CONTROLS PinBasedVmExecutionControls = {};
	PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS PrimaryProcessorBasedVmExecutionControls = {};
	SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS SecondaryProcessorBasedVmExecutionControls = {};
	TERITARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS TeritaryProcessorBasedVmExecutionControls = {};
	PRIMARY_VM_EXIT_CONTROLS PrimaryVmExitControls = {};
	SECONDARY_VM_EXIT_CONTROLS SecondaryVmExitControls = {};
	VM_ENTRY_CONTROLS VmEntryControls = {};
	INTERRUPTIBILITY_STATE InterruptabilityState = {};
	GUEST_INTERRUPT_STATUS InterruptStatus = {};

	PinBasedVmExecutionControls.ActivateVMXPreEmptionTimer = true;

	uint64_t VmxBasicBit55 = readvmxbasic();
	VmxBasicBit55 = (VmxBasicBit55 & IA32_VMX_BASIC_BIT55) != 0;

	// set all reserved bits of the controls fields
	AutoSetupVMCSField32(VmxBasicBit55 ? MSR_IA32_VMX_TRUE_PINBASED_CTLS : MSR_IA32_VMX_PINBASED_CTLS, (uint32_t*)&PinBasedVmExecutionControls);
	AutoSetupVMCSField32(VmxBasicBit55 ? MSR_IA32_VMX_TRUE_PROCBASED_CTLS : MSR_IA32_VMX_PROCBASED_CTLS, (uint32_t*)&PrimaryProcessorBasedVmExecutionControls);
	AutoSetupVMCSField32(MSR_IA32_VMX_PROCBASED_CTLS2, (uint32_t*)&SecondaryProcessorBasedVmExecutionControls);
	AutoSetupVMCSField32(MSR_IA32_VMX_PROCBASED_CTLS3, (uint32_t*)&TeritaryProcessorBasedVmExecutionControls);
	AutoSetupVMCSField32(VmxBasicBit55 ? MSR_IA32_VMX_TRUE_EXIT_CTLS : MSR_IA32_VMX_EXIT_CTLS, (uint32_t*)&PrimaryVmExitControls);
	AutoSetupVMCSField64(MSR_IA32_VMX_EXIT_CTLS2, (uint64_t*)&SecondaryVmExitControls);
	AutoSetupVMCSField32(VmxBasicBit55 ? MSR_IA32_VMX_TRUE_ENTRY_CTLS : MSR_IA32_VMX_ENTRY_CTLS, (uint32_t*)&VmEntryControls);

	// all control fields set here
	PinBasedVmExecutionControls.ActivateVMXPreEmptionTimer = false; // no interval exiting
	PinBasedVmExecutionControls.ExternalInterruptHandling = true; // intercept interrupts that normally go to IDT
	PinBasedVmExecutionControls.NMIExiting = true; // vmexit on NMI (obvious in the name)
	PinBasedVmExecutionControls.ProcessPostedInterrupts = true;
	PinBasedVmExecutionControls.VirtualNMIs = true;

	// all primary control fields set here
	PrimaryProcessorBasedVmExecutionControls.ActivateSecondaryControls = true;
	PrimaryProcessorBasedVmExecutionControls.ActivateTeritaryControls = true;
	PrimaryProcessorBasedVmExecutionControls.PauseExiting = true;

	// all secondary control fields set here
	SecondaryProcessorBasedVmExecutionControls.ConcealVMXFromProcessorTrace = true;

	// all teritary control fields set here
	TeritaryProcessorBasedVmExecutionControls.EnableHLAT = false;

	// vm entry controls all set here
	VmEntryControls.DeactivateDualMonitorTreatment = true;
	VmEntryControls.ConcealVMXFromProcessorTrace = true;
	VmEntryControls.Load_CET_State = true;
	VmEntryControls.LoadDebugControls = true;
	VmEntryControls.Load_Guest_IA32_LBR_CTL = true;
	VmEntryControls.Load_IA32_EFER = true;
	VmEntryControls.Load_IA32_BNDCFGS = true;
	VmEntryControls.EntryToSMM = false; // not launching into SMM
	VmEntryControls.Load_UINV = true;
	VmEntryControls.Load_IA32_PAT = true;
	VmEntryControls.Load_PKRS = true;
	VmEntryControls.Load_RTIT_CTL = true;

	// vm exit controls set here
	PrimaryVmExitControls.ActivateSecondaryControls = true;
	PrimaryVmExitControls.AcknowledgeInterruptOnExit = true;
	PrimaryVmExitControls.ConcealVMXFromProcessorTrace = true;
	PrimaryVmExitControls.HostAddressSpaceSize = true; // x64 = 1, not setup
	PrimaryVmExitControls.Load_CET_State = true; // setup
	PrimaryVmExitControls.Load_IA32_EFER = true; // setup
	PrimaryVmExitControls.Load_IA32_PAT = true; // setup
	PrimaryVmExitControls.Load_IA32_PERF_GLOBAL_CTRL = true; // setup
	PrimaryVmExitControls.Load_PKRS = true; // setup
	PrimaryVmExitControls.SaveDebugControls = true; // setup
	PrimaryVmExitControls.SaveVMXpreemptionTimerValue = false;
	PrimaryVmExitControls.Save_IA32_EFER = true; // setup
	PrimaryVmExitControls.Save_IA32_PAT = true; // setup
	PrimaryVmExitControls.Save_IA32_PERF_GLOBAL_CTL = true; // setup


	memcpy(VmxPointerTableEntry.VMCS, &Vmcs, sizeof(uint32_t)); // copy the revision id
	uint64_t VmcsCode = set_vmcs(VmxPointerTableEntry.VMCSReference);
	if (!ASM_SUCCESS(VmcsCode))
	{
		DbgPrintEx(0, 0, "Failed to set the VMCS with code %llu\n", VmcsCode);
		__vmx_off();
		return HV_FAILED_TO_SET_VMCS;
	}

	// Controls Fields
	__vmx_vmwrite(VMX_CONTROLS_PIN_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&PinBasedVmExecutionControls));
	__vmx_vmwrite(VMX_CONTROLS_PRIMARY_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&PrimaryProcessorBasedVmExecutionControls));
	__vmx_vmwrite(VMX_CONTROLS_SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&SecondaryProcessorBasedVmExecutionControls));
	__vmx_vmwrite(VMX_CONTROLSF_TERITARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&TeritaryProcessorBasedVmExecutionControls));
	__vmx_vmwrite(VMX_CONTROLS_PRIMARY_VM_EXIT_CONTROLS, ReferenceAsNewType<size_t>(&PrimaryVmExitControls));
	__vmx_vmwrite(VMX_CONTROLSF_SECONDARY_VM_EXIT_CONTROLS, ReferenceAsNewType<size_t>(&SecondaryVmExitControls));
	__vmx_vmwrite(VMX_CONTROLS_VM_ENTRY_CONTROLS, ReferenceAsNewType<size_t>(&VmEntryControls));

	// Guest State
	__vmx_vmwrite(VMX_GUESTSTATE_CR0, __readcr0());
	__vmx_vmwrite(VMX_GUESTSTATE_CR3, __readcr3());
	__vmx_vmwrite(VMX_GUESTSTATE_CR4, __readcr4());
	__vmx_vmwrite(VMX_GUESTSTATE_CS_BASE, CS.BaseAddress);
	__vmx_vmwrite(VMX_GUESTSTATE_SS_BASE, SS.BaseAddress);
	__vmx_vmwrite(VMX_GUESTSTATE_DS_BASE, DS.BaseAddress);
	__vmx_vmwrite(VMX_GUESTSTATE_ES_BASE, ES.BaseAddress);
	__vmx_vmwrite(VMX_GUESTSTATE_FS_BASE, FS.BaseAddress);
	__vmx_vmwrite(VMX_GUESTSTATE_GS_BASE, GS.BaseAddress);
	__vmx_vmwrite(VMX_GUESTSTATE_TR_BASE, TR.BaseAddress);
	__vmx_vmwrite(VMX_GUESTSTATE_GDTR_BASE, GDTR.BaseAddress);
	__vmx_vmwrite(VMX_GUESTSTATE_IDTR_BASE, IDTR.BaseAddress);
	__vmx_vmwrite(VMX_GUESTSTATE_DR7, __readdr(7));
	__vmx_vmwrite(VMX_GUESTSTATE_RSP, RSP);
	__vmx_vmwrite(VMX_GUESTSTATE_RIP, (size_t)return_routine);
	__vmx_vmwrite(VMX_GUESTSTATE_RFLAGS, __readeflags());
	__vmx_vmwrite(VMX_GUESTSTATE_IA32_SYSENTER_ESP, __readmsr(MSR_IA32_SYSENTER_ESP));
	__vmx_vmwrite(VMX_GUESTSTATE_IA32_SYSENTER_EIP, __readmsr(MSR_IA32_SYSENTER_EIP));
	__vmx_vmwrite(VMX_GUESTSTATE_IA32_S_CET, MSR_IA32_S_CET);
	__vmx_vmwrite(VMX_GUESTSTATE_SSP, 0); // disabled
	__vmx_vmwrite(VMX_GUESTSTATE_IA32_INTERRUPT_SSP_TABLE_ADDR, __readmsr(MSR_IA32_INTERRUPT_SSP_TABLE_ADDR));
	__vmx_vmwrite(VMX_GUESTSTATE_ES_LIMIT, ES.SegmentLimit);
	__vmx_vmwrite(VMX_GUESTSTATE_CS_LIMIT, CS.SegmentLimit);
	__vmx_vmwrite(VMX_GUESTSTATE_SS_LIMIT, SS.SegmentLimit);
	__vmx_vmwrite(VMX_GUESTSTATE_DS_LIMIT, DS.SegmentLimit);
	__vmx_vmwrite(VMX_GUESTSTATE_FS_LIMIT, FS.SegmentLimit);
	__vmx_vmwrite(VMX_GUESTSTATE_GS_LIMIT, GS.SegmentLimit);
	__vmx_vmwrite(VMX_GUESTSTATE_LDTR_LIMIT, 0); // windows doesnt use LDTR
	__vmx_vmwrite(VMX_GUESTSTATE_TR_LIMIT, TR.SegmentLimit);
	__vmx_vmwrite(VMX_GUESTSTATE_GDTR_LIMIT, GDTR.Limit);
	__vmx_vmwrite(VMX_GUESTSTATE_IDTR_LIMIT, IDTR.Limit);
	__vmx_vmwrite(VMX_GUESTSTATE_ES_ACCESS_RIGHTS, ReferenceAsNewType<size_t>(&ES.AccessRights));
	__vmx_vmwrite(VMX_GUESTSTATE_CS_ACCESS_RIGHTS, ReferenceAsNewType<size_t>(&CS.AccessRights));
	__vmx_vmwrite(VMX_GUESTSTATE_SS_ACCESS_RIGHTS, ReferenceAsNewType<size_t>(&SS.AccessRights));
	__vmx_vmwrite(VMX_GUESTSTATE_DS_ACCESS_RIGHTS, ReferenceAsNewType<size_t>(&DS.AccessRights));
	__vmx_vmwrite(VMX_GUESTSTATE_FS_ACCESS_RIGHTS, ReferenceAsNewType<size_t>(&FS.AccessRights));
	__vmx_vmwrite(VMX_GUESTSTATE_GS_ACCESS_RIGHTS, ReferenceAsNewType<size_t>(&GS.AccessRights));
	__vmx_vmwrite(VMX_GUESTSTATE_LDTR_ACCESS_RIGHTS, 0); // not used
	__vmx_vmwrite(VMX_GUESTSTATE_TR_ACCESS_RIGHTS, ReferenceAsNewType<size_t>(&TR.AccessRights));
	__vmx_vmwrite(VMX_GUESTSTATE_INTERRUPTIBILITY_STATE, ReferenceAsNewType<size_t>(&InterruptabilityState));
	__vmx_vmwrite(VMX_GUESTSTATE_SMBASE, 0);
	__vmx_vmwrite(VMX_GUESTSTATE_IA32_SYSENTER_CS, __readmsr(MSR_IA32_SYSENTER_CS));
	__vmx_vmwrite(VMX_GUESTSTATE_VMX_PREEMPTION_TIMER, 0); // disabled
	__vmx_vmwrite(VMX_GUESTSTATEF_VMCS_LINK_POINTER, ~(uint64_t)1);
	__vmx_vmwrite(VMX_GUESTSTATE_ES_SELECTOR, ReferenceAsNewType<size_t>(&ES.Selector));
	__vmx_vmwrite(VMX_GUESTSTATE_CS_SELECTOR, ReferenceAsNewType<size_t>(&CS.Selector));
	__vmx_vmwrite(VMX_GUESTSTATE_SS_SELECTOR, ReferenceAsNewType<size_t>(&SS.Selector));
	__vmx_vmwrite(VMX_GUESTSTATE_DS_SELECTOR, ReferenceAsNewType<size_t>(&DS.Selector));
	__vmx_vmwrite(VMX_GUESTSTATE_FS_SELECTOR, ReferenceAsNewType<size_t>(&FS.Selector));
	__vmx_vmwrite(VMX_GUESTSTATE_GS_SELECTOR, ReferenceAsNewType<size_t>(&GS.Selector));
	__vmx_vmwrite(VMX_GUESTSTATE_LDTR_SELECTOR, 0);
	__vmx_vmwrite(VMX_GUESTSTATE_TR_SELECTOR, ReferenceAsNewType<size_t>(&TR.Selector));
	__vmx_vmwrite(VMX_GUESTSTATE_INTERRUPT_STATUS, ReferenceAsNewType<size_t>(&InterruptStatus));
	__vmx_vmwrite(VMX_GUESTSTATE_UINV, 0); // i think this is a direct override of the user-interrupts notification vector
	__vmx_vmwrite(VMX_GUESTSTATEF_IA32_DEBUGCTL, __readmsr(MSR_IA32_DEBUGCTL));
	__vmx_vmwrite(VMX_GUESTSTATEF_IA32_PAT, __readmsr(MSR_IA32_PAT));
	__vmx_vmwrite(VMX_GUESTSTATEF_IA32_EFER, __readmsr(MSR_IA32_EFER));
	__vmx_vmwrite(VMX_GUESTSTATEF_IA32_PERF_GLOBAL_CTRL, __readmsr(MSR_IA32_PERF_GLOBAL_CTRL));
	__vmx_vmwrite(VMX_GUESTSTATEF_IA32_BNDCFGS, __readmsr(MSR_IA32_BNDCFGS));
	__vmx_vmwrite(VMX_GUESTSTATEF_IA32_RTIT_CTL, __readmsr(MSR_IA32_RTIT_CTL));
	__vmx_vmwrite(VMX_GUESTSTATEF_IA32_LBR_CTL, __readmsr(MSR_IA32_LBR_CTL));
	__vmx_vmwrite(VMX_GUESTSTATEF_IA32_PKRS, __readmsr(MSR_IA32_PKRS));

	// host state
	__vmx_vmwrite(VMX_HOSTSTATE_CR0, __readcr0());
	__vmx_vmwrite(VMX_HOSTSTATE_CR3, __readcr3());
	__vmx_vmwrite(VMX_HOSTSTATE_CR4, __readcr4());
	__vmx_vmwrite(VMX_HOSTSTATE_RIP, (size_t)vmexits::VmExitHandler);
	__vmx_vmwrite(VMX_HOSTSTATE_RSP, (size_t)VmxPointerTableEntry.RSP);
	__vmx_vmwrite(VMX_HOSTSTATE_CS_SELECTOR, ReferenceAsNewType<size_t>(&CS.Selector));
	__vmx_vmwrite(VMX_HOSTSTATE_SS_SELECTOR, ReferenceAsNewType<size_t>(&SS.Selector));
	__vmx_vmwrite(VMX_HOSTSTATE_DS_SELECTOR, ReferenceAsNewType<size_t>(&DS.Selector));
	__vmx_vmwrite(VMX_HOSTSTATE_ES_SELECTOR, ReferenceAsNewType<size_t>(&ES.Selector));
	__vmx_vmwrite(VMX_HOSTSTATE_FS_SELECTOR, ReferenceAsNewType<size_t>(&FS.Selector));
	__vmx_vmwrite(VMX_HOSTSTATE_GS_SELECTOR, ReferenceAsNewType<size_t>(&GS.Selector));
	__vmx_vmwrite(VMX_HOSTSTATE_TR_SELECTOR, ReferenceAsNewType<size_t>(&TR.Selector));
	__vmx_vmwrite(VMX_HOSTSTATE_FS_BASE, FS.BaseAddress);
	__vmx_vmwrite(VMX_HOSTSTATE_GS_BASE, GS.BaseAddress);
	__vmx_vmwrite(VMX_HOSTSTATE_TR_BASE, TR.BaseAddress);
	__vmx_vmwrite(VMX_HOSTSTATE_GDTR_BASE, GDTR.BaseAddress);
	__vmx_vmwrite(VMX_HOSTSTATE_IDTR_BASE, IDTR.BaseAddress);
	__vmx_vmwrite(VMX_HOSTSTATE_IA32_SYSENTER_CS, __readmsr(MSR_IA32_SYSENTER_CS));
	__vmx_vmwrite(VMX_HOSTSTATE_IA32_SYSENTER_ESP, __readmsr(MSR_IA32_SYSENTER_ESP));
	__vmx_vmwrite(VMX_HOSTSTATE_IA32_SYSENTER_EIP, __readmsr(MSR_IA32_SYSENTER_EIP));
	__vmx_vmwrite(VMX_HOSTSTATEF_IA32_PERF_GLOBAL_CTRL, __readmsr(MSR_IA32_PERF_GLOBAL_CTRL));
	__vmx_vmwrite(VMX_HOSTSTATEF_IA32_PAT, __readmsr(MSR_IA32_PAT));
	__vmx_vmwrite(VMX_HOSTSTATE_IA32_INTERRUPT_SSP_TABLE_ADDR, __readmsr(MSR_IA32_INTERRUPT_SSP_TABLE_ADDR));
	__vmx_vmwrite(VMX_HOSTSTATEF_IA32_PKRS, __readmsr(MSR_IA32_PKRS));
	__vmx_vmwrite(VMX_HOSTSTATE_SSP, 0);

	// heres how to fix error code 7, create the entire hypervisor before you run anymore tests

	/* Attempted fixes for error code 7
	* Checked cr4 and cr0 validity (passed)
	* Checked reserved bits automation (passed)
	* Checked bit 55 of IA32_VMX_BASIC (passed)
	*/

	// if we pass this then hypervisor failed
	bool ErrorCode = start_vm();
	if (!ErrorCode) DbgPrintEx(0, 0, "Failure occured with error code (post-launch checks)\n"); else DbgPrintEx(0, 0, "Failure occured with no error code (pre-launch checks\n");
	CheckVmcsFailureReason((PVM_CONTROL_STRUCTURE)VmxPointerTableEntry.VMCS);
	__vmx_off();
	return HV_VMX_ENTRY_FAILED;
}

void MainFunction(PVOID Args)
{
	disable_interrupts();
	if (!InitalizeGlobalMemoryTables())
	{
		DbgPrintEx(0, 0, "Memory Tables could not be created\n");
		enable_interrupts();
		ExitThread(0);
		return;
	}

	if (!InitalizeApicIdTable())
	{
		DbgPrintEx(0, 0, "APIC Id Table could not be created\n");
		DeallocateAllDriverMemory();
		enable_interrupts();
		ExitThread(0);
		return;
	}

	if (!SetupVmxPointerTable())
	{
		DbgPrintEx(0, 0, "Vmx Pointer Table could not be created\n");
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
		DbgPrintEx(0, 0, "Could not setup APIC linkage %llu\n", ErrorCode);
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
			DbgPrintEx(0, 0, "Failed to create VMX entry [1], aborting process\n");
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
			DbgPrintEx(0, 0, "Failed to create VMX entry [2], aborting process\n");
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
			DbgPrintEx(0, 0, "Failed to create Host Stack Pointer, aborting process\n");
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
		DbgPrintEx(0, 0, "Could not virtualize the processor with code: %llu\n", ErrorCode);
		DeallocateAllDriverMemory();
		ExitThread(0);
		return;
	}

	DbgPrintEx(0, 0, "This should never be reached\n");
	ExitThread(0);
	return;
}

void DriverUnload(PDRIVER_OBJECT DriverObject) { DbgPrintEx(0, 0, "Driver unloaded\n"); }
// first 2 parameters will be ignored as this driver is going to be manual mapped
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
	if (DriverObject) DriverObject->DriverUnload = DriverUnload;

	NTSTATUS Code = 0;
	if (!NT_SUCCESS(Code = CreateThread(&Thread, MainFunction, NULL)))
	{
		DbgPrintEx(0, 0, "Driver Entry failed with code: 0x%08x\n", Code);
		return 0;
	}
	DbgPrintEx(0, 0, "Driver Entry Successful\n");
	return 0;
}