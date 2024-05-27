#include "source.hpp"
#include "functions.hpp"
#include "vmexits.hpp"

using namespace functions;

namespace vmx
{
	// invalid guest state
	void InitalizeGuestState(uint64_t RIP, uint64_t RSP, INTERRUPTIBILITY_STATE InterruptabilityState)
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

		// Guest State
		__vmx_vmwrite(VMX_GUESTSTATE_ACTIVITY_STATE, 0);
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
		__vmx_vmwrite(VMX_HOSTSTATE_RIP, (size_t)vmexits::VmExitHandler);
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

	void InitializeControlFields(CONTROL_FIELDS_TYPE CFT)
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
		AutoSetupVMCSField(VmxBasicBit55 ? MSR_IA32_VMX_TRUE_PINBASED_CTLS : MSR_IA32_VMX_PINBASED_CTLS, (uint32_t*)&PinBasedVmExecutionControls);
		AutoSetupVMCSField(VmxBasicBit55 ? MSR_IA32_VMX_TRUE_PROCBASED_CTLS : MSR_IA32_VMX_PROCBASED_CTLS, (uint32_t*)&PrimaryProcessorBasedVmExecutionControls);
		AutoSetupVMCSField(MSR_IA32_VMX_PROCBASED_CTLS2, (uint32_t*)&SecondaryProcessorBasedVmExecutionControls);
		AutoSetupVMCSField(VmxBasicBit55 ? MSR_IA32_VMX_TRUE_EXIT_CTLS : MSR_IA32_VMX_EXIT_CTLS, (uint32_t*)&PrimaryVmExitControls);
		AutoSetupVMCSField(VmxBasicBit55 ? MSR_IA32_VMX_TRUE_ENTRY_CTLS : MSR_IA32_VMX_ENTRY_CTLS, (uint32_t*)&VmEntryControls);

		PrimaryVmExitControls.HostAddressSpaceSize = true; // required cause indicates the cpu is x64
		PrimaryProcessorBasedVmExecutionControls.UseMSRBitmaps = __USE_MSR_BITMAPS__; // msrs spoofing
		if (ControlIsValid32(SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_UNRESTRICTED_GUEST, MSR_IA32_VMX_PROCBASED_CTLS2)) SecondaryProcessorBasedVmExecutionControls.UnrestrictedGuest = true;
		if (ControlIsValid32(VM_ENTRY_CONTROLS_DEACTIVATE_DUAL_MONITOR_TREATMENT, VmxBasicBit55 ? MSR_IA32_VMX_TRUE_ENTRY_CTLS : MSR_IA32_VMX_ENTRY_CTLS)) VmEntryControls.DeactivateDualMonitorTreatment = true;
		if (ControlIsValid32(PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ACTIVATE_SECONDARY_CONTROLS, VmxBasicBit55 ? MSR_IA32_VMX_TRUE_PROCBASED_CTLS : MSR_IA32_VMX_TRUE_PROCBASED_CTLS)) PrimaryProcessorBasedVmExecutionControls.ActivateSecondaryControls = true;
		memset(&ExceptionBitmap, 0xFF, sizeof(ExceptionBitmap)); // enable all exceptions

		if (CFT == CFT_BASIC_DEBUGGER)
		{
			SecondaryProcessorBasedVmExecutionControls.EnableEPT = true;
			if (ControlIsValid32(SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_PML, MSR_IA32_VMX_PROCBASED_CTLS2)) SecondaryProcessorBasedVmExecutionControls.EnablePageModificationLog = true;
			memset(&ExceptionBitmap, 0xFF, sizeof(ExceptionBitmap)); // enable all exceptions
		}

		__vmx_vmwrite(VMX_CONTROLS_PIN_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&PinBasedVmExecutionControls));
		__vmx_vmwrite(VMX_CONTROLS_PRIMARY_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&PrimaryProcessorBasedVmExecutionControls));
		__vmx_vmwrite(VMX_CONTROLS_SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS, ReferenceAsNewType<size_t>(&SecondaryProcessorBasedVmExecutionControls));
		__vmx_vmwrite(VMX_CONTROLS_PRIMARY_VM_EXIT_CONTROLS, ReferenceAsNewType<size_t>(&PrimaryVmExitControls));
		__vmx_vmwrite(VMX_CONTROLS_VM_ENTRY_CONTROLS, ReferenceAsNewType<size_t>(&VmEntryControls));
	}
}