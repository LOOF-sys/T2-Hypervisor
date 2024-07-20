#include "source.hpp"
#include "functions.hpp"

using namespace functions;

namespace vmx
{
	// invalid guest state
	void InitalizeGuestState(uint64_t RIP, uint64_t RSP, uint64_t InterruptabilityState, HYPERVISOR_SUPPORT HypervisorSupport)
	{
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

		//KernelPrint("CS: %p, %p, %hu, %hu, %lu\nGS: %p, %p, %p, %hu, %hu, %lu\nTR: %p, %p, %hu, %hu, %lu\n", CS.BaseAddress, ((uint64_t)CS.SegmentLimit) & 0xFFFFFFFF, CS.Selector, __readcs(), CS.AccessRights, GS.BaseAddress, __readmsr(MSR_IA32_GS_BASE), ((uint64_t)GS.SegmentLimit) & 0xFFFFFFFF, GS.Selector, __readgs(), GS.AccessRights, TR.BaseAddress, ((uint64_t)TR.SegmentLimit) & 0xFFFFFFFF, TR.Selector, __readtr(), TR.AccessRights);

		// IDTR from cpu
		DESCRIPTOR_TABLE_REGISTER IDTR = {};
		getidt(&IDTR);

		// GDTR from cpu
		DESCRIPTOR_TABLE_REGISTER GDTR = {};
		getgdt(&GDTR);

		// Guest State
		__vmx_vmwrite(VMX_GUESTSTATE_ACTIVITY_STATE, ACTIVITY_STATE_ACTIVE);
		__vmx_vmwrite(VMX_GUESTSTATE_CR0, __readcr0());
		__vmx_vmwrite(VMX_GUESTSTATE_CR3, __readcr3());
		__vmx_vmwrite(VMX_GUESTSTATE_CR4, __readcr4());
		__vmx_vmwrite(VMX_GUESTSTATE_CS_BASE, CS.BaseAddress);
		__vmx_vmwrite(VMX_GUESTSTATE_SS_BASE, SS.BaseAddress);
		__vmx_vmwrite(VMX_GUESTSTATE_DS_BASE, DS.BaseAddress);
		__vmx_vmwrite(VMX_GUESTSTATE_ES_BASE, ES.BaseAddress);
		__vmx_vmwrite(VMX_GUESTSTATE_FS_BASE, __readmsr(MSR_IA32_FS_BASE));
		__vmx_vmwrite(VMX_GUESTSTATE_GS_BASE, __readmsr(MSR_IA32_GS_BASE));
		__vmx_vmwrite(VMX_GUESTSTATE_TR_BASE, TR.BaseAddress);
		__vmx_vmwrite(VMX_GUESTSTATE_GDTR_BASE, GDTR.BaseAddress);
		__vmx_vmwrite(VMX_GUESTSTATE_IDTR_BASE, IDTR.BaseAddress);
		__vmx_vmwrite(VMX_GUESTSTATE_DR7, 0x400);
		__vmx_vmwrite(VMX_GUESTSTATE_RSP, RSP);
		__vmx_vmwrite(VMX_GUESTSTATE_RIP, RIP);
		__vmx_vmwrite(VMX_GUESTSTATE_RFLAGS, __readeflags());
		__vmx_vmwrite(VMX_GUESTSTATE_IA32_SYSENTER_ESP, __readmsr(MSR_IA32_SYSENTER_ESP));
		__vmx_vmwrite(VMX_GUESTSTATE_IA32_SYSENTER_EIP, __readmsr(MSR_IA32_SYSENTER_EIP));
		__vmx_vmwrite(VMX_GUESTSTATE_ES_LIMIT, 0xffff);
		__vmx_vmwrite(VMX_GUESTSTATE_CS_LIMIT, 0xffff);
		__vmx_vmwrite(VMX_GUESTSTATE_SS_LIMIT, 0xffff);
		__vmx_vmwrite(VMX_GUESTSTATE_DS_LIMIT, 0xffff);
		__vmx_vmwrite(VMX_GUESTSTATE_FS_LIMIT, 0xffff);
		__vmx_vmwrite(VMX_GUESTSTATE_GS_LIMIT, 0xffff);
		__vmx_vmwrite(VMX_GUESTSTATE_LDTR_LIMIT, 0xffff); // windows doesnt use LDTR
		__vmx_vmwrite(VMX_GUESTSTATE_TR_LIMIT, TR.SegmentLimit);
		__vmx_vmwrite(VMX_GUESTSTATE_GDTR_LIMIT, GDTR.Limit);
		__vmx_vmwrite(VMX_GUESTSTATE_IDTR_LIMIT, IDTR.Limit);
		__vmx_vmwrite(VMX_GUESTSTATE_ES_ACCESS_RIGHTS, (DS.Selector.Selector ? 0xC093 : ACCESS_RIGHTS_UNUSABLE));
		__vmx_vmwrite(VMX_GUESTSTATE_CS_ACCESS_RIGHTS, 0xA09B);
		__vmx_vmwrite(VMX_GUESTSTATE_SS_ACCESS_RIGHTS, 0xC093);
		__vmx_vmwrite(VMX_GUESTSTATE_DS_ACCESS_RIGHTS, (DS.Selector.Selector ? 0xC093 : ACCESS_RIGHTS_UNUSABLE)); // pasted
		__vmx_vmwrite(VMX_GUESTSTATE_FS_ACCESS_RIGHTS, (FS.Selector.Selector ? 0xC093 : ACCESS_RIGHTS_UNUSABLE));
		__vmx_vmwrite(VMX_GUESTSTATE_GS_ACCESS_RIGHTS, (GS.Selector.Selector ? 0xC093 : ACCESS_RIGHTS_UNUSABLE));
		__vmx_vmwrite(VMX_GUESTSTATE_LDTR_ACCESS_RIGHTS, ACCESS_RIGHTS_UNUSABLE); // not used
		__vmx_vmwrite(VMX_GUESTSTATE_TR_ACCESS_RIGHTS, 0x8b);
		__vmx_vmwrite(VMX_GUESTSTATE_INTERRUPTIBILITY_STATE, ReferenceAsNewType<size_t>(&InterruptabilityState));
		__vmx_vmwrite(VMX_GUESTSTATE_SMBASE, 0x30000);
		__vmx_vmwrite(VMX_GUESTSTATE_IA32_SYSENTER_CS, __readmsr(MSR_IA32_SYSENTER_CS));
		__vmx_vmwrite(VMX_GUESTSTATEF_VMCS_LINK_POINTER, ~0ULL);
		__vmx_vmwrite(VMX_GUESTSTATE_ES_SELECTOR, ReferenceAsNewType<size_t>(&ES.Selector));
		__vmx_vmwrite(VMX_GUESTSTATE_CS_SELECTOR, ReferenceAsNewType<size_t>(&CS.Selector));
		__vmx_vmwrite(VMX_GUESTSTATE_SS_SELECTOR, ReferenceAsNewType<size_t>(&SS.Selector));
		__vmx_vmwrite(VMX_GUESTSTATE_DS_SELECTOR, ReferenceAsNewType<size_t>(&DS.Selector));
		__vmx_vmwrite(VMX_GUESTSTATE_FS_SELECTOR, ReferenceAsNewType<size_t>(&FS.Selector));
		__vmx_vmwrite(VMX_GUESTSTATE_GS_SELECTOR, ReferenceAsNewType<size_t>(&GS.Selector));
		__vmx_vmwrite(VMX_GUESTSTATE_LDTR_SELECTOR, 0);
		__vmx_vmwrite(VMX_GUESTSTATE_TR_SELECTOR, ReferenceAsNewType<size_t>(&TR.Selector));
		__vmx_vmwrite(VMX_GUESTSTATEF_IA32_DEBUGCTL, __readmsr(MSR_IA32_DEBUGCTL));
		__vmx_vmwrite(VMX_GUESTSTATEF_IA32_PAT, __readmsr(MSR_IA32_PAT));
		__vmx_vmwrite(VMX_GUESTSTATEF_IA32_EFER, __readmsr(MSR_IA32_EFER));
		__vmx_vmwrite(VMX_GUESTSTATEF_IA32_DEBUGCTL, __readmsr(MSR_IA32_DEBUGCTL));
		__vmx_vmwrite(VMX_GUESTSTATEF_IA32_PERF_GLOBAL_CTRL, __readmsr(MSR_IA32_PERF_GLOBAL_CTRL));
		__vmx_vmwrite(VMX_GUESTSTATEF_IA32_BNDCFGS, __readmsr(MSR_IA32_BNDCFGS));
		__vmx_vmwrite(VMX_GUESTSTATEF_IA32_RTIT_CTL, __readmsr(MSR_IA32_RTIT_CTL));
	}

	// windows function calls cause crashes due to IPI's so dont call them unless its for debugging
	void VmExitHandler()
	{
		functions::disable_interrupts();

		// check exiting address
		uint64_t RIP = 0;
		__vmx_vmread(VMX_GUESTSTATE_RIP, &RIP);
		//KernelPrint("vmx exited at %p\n", RIP);

		// check vmexit cause
		uint64_t VmExitReason = {};
		__vmx_vmread(VMX_EXITINFORMATION_EXIT_REASON, (size_t*)&VmExitReason);

		// vm entry failure indicator
		uint64_t Result = 0;
		*(uint32_t*)(&Result) = VmExitReason & EXIT_REASON_VM_ENTRY_FAILURE;

		// exit reason write
		uint32_t Val = VmExitReason & EXIT_REASON_BASIC_EXIT_REASON;
		memcpy((uint32_t*)Result + 1, &Val, 4);

		DebugBreakpoint((LPCSTR)Result);
		//KernelPrint("Exit Reason: %lu, %lu\n", VmExitReason & EXIT_REASON_VM_ENTRY_FAILURE, VmExitReason & EXIT_REASON_BASIC_EXIT_REASON);
		functions::enable_interrupts();
		if (!ASM_SUCCESS(__vmx_vmresume()))
		{
			KernelPrint("vmresume failed\n");
			return;
		}
	}

	void InitalizeHostState(PVMX_POINTER_TABLE_ENTRY VmxPointerTableEntry)
	{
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

		// IDTR from cpu
		DESCRIPTOR_TABLE_REGISTER IDTR = {};
		getidt(&IDTR);

		// GDTR from cpu
		DESCRIPTOR_TABLE_REGISTER GDTR = {};
		getgdt(&GDTR);

		__vmx_vmwrite(VMX_HOSTSTATE_CR0, ControlRegisterSetReservedBits(__readcr0(), MSR_IA32_VMX_CR0_FIXED0, MSR_IA32_VMX_CR0_FIXED1));
		__vmx_vmwrite(VMX_HOSTSTATE_CR3, __readcr3());
		__vmx_vmwrite(VMX_HOSTSTATE_CR4, ControlRegisterSetReservedBits(__readcr4(), MSR_IA32_VMX_CR4_FIXED0, MSR_IA32_VMX_CR4_FIXED1));
		__vmx_vmwrite(VMX_HOSTSTATE_RIP, (size_t)VmExitHandler);
		__vmx_vmwrite(VMX_HOSTSTATE_RSP, (size_t)VmxPointerTableEntry->RSP);
		__vmx_vmwrite(VMX_HOSTSTATE_CS_SELECTOR, ReferenceAsNewType<size_t>(&CS.Selector));
		__vmx_vmwrite(VMX_HOSTSTATE_SS_SELECTOR, ReferenceAsNewType<size_t>(&SS.Selector));
		__vmx_vmwrite(VMX_HOSTSTATE_DS_SELECTOR, ReferenceAsNewType<size_t>(&DS.Selector));
		__vmx_vmwrite(VMX_HOSTSTATE_ES_SELECTOR, ReferenceAsNewType<size_t>(&ES.Selector));
		__vmx_vmwrite(VMX_HOSTSTATE_FS_SELECTOR, ReferenceAsNewType<size_t>(&FS.Selector));
		__vmx_vmwrite(VMX_HOSTSTATE_GS_SELECTOR, ReferenceAsNewType<size_t>(&GS.Selector));
		__vmx_vmwrite(VMX_HOSTSTATE_TR_SELECTOR, ReferenceAsNewType<size_t>(&TR.Selector));
		__vmx_vmwrite(VMX_HOSTSTATE_FS_BASE, __readmsr(MSR_IA32_FS_BASE));
		__vmx_vmwrite(VMX_HOSTSTATE_GS_BASE, __readmsr(MSR_IA32_GS_BASE));
		__vmx_vmwrite(VMX_HOSTSTATE_TR_BASE, TR.BaseAddress);
		__vmx_vmwrite(VMX_HOSTSTATE_GDTR_BASE, GDTR.BaseAddress);
		__vmx_vmwrite(VMX_HOSTSTATE_IDTR_BASE, IDTR.BaseAddress);
		__vmx_vmwrite(VMX_HOSTSTATE_IA32_SYSENTER_CS, __readmsr(MSR_IA32_SYSENTER_CS));
		__vmx_vmwrite(VMX_HOSTSTATE_IA32_SYSENTER_ESP, __readmsr(MSR_IA32_SYSENTER_ESP));
		__vmx_vmwrite(VMX_HOSTSTATE_IA32_SYSENTER_EIP, __readmsr(MSR_IA32_SYSENTER_EIP));
		__vmx_vmwrite(VMX_HOSTSTATEF_IA32_PAT, __readmsr(MSR_IA32_PAT));
		__vmx_vmwrite(VMX_HOSTSTATEF_IA32_EFER, __readmsr(MSR_IA32_EFER));
		__vmx_vmwrite(VMX_HOSTSTATEF_IA32_PERF_GLOBAL_CTRL, __readmsr(MSR_IA32_PERF_GLOBAL_CTRL));
	}

	HYPERVISOR_SUPPORT InitializeControlFields(CONTROL_FIELDS_TYPE CFT)
	{
		PIN_BASED_VM_EXECUTION_CONTROLS PinBasedVmExecutionControls = {};
		PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS PrimaryProcessorBasedVmExecutionControls = {};
		SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS SecondaryProcessorBasedVmExecutionControls = {};
		PRIMARY_VM_EXIT_CONTROLS PrimaryVmExitControls = {};
		VM_ENTRY_CONTROLS VmEntryControls = {};
		EXCEPTION_BITMAP ExceptionBitmap = {};

		// set all reserved bits of the controls fields
		uint64_t VmxBasicBit55 = readvmxbasic();
		VmxBasicBit55 = (VmxBasicBit55 & IA32_VMX_BASIC_BIT55) != 0;
		uint32_t ia32_vmx_entry_ctls = VmxBasicBit55 ? MSR_IA32_VMX_TRUE_ENTRY_CTLS : MSR_IA32_VMX_ENTRY_CTLS;
		uint32_t ia32_vmx_procbased_cts = VmxBasicBit55 ? MSR_IA32_VMX_TRUE_PROCBASED_CTLS : MSR_IA32_VMX_PROCBASED_CTLS;
		uint32_t ia32_vmx_procbased2_cts = MSR_IA32_VMX_PROCBASED_CTLS2;
		uint32_t ia32_pinbased_ctls = VmxBasicBit55 ? MSR_IA32_VMX_TRUE_PINBASED_CTLS : MSR_IA32_VMX_PINBASED_CTLS;
		uint32_t ia32_vmx_exit_ctls = VmxBasicBit55 ? MSR_IA32_VMX_TRUE_EXIT_CTLS : MSR_IA32_VMX_EXIT_CTLS;

		// set all reserved bits in the fields (secondary controls might be messed up idk)
		AutoSetupVMCSField(ia32_pinbased_ctls, (uint32_t*)&PinBasedVmExecutionControls);
		AutoSetupVMCSField(ia32_vmx_procbased_cts, (uint32_t*)&PrimaryProcessorBasedVmExecutionControls);
		AutoSetupVMCSField(ia32_vmx_procbased2_cts, (uint32_t*)&SecondaryProcessorBasedVmExecutionControls);
		AutoSetupVMCSField(ia32_vmx_exit_ctls, (uint32_t*)&PrimaryVmExitControls);
		AutoSetupVMCSField(ia32_vmx_entry_ctls, (uint32_t*)&VmEntryControls);

		// bare minimum for a hypervisor
		PrimaryVmExitControls.HostAddressSpaceSize = true; // required cause indicates the cpu is x64
		PrimaryProcessorBasedVmExecutionControls.UseMSRBitmaps = __USE_MSR_BITMAPS__; // msrs spoofing
		//SetControlInControls((uint32_t*)&SecondaryProcessorBasedVmExecutionControls, SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_UNRESTRICTED_GUEST, ia32_vmx_procbased2_cts);
		//SetControlInControls((uint32_t*)&PrimaryProcessorBasedVmExecutionControls, PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ACTIVATE_SECONDARY_CONTROLS, ia32_vmx_procbased_cts);
		SetControlInControls((uint32_t*)&VmEntryControls, VM_ENTRY_CONTROLS_IA32E_GUEST_MODE, ia32_vmx_entry_ctls); // put the vm in x64 mode
		SetControlInControls((uint32_t*)&VmEntryControls, VM_ENTRY_CONTROLS_DEACTIVATE_DUAL_MONITOR_TREATMENT, ia32_vmx_entry_ctls);

		// debugger for shit cpus
		if (CFT == CFT_BASIC_DEBUGGER)
		{
			SecondaryProcessorBasedVmExecutionControls.EnableEPT = true;
			SetControlInControls((uint32_t*)&SecondaryProcessorBasedVmExecutionControls, SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_PML, ia32_vmx_procbased2_cts);
			memset(&ExceptionBitmap, 0xFF, sizeof(ExceptionBitmap)); // enable all exceptions
		}

		// lock in and write all of the decided controls
		__vmx_vmwrite(VMX_CONTROLS_PIN_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&PinBasedVmExecutionControls));
		__vmx_vmwrite(VMX_CONTROLS_PRIMARY_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&PrimaryProcessorBasedVmExecutionControls));
		__vmx_vmwrite(VMX_CONTROLS_SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&SecondaryProcessorBasedVmExecutionControls));
		__vmx_vmwrite(VMX_CONTROLS_PRIMARY_VM_EXIT_CONTROLS, ReferenceAsNewType<size_t>(&PrimaryVmExitControls));
		__vmx_vmwrite(VMX_CONTROLS_VM_ENTRY_CONTROLS, ReferenceAsNewType<size_t>(&VmEntryControls));

		return HVS_CPU11;
	}
}