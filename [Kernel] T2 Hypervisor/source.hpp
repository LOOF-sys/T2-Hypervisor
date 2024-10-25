#include <ntifs.h>
#include <windef.h>
#include <ntstrsafe.h>
#include <initguid.h>
#include <wdm.h>
#include <intrin.h>

#define TEST_MODE 1
#define ArraySize(array) (sizeof(array) / sizeof(array[0]))
#define PAGE_SIZE 0x1000
#define ServicesDirectoryA(drivername) "\\Registry\\Machine\\System\\CurrentControlSet\\Services\\"##drivername
#define ServicesDirectoryW(drivername) L"\\Registry\\Machine\\System\\CurrentControlSet\\Services\\"##drivername
#define DriverDirectory(drivername) "\\SystemRoot\\System32\\drivers\\"##drivername
#define DriverDirectoryA(drivername) "\\SystemRoot\\System32\\drivers\\"##drivername
#define DriverDirectoryW(drivername) L"\\SystemRoot\\System32\\drivers\\"##drivername
#define CDriverDirectoryA(drivername) "C:\\Windows\\System32\\drivers\\"##drivername
#define CDriverDirectoryW(drivername) L"C:\\Windows\\System32\\drivers\\"##drivername
#define CEDriverDirectoryA(drivername) "\\??\\C:\\Windows\\System32\\drivers\\"##drivername
#define CEDriverDirectoryW(drivername) L"\\??\\C:\\Windows\\System32\\drivers\\"##drivername
#define SystemDirectoryA(filename) "\\SystemRoot\\System32\\"##filename
#define SystemDirectoryW(filename) L"\\SystemRoot\\System32\\"##filename
#define CSystemDirectoryA(filename) "C:\\Windows\\System32\\"##filename
#define CSystemDirectoryW(filename) L"C:\\Windows\\System32\\"##filename
#define CESystemDirectoryA(filename) "\\??\\C:\\Windows\\System32\\"##filename
#define CESystemDirectoryW(filename) L"\\??\\C:\\Windows\\System32\\"##filename
#define NULLSPACE
#define NPTR nullptr
#define ASM_SUCCESS(value) (!(value))
#define FUNCTIONS_SUCCESS(value) (!(value))
#define SERVICE_NAME "Hypervisor"
#define SERVICE_NAMEA "Hypervisor"
#define SERVICE_NAMEW L"Hypervisor"
#define LOWER_QWORD(value) (value & 0xFFFFFFFF)
#define LOWER_DWORD(value) (value & 0xFFFF)
#define UPPER_QWORD(value) (value >> 32)
#define UPPER_DWORD(value) (value >> 16)
#define InitalizeVmOperandEncodingField(Field, accessType, index, fieldType, fieldWidth) Field.AccessType = accessType; Field.Index = index; Field.FieldType = fieldType; Field.FieldWidth = fieldWidth
#define USING_STDCOUT std::ostream std_cout; std::nl_specifier std_endl
#define APIC_ID_TABLE_SIZE 0xff
#define IGNORE_C6011(pointer) if (!pointer);

// processor type
#define __INTEL_GENERATION__ 11

#define CPU_RESERVED_RANGE_MIN 0x40000000
#define CPU_RESERVED_RANGE_MAX 0x4FFFFFFF

/* EFLAGS register bits */
#define RFLAGS_TRAP_FLAG (1ull << 9)

/* vmexit codes */
#define EXIT_CODE_CPUID 10
#define EXIT_CODE_GETSEC 11
#define EXIT_CODE_HLT 12
#define EXIT_CODE_INVD 13
#define EXIT_CODE_VMCALL 18
#define EXIT_CODE_RDMSR 31
#define EXIT_CODE_WRMSR 32
#define EXIT_CODE_XSETBV 55
#define EXIT_CODE_TRIPLE_FAULT 2
#define EXIT_CODE_INIT 3
#define EXIT_CODE_TASK_SWITCH 9
#define EXIT_CODE_MONITOR_TRAP_FLAG 37
#define EXIT_CODE_EXCEPTION 0

/* vmx encodings */
#define VMX_TYPE_FULLTYPE 0
#define VMX_TYPE_HIGHTYPE 1
#define VMX_CATEGORY_CONTROL_FIELDS 0
#define VMX_CATEGORY_VMEXIT_INFORMATION 0x400
#define VMX_CATEGORY_GUEST_STATE 0x800
#define VMX_CATEGORY_HOST_STATE 0xC00
#define VMX_WIDTH_16 0
#define VMX_WIDTH_64 0x2000
#define VMX_WIDTH_32 0x4000
#define VMX_WIDTH_NATRUAL 0x6000
#define VMX_INDEX32_INSTRUCTION_ERROR 0
#define VMX_INDEX32_EXIT_REASON 2

/* pre-defined vmx macros */
#define VMX_GUESTSTATE_CR0 0x6800
#define VMX_GUESTSTATE_CR3 0x6802
#define VMX_GUESTSTATE_CR4 0x6804
#define VMX_GUESTSTATE_ES_BASE 0x6806
#define VMX_GUESTSTATE_CS_BASE 0x6808
#define VMX_GUESTSTATE_SS_BASE 0x680A
#define VMX_GUESTSTATE_DS_BASE 0x680C
#define VMX_GUESTSTATE_FS_BASE 0x680E
#define VMX_GUESTSTATE_GS_BASE 0x6810
#define VMX_GUESTSTATE_LDTR_BASE 0x6812
#define VMX_GUESTSTATE_TR_BASE 0x6814
#define VMX_GUESTSTATE_GDTR_BASE 0x6816
#define VMX_GUESTSTATE_IDTR_BASE 0x6818
#define VMX_GUESTSTATE_DR7 0x681A
#define VMX_GUESTSTATE_RSP 0x681C
#define VMX_GUESTSTATE_RIP 0x681E
#define VMX_GUESTSTATE_RFLAGS 0x6820
#define VMX_GUESTSTATE_PENDING_DEBUG_EXCEPTIONS 0x6822
#define VMX_GUESTSTATE_IA32_SYSENTER_ESP 0x6824
#define VMX_GUESTSTATE_IA32_SYSENTER_EIP 0x6826
#define VMX_GUESTSTATE_IA32_S_CET 0x6828
#define VMX_GUESTSTATE_SSP 0x682A
#define VMX_GUESTSTATE_IA32_INTERRUPT_SSP_TABLE_ADDR 0x682C
#define VMX_GUESTSTATE_ES_LIMIT 0x4800
#define VMX_GUESTSTATE_CS_LIMIT 0x4802
#define VMX_GUESTSTATE_SS_LIMIT 0x4804
#define VMX_GUESTSTATE_DS_LIMIT 0x4806
#define VMX_GUESTSTATE_FS_LIMIT 0x4808
#define VMX_GUESTSTATE_GS_LIMIT 0x480A
#define VMX_GUESTSTATE_LDTR_LIMIT 0x480C
#define VMX_GUESTSTATE_TR_LIMIT 0x480E
#define VMX_GUESTSTATE_GDTR_LIMIT 0x4810
#define VMX_GUESTSTATE_IDTR_LIMIT 0x4812
#define VMX_GUESTSTATE_ES_ACCESS_RIGHTS 0x4814
#define VMX_GUESTSTATE_CS_ACCESS_RIGHTS 0x4816
#define VMX_GUESTSTATE_SS_ACCESS_RIGHTS 0x4818
#define VMX_GUESTSTATE_DS_ACCESS_RIGHTS 0x481A
#define VMX_GUESTSTATE_FS_ACCESS_RIGHTS 0x481C
#define VMX_GUESTSTATE_GS_ACCESS_RIGHTS 0x481E
#define VMX_GUESTSTATE_LDTR_ACCESS_RIGHTS 0x4820
#define VMX_GUESTSTATE_TR_ACCESS_RIGHTS 0x4822
#define VMX_GUESTSTATE_INTERRUPTIBILITY_STATE 0x4824
#define VMX_GUESTSTATE_ACTIVITY_STATE 0x4826
#define VMX_GUESTSTATE_SMBASE 0x4828
#define VMX_GUESTSTATE_IA32_SYSENTER_CS 0x482A
#define VMX_GUESTSTATE_VMX_PREEMPTION_TIMER 0x482E
#define VMX_GUESTSTATEF_VMCS_LINK_POINTER 0x2800 // full
#define VMX_GUESTSTATEH_VMCS_LINK_POINTER 0x2801 // high
#define VMX_GUESTSTATE_ES_SELECTOR 0x800
#define VMX_GUESTSTATE_CS_SELECTOR 0x802
#define VMX_GUESTSTATE_SS_SELECTOR 0x804
#define VMX_GUESTSTATE_DS_SELECTOR 0x806
#define VMX_GUESTSTATE_FS_SELECTOR 0x808
#define VMX_GUESTSTATE_GS_SELECTOR 0x80A
#define VMX_GUESTSTATE_LDTR_SELECTOR 0x80C
#define VMX_GUESTSTATE_TR_SELECTOR 0x80E
#define VMX_GUESTSTATE_INTERRUPT_STATUS 0x810
#define VMX_GUESTSTATE_PML_INDEX 0x812
#define VMX_GUESTSTATE_UINV 0x814
#define VMX_GUESTSTATEF_IA32_DEBUGCTL 0x2802
#define VMX_GUESTSTATEH_IA32_DEBUGCTL 0x2803
#define VMX_GUESTSTATEF_IA32_PAT 0x2804
#define VMX_GUESTSTATEH_IA32_PAT 0x2805
#define VMX_GUESTSTATEF_IA32_EFER 0x2806
#define VMX_GUESTSTATEH_IA32_EFER 0x2807
#define VMX_GUESTSTATEF_IA32_PERF_GLOBAL_CTRL 0x2808
#define VMX_GUESTSTATEH_IA32_PERF_GLOBAL_CTRL 0x2809
#define VMX_GUESTSTATEF_PDPTE0 0x280A
#define VMX_GUESTSTATEH_PDPTE0 0x280B
#define VMX_GUESTSTATEF_PDPTE1 0x280C
#define VMX_GUESTSTATEH_PDPTE1 0x280D
#define VMX_GUESTSTATEF_PDPTE2 0x280E
#define VMX_GUESTSTATEH_PDPTE2 0x280F
#define VMX_GUESTSTATEF_PDPTE3 0x2810
#define VMX_GUESTSTATEH_PDPTE3 0x2811
#define VMX_GUESTSTATEF_IA32_BNDCFGS 0x2812
#define VMX_GUESTSTATEH_IA32_BNDCFGS 0x2813
#define VMX_GUESTSTATEF_IA32_RTIT_CTL 0x2814
#define VMX_GUESTSTATEH_IA32_RTIT_CTL 0x2815
#define VMX_GUESTSTATEF_IA32_LBR_CTL 0x2816
#define VMX_GUESTSTATEH_IA32_LBR_CTL 0x2817
#define VMX_GUESTSTATEF_IA32_PKRS 0x2818
#define VMX_GUESTSTATEH_IA32_PKRS 0x2819

#define VMX_HOSTSTATE_CR0 0x6C00
#define VMX_HOSTSTATE_CR3 0x6C02
#define VMX_HOSTSTATE_CR4 0x6C04
#define VMX_HOSTSTATE_FS_BASE 0x6C06
#define VMX_HOSTSTATE_GS_BASE 0x6C08
#define VMX_HOSTSTATE_TR_BASE 0x6C0A
#define VMX_HOSTSTATE_GDTR_BASE 0x6C0C
#define VMX_HOSTSTATE_IDTR_BASE 0x6C0E
#define VMX_HOSTSTATE_IA32_SYSENTER_ESP 0x6C10
#define VMX_HOSTSTATE_IA32_SYSENTER_EIP 0x6C12
#define VMX_HOSTSTATE_RSP 0x6C14
#define VMX_HOSTSTATE_RIP 0x6C16
#define VMX_HOSTSTATE_IA32_S_CET 0x6C18
#define VMX_HOSTSTATE_SSP 0x6C1A
#define VMX_HOSTSTATE_IA32_INTERRUPT_SSP_TABLE_ADDR 0x6C1C
#define VMX_HOSTSTATE_IA32_SYSENTER_CS 0x4C00
#define VMX_HOSTSTATEF_IA32_PAT 0x2C00
#define VMX_HOSTSTATEH_IA32_PAT 0x2C01
#define VMX_HOSTSTATEF_IA32_EFER 0x2C02
#define VMX_HOSTSTATEH_IA32_EFER 0x2C03
#define VMX_HOSTSTATEF_IA32_PERF_GLOBAL_CTRL 0x2C04
#define VMX_HOSTSTATEH_IA32_PERF_GLOBAL_CTRL 0x2C05
#define VMX_HOSTSTATEF_IA32_PKRS 0x2C06
#define VMX_HOSTSTATEH_IA32_PKRS 0x2C07
#define VMX_HOSTSTATE_ES_SELECTOR 0xC00
#define VMX_HOSTSTATE_CS_SELECTOR 0xC02
#define VMX_HOSTSTATE_SS_SELECTOR 0xC04
#define VMX_HOSTSTATE_DS_SELECTOR 0xC06
#define VMX_HOSTSTATE_FS_SELECTOR 0xC08
#define VMX_HOSTSTATE_GS_SELECTOR 0xC0A
#define VMX_HOSTSTATE_TR_SELECTOR 0xC0C

#define VMX_CONTROLS_PIN_BASED_VM_EXECUTION_CONTROLS 0x4000
#define VMX_CONTROLS_PRIMARY_BASED_VM_EXECUTION_CONTROLS 0x4002
#define VMX_CONTROLS_EXCEPTION_BITMAP 0x4004
#define VMX_CONTROLS_PAGE_FAULT_ERROR_CODE_MASK 0x4006
#define VMX_CONTROLS_PAGE_FAULT_ERROR_CODE_MATCH 0x4008
#define VMX_CONTROLS_CR3_TARGET_COUNT 0x400A
#define VMX_CONTROLS_PRIMARY_VM_EXIT_CONTROLS 0x400C
#define VMX_CONTROLS_VM_EXIT_MSR_STORE_COUNT 0x400E
#define VMX_CONTROLS_VM_EXIT_MSR_LOAD_COUNT 0x4010
#define VMX_CONTROLS_VM_ENTRY_CONTROLS 0x4012
#define VMX_CONTROLS_MSR_LOAD_COUNT 0x4014
#define VMX_CONTROLS_INTERRUPTION_INFORMATION_FIELD 0x4016
#define VMX_CONTROLS_EXCEPTION_ERROR_CODE 0x4018
#define VMX_CONTROLS_INSTRUCTION_LENGTH 0x401A
#define VMX_CONTROLS_TPR_THRESHOLD 0x401C
#define VMX_CONTROLS_SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS 0x401E
#define VMX_CONTROLS_PLE_GAP 0x4020
#define VMX_CONTROLS_PLE_WINDOW 0x4022
#define VMX_CONTROLS_CR0_GH_MASK 0x6000
#define VMX_CONTROLS_CR4_GH_MASK 0x6002
#define VMX_CONTROLS_CR0_READSHADOW 0x6004
#define VMX_CONTROLS_CR4_READSHADOW 0x6006
#define VMX_CONTROLS_CR3_TARGET_VALUE_0 0x6008
#define VMX_CONTROLS_CR3_TARGET_VALUE_1 0x600A
#define VMX_CONTROLS_CR3_TARGET_VALUE_2 0x600C
#define VMX_CONTROLS_CR3_TARGET_VALUE_3 0x600E
#define VMX_CONTROLSF_ADDRESS_OF_IO_BITMAP_A 0x2000
#define VMX_CONTROLSH_ADDRESS_OF_IO_BITMAP_A 0x2001
#define VMX_CONTROLSF_ADDRESS_OF_IO_BITMAP_B 0x2002
#define VMX_CONTROLSH_ADDRESS_OF_IO_BITMAP_B 0x2003
#define VMX_CONTROLSF_ADDRESS_OF_MSR_BITMAPS 0x2004
#define VMX_CONTROLSH_ADDRESS_OF_MSR_BITMAPS 0x2005
#define VMX_CONTROLSF_VMEXIT_MSR_STORE_ADDRESS 0x2006
#define VMX_CONTROLSH_VMEXIT_MSR_STORE_ADDRESS 0x2007
#define VMX_CONTROLSF_VMEXIT_MSR_LOAD_ADDRESS 0x2008
#define VMX_CONTROLSH_VMEXIT_MSR_LOAD_ADDRESS 0x2009
#define VMX_CONTROLSF_VMENTRY_MSR_LOAD_ADDRESS 0x200A
#define VMX_CONTROLSH_VMENTRY_MSR_LOAD_ADDRESS 0x200B
#define VMX_CONTROLSF_EXECUTIVE_VMCS_POINTER 0x200C
#define VMX_CONTROLSH_EXECUTIVE_VMCS_POINTER 0x200D
#define VMX_CONTROLSF_PML_ADDRESS 0x200E
#define VMX_CONTROLSH_PML_ADDRESS 0x200F
#define VMX_CONTROLSF_TSC_OFFSET 0x2010
#define VMX_CONTROLSH_TSC_OFFSET 0x2011
#define VMX_CONTROLSF_VIRTUAL_APIC_ADDRESS 0x2012
#define VMX_CONTROLSH_VIRTUAL_APIC_ADDRESS 0x2013
#define VMX_CONTROLSF_APIC_ACCESS_ADDRESS 0x2014
#define VMX_CONTROLSH_APIC_ACCESS_ADDRESS 0x2015
#define VMX_CONTROLSF_POSTED_INTERRUPT_DESCRIPTOR_ADDRESS 0x2016
#define VMX_CONTROLSH_POSTED_INTERRUPT_DESCRIPTOR_ADDRESS 0x2017
#define VMX_CONTROLSF_VM_FUNCTION_CONTROLS 0x2018
#define VMX_CONTROLSH_VM_FUNCTION_CONTROLS 0x2019
#define VMX_CONTROLSF_EPT_POINTER 0x201A
#define VMX_CONTROLSH_EPT_POINTER 0x201B
#define VMX_CONTROLSF_EOI_EXITBITMAP_0 0x201C
#define VMX_CONTROLSH_EOI_EXITBITMAP_0 0x201D
#define VMX_CONTROLSF_EOI_EXITBITMAP_1 0x201E
#define VMX_CONTROLSH_EOI_EXITBITMAP_1 0x201F
#define VMX_CONTROLSF_EOI_EXITBITMAP_2 0x2020
#define VMX_CONTROLSH_EOI_EXITBITMAP_2 0x2021
#define VMX_CONTROLSF_EOI_EXITBITMAP_3 0x2022
#define VMX_CONTROLSH_EOI_EXITBITMAP_3 0x2023
#define VMX_CONTROLSF_EPT_POINTER_LIST 0x2024
#define VMX_CONTROLSH_EPT_POINTER_LIST 0x2025
#define VMX_CONTROLSF_VMREAD_BITMAP_ADDRESS 0x2026
#define VMX_CONTROLSH_VMREAD_BITMAP_ADDRESS 0x2027
#define VMX_CONTROLSF_VMWRITE_BITMAP_ADDRESS 0x2028
#define VMX_CONTROLSH_VMWRITE_BITMAP_ADDRESS 0x2029
#define VMX_CONTROLSF_VIRTUALIZATION_EXCEPTION_INFORMATION_ADDRESS 0x202A
#define VMX_CONTROLSH_VIRTUALIZATION_EXCEPTION_INFORMATION_ADDRESS 0x202B
#define VMX_CONTROLSF_XSS_EXITING_BITMAP 0x202C
#define VMX_CONTROLSH_XSS_EXITING_BITMAP 0x202D
#define VMX_CONTROLSF_ENCLS_EXITING_BITMAP 0x202E
#define VMX_CONTROLSH_ENCLS_EXITING_BITMAP 0x202F
#define VMX_CONTROLSF_SUB_PAGE_PERMISSION_POINTER_TABLE 0x2030
#define VMX_CONTROLSH_SUB_PAGE_PERMISSION_POINTER_TABLE 0x2031
#define VMX_CONTROLSF_TSC_MULTIPLIER 0x2032
#define VMX_CONTROLSH_TSC_MULTIPLIER 0x2033
#define VMX_CONTROLS_VIRTUAL_PROCESSOR_IDENTIFIER 0
#define VMX_CONTROLS_POSTED_INTERRUPT_NOTIFICATION_VECTOR 0x2
#define VMX_CONTROLS_EPTP_INDEX 0x4
#define VMX_CONTROLSF_TERITARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS 0x2034
#define VMX_CONTROLSH_TERITARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS 0x2035
#define VMX_CONTROLSF_ENCLV_EXITING_BITMAP 0x2036
#define VMX_CONTROLSH_ENCLV_EXITING_BITMAP 0x2037
#define VMX_CONTROLSF_LOW_PASID_DIRECTORY_ADDRESS 0x2038
#define VMX_CONTROLSH_LOW_PASID_DIRECTORY_ADDRESS 0x2039
#define VMX_CONTROLSF_HIGH_PASID_DIRECTORY_ADDRESS 0x203A
#define VMX_CONTROLSH_HIGH_PASID_DIRECTORY_ADDRESS 0x203B
#define VMX_CONTROLSF_SHARED_ETP_POINTER 0x203C
#define VMX_CONTROLSH_SHARED_ETP_POINTER 0x203D
#define VMX_CONTROLSF_PCONFIG_EXITING_BITMAP 0x203E
#define VMX_CONTROLSH_PCONFIG_EXITING_BITMAP 0x203F
#define VMX_CONTROLSF_HYPERVISOR_MANAGED_LINEAR_ADDRESS_TRANSLATION_POINTER 0x2040
#define VMX_CONTROLSH_HYPERVISOR_MANAGED_LINEAR_ADDRESS_TRANSLATION_POINTER 0x2041
#define VMX_CONTROLSF_HYPERVISOR_PID_POINTER_TABLE_ADDRESS 0x2042
#define VMX_CONTROLSH_HYPERVISOR_PID_POINTER_TABLE_ADDRESS 0x2043
#define VMX_CONTROLSF_SECONDARY_VM_EXIT_CONTROLS 0x2044
#define VMX_CONTROLSH_SECONDARY_VM_EXIT_CONTROLS 0x2045

#define VMX_EXITINFORMATION_INSTRUCTION_ERROR 0x4400
#define VMX_EXITINFORMATION_EXIT_REASON 0x4402
#define VMX_EXITINFORMATION_VM_EXIT_INTERRUPT_INFORMATION 0x4404
#define VMX_EXITINFORMATION_VM_EXIT_INSTRUCTION_LENGTH 0x440C
#define VMX_EXITINFORMATION_VM_EXIT_INSTRUCTION_INFORMATION 0x440E

/* And operations */
#define IA32_VMX_BASIC_BIT55 0x80000000000000

/* MSRS */
#define MSR_IA32_VMX_BASIC 0x480
#define MSR_IA32_SYSENTER_ESP 0x175
#define MSR_IA32_SYSENTER_EIP 0x176
#define MSR_IA32_INTERRUPT_SSP_TABLE_ADDR 0x6A8
#define MSR_IA32_SYSENTER_CS 0x174
#define MSR_IA32_DEBUGCTL 0x1D9
#define MSR_IA32_PAT 0x277
#define MSR_IA32_EFER 0xC0000080
#define MSR_IA32_PERF_GLOBAL_CTRL 0x38F
#define MSR_IA32_BNDCFGS 0xD90
#define MSR_IA32_RTIT_CTL 0x570
#if (__INTEL_GENERATION__ >= 14)
#define MSR_IA32_S_CET 0x6A2
#define MSR_IA32_LBR_CTL 0x14CE
#define MSR_IA32_PKRS 0x6E1
#endif
#define MSR_IA32_FS_BASE 0xC0000100
#define MSR_IA32_GS_BASE 0xC0000101
#define MSR_IA32_KERNEL_GS_BASE 0xC0000102
// Pin Based Vm Execution Controls
#define MSR_IA32_VMX_TRUE_PINBASED_CTLS 0x48D
#define MSR_IA32_VMX_PINBASED_CTLS 0x481
// Primary Processor Based Vm Execution Controls
#define MSR_IA32_VMX_TRUE_PROCBASED_CTLS 0x48E
#define MSR_IA32_VMX_PROCBASED_CTLS 0x482
// Secondary Processor Based Vm Execution Controls
#define MSR_IA32_VMX_PROCBASED_CTLS2 0x48B
// Teritary Processor Based Vm Execution Controls
#define MSR_IA32_VMX_PROCBASED_CTLS3 0x492
// Primary VM Exit Controls
#define MSR_IA32_VMX_TRUE_EXIT_CTLS 0x48F
#define MSR_IA32_VMX_EXIT_CTLS 0x483
// Secondary VM Exit Controls
#define MSR_IA32_VMX_EXIT_CTLS2 0x493
// Vm Entry Controls
#define MSR_IA32_VMX_TRUE_ENTRY_CTLS 0x490
#define MSR_IA32_VMX_ENTRY_CTLS 0x484
// CR0 GH Mask reserved bits
#define MSR_IA32_VMX_CR0_FIXED0 0x486
#define MSR_IA32_VMX_CR0_FIXED1 0x487
// CR4 GH Mask reserved bits
#define MSR_IA32_VMX_CR4_FIXED0 0x488
#define MSR_IA32_VMX_CR4_FIXED1 0x489

#if (TEST_MODE)
#define KernelPrint(...) DbgPrintEx(0, 0, __VA_ARGS__)
#else
#define KernelPrint()
#endif

// when using these as specifiers for bits, they will take the full size of the type and use the specified bits only in it, so its important to use the right type as the size and not incorrect types
#if (!defined CPP_COMPATABILITY)
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned long uint32_t;
typedef unsigned long long uint64_t;
typedef char int8_t;
typedef short int16_t;
typedef long int32_t;
typedef long long int64_t;
#define CPP_COMPATABILITY
#endif

template <typename AutoType>
__forceinline AutoType rol(AutoType Value, uint16_t Rotation)
{
	return ((Value << Rotation) | (Value >> ((sizeof(Value) * 8) - Rotation)));
}

template <typename AutoType>
__forceinline AutoType ror(AutoType Value, uint16_t Rotation)
{
	return ((Value >> Rotation) | (Value << ((sizeof(Value) * 8) - Rotation)));
}

class BitSpecificInt64
{
public:
	BitSpecificInt64(uint64_t Value)
	{
		this->Value = Value;
	}
	BitSpecificInt64(uint32_t Value)
	{
		this->Value = Value;
	}
	uint8_t operator[](uint8_t Index)
	{
		return (Value >> Index) & 1;
	}
	void operator=(uint64_t Value)
	{
		this->Value = Value;
	}
	void operator+(uint64_t Add)
	{
		Value = Value + Add;
	}
	void operator-(uint64_t Add)
	{
		Value = Value - Add;
	}
	uint64_t value()
	{
		return Value;
	}
	void setbit(uint8_t Index, bool BitValue)
	{
		if (BitValue) Value = (Value | (BitValue << Index));
		else Value = (Value & (rol(0xFFFFFFFFFFFFFFFE, Index)));
	}
private:
	uint64_t Value;
};
#define BitSpecificInt32 BitSpecificInt64

namespace std
{
	class nl_specifier
	{
	public:
		nl_specifier() {};
	};

	class ostream
	{
	public:
		ostream() {};
		ostream operator<<(LPCSTR String)
		{
			KernelPrint(String);
			return *this;
		}
		ostream operator<<(uint64_t Number)
		{
			KernelPrint("%llu", Number);
			return *this;
		}
		ostream operator<<(uint32_t Number)
		{
			KernelPrint("%lu", Number);
			return *this;
		}
		ostream operator<<(int Number)
		{
			KernelPrint("%i", Number);
			return *this;
		}
		ostream operator<<(bool Value)
		{
			KernelPrint((Value ? "true" : "false"));
			return *this;
		}
		ostream operator<<(double Number)
		{
			KernelPrint("%.6f", Number);
			return *this;
		}
		ostream operator<<(char Char)
		{
			KernelPrint("%c", Char);
			return *this;
		}
		ostream operator<<(PVOID Pointer)
		{
			KernelPrint("%p", Pointer);
			return *this;
		}
		ostream operator<<(nl_specifier)
		{
			KernelPrint("\n");
			return *this;
		}
	};
}

typedef enum _SYSTEM_INFORMATION_CLASS
{
	SystemBasicInformation = 0x0,
	SystemProcessorInformation = 0x1,
	SystemPerformanceInformation = 0x2,
	SystemTimeOfDayInformation = 0x3,
	SystemPathInformation = 0x4,
	SystemProcessInformation = 0x5,
	SystemCallCountInformation = 0x6,
	SystemDeviceInformation = 0x7,
	SystemProcessorPerformanceInformation = 0x8,
	SystemFlagsInformation = 0x9,
	SystemCallTimeInformation = 0xa,
	SystemModuleInformation = 0xb,
	SystemLocksInformation = 0xc,
	SystemStackTraceInformation = 0xd,
	SystemPagedPoolInformation = 0xe,
	SystemNonPagedPoolInformation = 0xf,
	SystemHandleInformation = 0x10,
	SystemObjectInformation = 0x11,
	SystemPageFileInformation = 0x12,
	SystemVdmInstemulInformation = 0x13,
	SystemVdmBopInformation = 0x14,
	SystemFileCacheInformation = 0x15,
	SystemPoolTagInformation = 0x16,
	SystemInterruptInformation = 0x17,
	SystemDpcBehaviorInformation = 0x18,
	SystemFullMemoryInformation = 0x19,
	SystemLoadGdiDriverInformation = 0x1a,
	SystemUnloadGdiDriverInformation = 0x1b,
	SystemTimeAdjustmentInformation = 0x1c,
	SystemSummaryMemoryInformation = 0x1d,
	SystemMirrorMemoryInformation = 0x1e,
	SystemPerformanceTraceInformation = 0x1f,
	SystemObsolete0 = 0x20,
	SystemExceptionInformation = 0x21,
	SystemCrashDumpStateInformation = 0x22,
	SystemKernelDebuggerInformation = 0x23,
	SystemContextSwitchInformation = 0x24,
	SystemRegistryQuotaInformation = 0x25,
	SystemExtendServiceTableInformation = 0x26,
	SystemPrioritySeperation = 0x27,
	SystemVerifierAddDriverInformation = 0x28,
	SystemVerifierRemoveDriverInformation = 0x29,
	SystemProcessorIdleInformation = 0x2a,
	SystemLegacyDriverInformation = 0x2b,
	SystemCurrentTimeZoneInformation = 0x2c,
	SystemLookasideInformation = 0x2d,
	SystemTimeSlipNotification = 0x2e,
	SystemSessionCreate = 0x2f,
	SystemSessionDetach = 0x30,
	SystemSessionInformation = 0x31,
	SystemRangeStartInformation = 0x32,
	SystemVerifierInformation = 0x33,
	SystemVerifierThunkExtend = 0x34,
	SystemSessionProcessInformation = 0x35,
	SystemLoadGdiDriverInSystemSpace = 0x36,
	SystemNumaProcessorMap = 0x37,
	SystemPrefetcherInformation = 0x38,
	SystemExtendedProcessInformation = 0x39,
	SystemRecommendedSharedDataAlignment = 0x3a,
	SystemComPlusPackage = 0x3b,
	SystemNumaAvailableMemory = 0x3c,
	SystemProcessorPowerInformation = 0x3d,
	SystemEmulationBasicInformation = 0x3e,
	SystemEmulationProcessorInformation = 0x3f,
	SystemExtendedHandleInformation = 0x40,
	SystemLostDelayedWriteInformation = 0x41,
	SystemBigPoolInformation = 0x42,
	SystemSessionPoolTagInformation = 0x43,
	SystemSessionMappedViewInformation = 0x44,
	SystemHotpatchInformation = 0x45,
	SystemObjectSecurityMode = 0x46,
	SystemWatchdogTimerHandler = 0x47,
	SystemWatchdogTimerInformation = 0x48,
	SystemLogicalProcessorInformation = 0x49,
	SystemWow64SharedInformationObsolete = 0x4a,
	SystemRegisterFirmwareTableInformationHandler = 0x4b,
	SystemFirmwareTableInformation = 0x4c,
	SystemModuleInformationEx = 0x4d,
	SystemVerifierTriageInformation = 0x4e,
	SystemSuperfetchInformation = 0x4f,
	SystemMemoryListInformation = 0x50,
	SystemFileCacheInformationEx = 0x51,
	SystemThreadPriorityClientIdInformation = 0x52,
	SystemProcessorIdleCycleTimeInformation = 0x53,
	SystemVerifierCancellationInformation = 0x54,
	SystemProcessorPowerInformationEx = 0x55,
	SystemRefTraceInformation = 0x56,
	SystemSpecialPoolInformation = 0x57,
	SystemProcessIdInformation = 0x58,
	SystemErrorPortInformation = 0x59,
	SystemBootEnvironmentInformation = 0x5a,
	SystemHypervisorInformation = 0x5b,
	SystemVerifierInformationEx = 0x5c,
	SystemTimeZoneInformation = 0x5d,
	SystemImageFileExecutionOptionsInformation = 0x5e,
	SystemCoverageInformation = 0x5f,
	SystemPrefetchPatchInformation = 0x60,
	SystemVerifierFaultsInformation = 0x61,
	SystemSystemPartitionInformation = 0x62,
	SystemSystemDiskInformation = 0x63,
	SystemProcessorPerformanceDistribution = 0x64,
	SystemNumaProximityNodeInformation = 0x65,
	SystemDynamicTimeZoneInformation = 0x66,
	SystemCodeIntegrityInformation = 0x67,
	SystemProcessorMicrocodeUpdateInformation = 0x68,
	SystemProcessorBrandString = 0x69,
	SystemVirtualAddressInformation = 0x6a,
	SystemLogicalProcessorAndGroupInformation = 0x6b,
	SystemProcessorCycleTimeInformation = 0x6c,
	SystemStoreInformation = 0x6d,
	SystemRegistryAppendString = 0x6e,
	SystemAitSamplingValue = 0x6f,
	SystemVhdBootInformation = 0x70,
	SystemCpuQuotaInformation = 0x71,
	SystemNativeBasicInformation = 0x72,
	SystemErrorPortTimeouts = 0x73,
	SystemLowPriorityIoInformation = 0x74,
	SystemBootEntropyInformation = 0x75,
	SystemVerifierCountersInformation = 0x76,
	SystemPagedPoolInformationEx = 0x77,
	SystemSystemPtesInformationEx = 0x78,
	SystemNodeDistanceInformation = 0x79,
	SystemAcpiAuditInformation = 0x7a,
	SystemBasicPerformanceInformation = 0x7b,
	SystemQueryPerformanceCounterInformation = 0x7c,
	SystemSessionBigPoolInformation = 0x7d,
	SystemBootGraphicsInformation = 0x7e,
	SystemScrubPhysicalMemoryInformation = 0x7f,
	SystemBadPageInformation = 0x80,
	SystemProcessorProfileControlArea = 0x81,
	SystemCombinePhysicalMemoryInformation = 0x82,
	SystemEntropyInterruptTimingInformation = 0x83,
	SystemConsoleInformation = 0x84,
	SystemPlatformBinaryInformation = 0x85,
	SystemThrottleNotificationInformation = 0x86,
	SystemHypervisorProcessorCountInformation = 0x87,
	SystemDeviceDataInformation = 0x88,
	SystemDeviceDataEnumerationInformation = 0x89,
	SystemMemoryTopologyInformation = 0x8a,
	SystemMemoryChannelInformation = 0x8b,
	SystemBootLogoInformation = 0x8c,
	SystemProcessorPerformanceInformationEx = 0x8d,
	SystemSpare0 = 0x8e,
	SystemSecureBootPolicyInformation = 0x8f,
	SystemPageFileInformationEx = 0x90,
	SystemSecureBootInformation = 0x91,
	SystemEntropyInterruptTimingRawInformation = 0x92,
	SystemPortableWorkspaceEfiLauncherInformation = 0x93,
	SystemFullProcessInformation = 0x94,
	SystemKernelDebuggerInformationEx = 0x95,
	SystemBootMetadataInformation = 0x96,
	SystemSoftRebootInformation = 0x97,
	SystemElamCertificateInformation = 0x98,
	SystemOfflineDumpConfigInformation = 0x99,
	SystemProcessorFeaturesInformation = 0x9a,
	SystemRegistryReconciliationInformation = 0x9b,
	SystemKernelVaShadowInformation = 196,
	MaxSystemInfoClass = 0x9c,
} SYSTEM_INFORMATION_CLASS;

typedef struct _SYSTEM_FIRMWARE_TABLE_HANDLER_NODE {
	SYSTEM_FIRMWARE_TABLE_HANDLER SystemFWHandler;
	LIST_ENTRY FirmwareTableProviderList;
} SYSTEM_FIRMWARE_TABLE_HANDLER_NODE, * PSYSTEM_FIRMWARE_TABLE_HANDLER_NODE;

typedef enum _MEMORY_INFORMATION_CLASS_EX
{
	MemoryBasicInformationEx = 0,
	MemoryWorkingSetInformation = 1,
	MemoryMappedFilenameInformation = 2,
	MemoryRegionInformation = 3,
	MemoryWorkingSetExInformation = 4,
} MEMORY_INFORMATION_CLASS_EX;

typedef struct _RTL_PROCESS_MODULE_INFORMATION
{
	HANDLE Section;
	PVOID MappedBase;
	PVOID ImageBase;
	ULONG ImageSize;
	ULONG Flags;
	USHORT LoadOrderIndex;
	USHORT InitOrderIndex;
	USHORT LoadCount;
	USHORT OffsetToFileName;
	UCHAR FullPathName[255];
} RTL_PROCESS_MODULE_INFORMATION, * PRTL_PROCESS_MODULE_INFORMATION;

typedef struct _RTL_PROCESS_MODULES
{
	ULONG NumberOfModules;
	RTL_PROCESS_MODULE_INFORMATION Modules[1];
} RTL_PROCESS_MODULES, * PRTL_PROCESS_MODULES;

typedef struct _SYSTEM_MODULE_ENTRY
{
	HANDLE Section;
	PVOID MappedBase;
	PVOID ImageBase;
	ULONG ImageSize;
	ULONG Flags;
	USHORT LoadOrderIndex;
	USHORT InitOrderIndex;
	USHORT LoadCount;
	USHORT OffsetToFileName;
	UCHAR FullPathName[256];
} SYSTEM_MODULE_ENTRY, * PSYSTEM_MODULE_ENTRY;

typedef struct _SYSTEM_MODULE_INFORMATION
{
	ULONG Count;
	SYSTEM_MODULE_ENTRY Module[1];
} SYSTEM_MODULE_INFORMATION, * PSYSTEM_MODULE_INFORMATION;

extern "C"
{
	NTKERNELAPI NTSTATUS NTAPI ZwProtectVirtualMemory(HANDLE ProcessHandle, PVOID* BaseAddress, PULONG ProtectSize, ULONG NewProtect, PULONG OldProtect);
	NTKERNELAPI PVOID NTAPI RtlFindExportedRoutineByName(_In_ PVOID ImageBase, _In_ PCCH RoutineName);
	NTKERNELAPI NTSTATUS ZwQuerySystemInformation(ULONG InfoClass, PVOID Buffer, ULONG Length, PULONG ReturnLength);
	NTKERNELAPI PPEB PsGetProcessPeb(PKPROCESS Process);
	NTKERNELAPI NTSTATUS NTAPI MmCopyVirtualMemory(PKPROCESS SourceProcess, PVOID SourceAddress, PKPROCESS TargetProcess, PVOID TargetAddress, SIZE_T BufferSize, KPROCESSOR_MODE PreviousMode, PSIZE_T ReturnSize);
}

using PPS_POST_PROCESS_INIT_ROUTINE = void(__stdcall*)();

typedef struct _PEB_LDR_DATA {
	ULONG Length;
	BOOLEAN Initalized;
	PVOID SsHandle;
	LIST_ENTRY ModuleListLoadOrder;
	LIST_ENTRY ModuleListMemoryOrder;
	LIST_ENTRY ModuleListInitOrder;
} PEB_LDR_DATA, * PPEB_LDR_DATA;

typedef struct _LDR_DATA_TABLE_ENTRY
{
	LIST_ENTRY InLoadOrderModuleList;
	LIST_ENTRY InMemoryOrderModuleList;
	LIST_ENTRY InInitializationOrderModuleList;
	PVOID DllBase;
	PVOID EntryPoint;
	ULONG SizeOfImage;
	UNICODE_STRING FullDllName;
	UNICODE_STRING BaseDllName;
	ULONG Flags;
	USHORT LoadCount;
	USHORT TlsIndex;
	LIST_ENTRY HashLinks;
	PVOID SectionPointer;
	ULONG CheckSum;
	ULONG TimeDateStamp;
	PVOID LoadedImports;
} LDR_DATA_TABLE_ENTRY, * PLDR_DATA_TABLE_ENTRY;

typedef struct _RTL_USER_PROCESS_PARAMETERS32 {
	ULONG                  MaximumLength;//+0
	ULONG                  Length;//+4
	ULONG                  Flags;//+8
	ULONG                  DebugFlags;//+12
	ULONG                  ConsoleHandle;//+16
	ULONG                  ConsoleFlags;//+20
	ULONG                  StdInputHandle;//+24
	ULONG                  StdOutputHandle;//+28
	ULONG                  StdErrorHandle;//+32
	UNICODE_STRING32       CurrentDirectoryPath;// +36
	ULONG                  CurrentDirectoryHandle;//+44
	UNICODE_STRING32       DllPath;//+80, +48
	UNICODE_STRING32 ImagePathName;
	UNICODE_STRING32 CommandLine;
	//MORE
} RTL_USER_PROCESS_PARAMETERS32, * PRTL_USER_PROCESS_PARAMETERS32;

typedef struct _RTL_USER_PROCESS_PARAMETERS {
	BYTE           Reserved1[16];
	PVOID          Reserved2[10];
	UNICODE_STRING ImagePathName;
	UNICODE_STRING CommandLine;
} RTL_USER_PROCESS_PARAMETERS, * PRTL_USER_PROCESS_PARAMETERS;

typedef struct _PEB {
	BYTE                          Reserved1[2];
	BYTE                          BeingDebugged;
	BYTE                          Reserved2[1];
	PVOID                         Reserved3[2];
	PPEB_LDR_DATA                 Ldr;
	PRTL_USER_PROCESS_PARAMETERS  ProcessParameters;
	PVOID                         Reserved4[3];
	PVOID                         AtlThunkSListPtr;
	PVOID                         Reserved5;
	ULONG                         Reserved6;
	PVOID                         Reserved7;
	ULONG                         Reserved8;
	ULONG                         AtlThunkSListPtr32;
	PVOID                         Reserved9[45];
	BYTE                          Reserved10[96];
	PPS_POST_PROCESS_INIT_ROUTINE PostProcessInitRoutine;
	BYTE                          Reserved11[128];
	PVOID                         Reserved12[1];
	ULONG                         SessionId;
} PEB, * PPEB;
typedef struct _SYSTEM_THREAD_INFORMATION
{
	LARGE_INTEGER KernelTime;
	LARGE_INTEGER UserTime;
	LARGE_INTEGER CreateTime;
	ULONG WaitTime;
	PVOID StartAddress;
	CLIENT_ID ClientId;
	KPRIORITY Priority;
	LONG BasePriority;
	ULONG ContextSwitches;
	ULONG ThreadState;
	KWAIT_REASON WaitReason;
}SYSTEM_THREAD_INFORMATION, * PSYSTEM_THREAD_INFORMATION;

typedef struct _SYSTEM_PROCESS_INFORMATION
{
	ULONG NextEntryOffset;
	ULONG NumberOfThreads;
	LARGE_INTEGER WorkingSetPrivateSize;
	ULONG HardFaultCount;
	ULONG NumberOfThreadsHighWatermark;
	ULONGLONG CycleTime;
	LARGE_INTEGER CreateTime;
	LARGE_INTEGER UserTime;
	LARGE_INTEGER KernelTime;
	UNICODE_STRING ImageName;
	KPRIORITY BasePriority;
	HANDLE UniqueProcessId;
	HANDLE InheritedFromUniqueProcessId;
	ULONG HandleCount;
	ULONG SessionId;
	ULONG_PTR UniqueProcessKey;
	SIZE_T PeakVirtualSize;
	SIZE_T VirtualSize;
	ULONG PageFaultCount;
	SIZE_T PeakWorkingSetSize;
	SIZE_T WorkingSetSize;
	SIZE_T QuotaPeakPagedPoolUsage;
	SIZE_T QuotaPagedPoolUsage;
	SIZE_T QuotaPeakNonPagedPoolUsage;
	SIZE_T QuotaNonPagedPoolUsage;
	SIZE_T PagefileUsage;
	SIZE_T PeakPagefileUsage;
	SIZE_T PrivatePageCount;
	LARGE_INTEGER ReadOperationCount;
	LARGE_INTEGER WriteOperationCount;
	LARGE_INTEGER OtherOperationCount;
	LARGE_INTEGER ReadTransferCount;
	LARGE_INTEGER WriteTransferCount;
	LARGE_INTEGER OtherTransferCount;
	SYSTEM_THREAD_INFORMATION Threads[1];
}SYSTEM_PROCESS_INFORMATION, * PSYSTEM_PROCESS_INFORMATION;

#define IMAGE_DOS_SIGNATURE                     0x5A4D      // MZ
#define IMAGE_NT_SIGNATURE                      0x00004550  // PE00

#define IMAGE_NT_OPTIONAL_HDR32_MAGIC           0x10b
#define IMAGE_NT_OPTIONAL_HDR64_MAGIC           0x20b

#define IMAGE_NUMBEROF_DIRECTORY_ENTRIES        16

typedef struct _IMAGE_DOS_HEADER
{
	USHORT e_magic;
	USHORT e_cblp;
	USHORT e_cp;
	USHORT e_crlc;
	USHORT e_cparhdr;
	USHORT e_minalloc;
	USHORT e_maxalloc;
	USHORT e_ss;
	USHORT e_sp;
	USHORT e_csum;
	USHORT e_ip;
	USHORT e_cs;
	USHORT e_lfarlc;
	USHORT e_ovno;
	USHORT e_res[4];
	USHORT e_oemid;
	USHORT e_oeminfo;
	USHORT e_res2[10];
	LONG e_lfanew;
} IMAGE_DOS_HEADER, * PIMAGE_DOS_HEADER;

typedef struct _IMAGE_SECTION_HEADER
{
	UCHAR  Name[8];
	union
	{
		ULONG PhysicalAddress;
		ULONG VirtualSize;
	} Misc;
	ULONG VirtualAddress;
	ULONG SizeOfRawData;
	ULONG PointerToRawData;
	ULONG PointerToRelocations;
	ULONG PointerToLinenumbers;
	USHORT  NumberOfRelocations;
	USHORT  NumberOfLinenumbers;
	ULONG Characteristics;
} IMAGE_SECTION_HEADER, * PIMAGE_SECTION_HEADER;

typedef struct _IMAGE_FILE_HEADER // Size=20
{
	USHORT Machine;
	USHORT NumberOfSections;
	ULONG TimeDateStamp;
	ULONG PointerToSymbolTable;
	ULONG NumberOfSymbols;
	USHORT SizeOfOptionalHeader;
	USHORT Characteristics;
} IMAGE_FILE_HEADER, * PIMAGE_FILE_HEADER;

typedef struct _IMAGE_DATA_DIRECTORY
{
	ULONG VirtualAddress;
	ULONG Size;
} IMAGE_DATA_DIRECTORY, * PIMAGE_DATA_DIRECTORY;

typedef struct _IMAGE_OPTIONAL_HEADER64
{
	USHORT Magic;
	UCHAR MajorLinkerVersion;
	UCHAR MinorLinkerVersion;
	ULONG SizeOfCode;
	ULONG SizeOfInitializedData;
	ULONG SizeOfUninitializedData;
	ULONG AddressOfEntryPoint;
	ULONG BaseOfCode;
	ULONGLONG ImageBase;
	ULONG SectionAlignment;
	ULONG FileAlignment;
	USHORT MajorOperatingSystemVersion;
	USHORT MinorOperatingSystemVersion;
	USHORT MajorImageVersion;
	USHORT MinorImageVersion;
	USHORT MajorSubsystemVersion;
	USHORT MinorSubsystemVersion;
	ULONG Win32VersionValue;
	ULONG SizeOfImage;
	ULONG SizeOfHeaders;
	ULONG CheckSum;
	USHORT Subsystem;
	USHORT DllCharacteristics;
	ULONGLONG SizeOfStackReserve;
	ULONGLONG SizeOfStackCommit;
	ULONGLONG SizeOfHeapReserve;
	ULONGLONG SizeOfHeapCommit;
	ULONG LoaderFlags;
	ULONG NumberOfRvaAndSizes;
	struct _IMAGE_DATA_DIRECTORY DataDirectory[IMAGE_NUMBEROF_DIRECTORY_ENTRIES];
} IMAGE_OPTIONAL_HEADER64, * PIMAGE_OPTIONAL_HEADER64;

typedef struct _IMAGE_OPTIONAL_HEADER32
{
	//
	// Standard fields.
	//

	USHORT  Magic;
	UCHAR   MajorLinkerVersion;
	UCHAR   MinorLinkerVersion;
	ULONG   SizeOfCode;
	ULONG   SizeOfInitializedData;
	ULONG   SizeOfUninitializedData;
	ULONG   AddressOfEntryPoint;
	ULONG   BaseOfCode;
	ULONG   BaseOfData;

	//
	// NT additional fields.
	//

	ULONG   ImageBase;
	ULONG   SectionAlignment;
	ULONG   FileAlignment;
	USHORT  MajorOperatingSystemVersion;
	USHORT  MinorOperatingSystemVersion;
	USHORT  MajorImageVersion;
	USHORT  MinorImageVersion;
	USHORT  MajorSubsystemVersion;
	USHORT  MinorSubsystemVersion;
	ULONG   Win32VersionValue;
	ULONG   SizeOfImage;
	ULONG   SizeOfHeaders;
	ULONG   CheckSum;
	USHORT  Subsystem;
	USHORT  DllCharacteristics;
	ULONG   SizeOfStackReserve;
	ULONG   SizeOfStackCommit;
	ULONG   SizeOfHeapReserve;
	ULONG   SizeOfHeapCommit;
	ULONG   LoaderFlags;
	ULONG   NumberOfRvaAndSizes;
	IMAGE_DATA_DIRECTORY DataDirectory[IMAGE_NUMBEROF_DIRECTORY_ENTRIES];
} IMAGE_OPTIONAL_HEADER32, * PIMAGE_OPTIONAL_HEADER32;

typedef struct _IMAGE_NT_HEADERS64
{
	ULONG Signature;
	struct _IMAGE_FILE_HEADER FileHeader;
	struct _IMAGE_OPTIONAL_HEADER64 OptionalHeader;
} IMAGE_NT_HEADERS64, * PIMAGE_NT_HEADERS64;

typedef struct _IMAGE_NT_HEADERS
{
	ULONG Signature;
	IMAGE_FILE_HEADER FileHeader;
	IMAGE_OPTIONAL_HEADER32 OptionalHeader;
} IMAGE_NT_HEADERS;

typedef struct DETAILED_MEMORY
{
	PVOID VirtualAddress; // used for deallocation to have to specific address allocated
	PVOID PhysicalAddress;
	PVOID AlignedVirtualAddr; // this is what will be used for read/write operations
	PVOID AlignedPhysicalAddr;
	struct
	{	// this is for a page that is a pointer to the main page (ie a &Reference) but its easier to use with intel
		PVOID VirtualAddress; // used for deallocation to have to specific address allocated
		PVOID PhysicalAddress;
		PVOID AlignedVirtualAddr; // this is what will be used for read/write operations
		PVOID AlignedPhysicalAddr;
	} Reference;
} *PDETAILED_MEMORY;

enum ADDRESS_TYPE
{
	AT_VIRTUAL,
	AT_PHYSICAL
};

typedef struct INITALIZE_WITH_REFERENCE
{
	bool Enabled;
	ADDRESS_TYPE AddressType;
	uint64_t Alignment;
} *PINITALIZE_WITH_REFERENCE;

#pragma pack(push, 1)
typedef struct INTERRUPTIBILITY_STATE
{
	uint32_t BlockingBySti : 1; // 0
	uint32_t BlockingByMovSS : 1; // 1
	uint32_t BlockingBySMI : 1; // 2
	uint32_t BlockingByNMI : 1; // 3
	uint32_t EnclaveInterruption : 1; // 4
	uint32_t Reserved : 27; // remaining bits
};
#define INTERRUPTIBILITY_STATE_BLOCKING_STI 1ull
#define INTERRUPTIBILITY_STATE_BLOCKING_BY_MOV_SS (1ull << 1)
#define INTERRUPTIBILITY_STATE_BLOCKING_SMI (1ull << 2)
#define INTERRUPTIBILITY_STATE_BLOCKING_NMI (1ull << 3)
#define INTERRUPTIBILITY_STATE_ENCLAVE_INTERRUPTION (1ull << 4)

typedef struct PENDING_DEBUG_EXCEPTIONS
{
	uint64_t Breakpoint0 : 1; // corresponds to B0 // 0
	uint64_t Breakpoint1 : 1; // 1
	uint64_t Breakpoint2 : 1; // 2
	uint64_t Breakpoint3 : 1; // 3
	uint64_t Reserved1 : 8; // 4-11
	uint64_t BreakpointEnabled : 1; // 12
	uint64_t DebugExceptionBySingleStep : 1; // 13
	uint64_t Reserved2 : 1; // 14
	uint64_t RestrictedTransactionalMemoryException : 1; // 15
	uint64_t Reserved3 : 16;
};
#define PENDING_DEBUG_EXCEPTIONS_BREAKPOINT_0 1ull
#define PENDING_DEBUG_EXCEPTIONS_BREAKPOINT_1 (1ull << 1)
#define PENDING_DEBUG_EXCEPTIONS_BREAKPOINT_2 (1ull << 2)
#define PENDING_DEBUG_EXCEPTIONS_BREAKPOINT_3 (1ull << 3)
#define PENDING_DEBUG_EXCEPTIONS_BREAKPOINT_ENABLED (1ull << 12)
#define PENDING_DEBUG_EXCEPTIONS_DEBUG_EXCEPTION_BY_SINGLE_STEP (1ull << 13)
#define PENDING_DEBUG_EXCEPTIONS_RESTRICTIED_TRANSACTIONAL_MEMORY_EXCEPTION (1ull << 15)

typedef struct GUEST_INTERRUPT_STATUS
{
	uint8_t RequestingVirtualMemory;
	uint8_t ServiceingVirtualMemory;
};

typedef struct SEGMENT_SELECTOR
{
	uint16_t CPL : 2; // 0-1
	uint16_t TableIndicator : 1; // 0 = GDT | 1 = LDT // 2
	uint16_t Selector : 13; // 3-15
};
#define SEGMENT_SELECTOR_CPL 3ull
#define SEGMENT_SELECTOR_TABLE_INDICATOR (1ull << 2)
#define SEGMENT_SELECTOR_SELECTOR (0x1FFFull << 3)

typedef struct ACCESS_RIGHTS
{
	uint32_t SegmentType : 4; // 0-3
	uint32_t DescriptorType : 1; // system = 0 | 1 = code or data // 4
	uint32_t DPL : 2; // 5-6
	uint32_t Present : 1; // 7
	uint32_t Reserved1 : 4; // 8-11
	uint32_t Available : 1; // 12
	uint32_t CodeSegmentTypeFlag : 1; // (reserved unless its a code segment) (L) 1 = 64 bit instructions | 0 = 32 bit instructions
	uint32_t Big : 1; // (D) default operation size (1 = 32 bit | 0 = 16 bit) / (B) this flag when used by the SS register indicates the size of the stack pointer (1 = 32 bit | 0 = 16 bit) and can change what register the SP is in based on the size, when the segment is an expand down segment the B flag indicates the maximum address that can be reached (1 = 2^32 | 0 = 2^16) (both of these different definitions of the B flag can be employed at once)
	uint32_t Granularity : 1; // defines whether Segment Limit defines the Amount of Bytes or Amount of Pages
	uint32_t Unusable : 1; // 0 = usable | 1 = unusable (no idea wtf this would be for)
	uint32_t Reserved2 : 15;
};
#define ACCESS_RIGHTS_SEGMENT_TYPE 0xFull
#define ACCESS_RIGHTS_DESCRIPTOR_TYPE (1ull << 4)
#define ACCESS_RIGHTS_DPL (3ull << 5)
#define ACCESS_RIGHTS_PRESENT (1ull << 7)
#define ACCESS_RIGHTS_RESERVED (0xFull << 8)
#define ACCESS_RIGHTS_AVAILABLE (1ull << 12)
#define ACCESS_RIGHTS_CODE_SEGMENT_TYPE_FLAG (1ull << 13)
#define ACCESS_RIGHTS_BIG (1ull << 14)
#define ACCESS_RIGHTS_GRANULARITY (1ull << 15)
#define ACCESS_RIGHTS_UNUSABLE (1ull << 16)

typedef struct GDT_SEGMENT_REGISTER // a segment register thats linked to the GDT (its descriptor is located in GDT so its derived from GDT)
{
	SEGMENT_SELECTOR Selector; // visible part (normal use of the register is interpreted as only this value)
	uint64_t BaseAddress; // invisible part, inherited from Segment Descriptor pointed to by the Selector field into GTD/LDT
	uint32_t SegmentLimit; // invisible part, inherited from Segment Descriptor pointed to by the Selector field into GTD/LDT
	uint64_t AccessRights; // invisible part, inherited from Segment Descriptor pointed to by the Selector field into GTD/LDT
};

typedef struct GLOBAL_DESCRIPTOR_TABLE_REGISTER
{
	uint64_t BaseAddress;
	uint32_t Limit;
};

typedef struct INTERRUPT_DESCRIPTOR_TABLE_REGISTER
{
	uint64_t BaseAddress;
	uint32_t Limit;
};

// 0001
typedef struct PIN_BASED_VM_EXECUTION_CONTROLS
{
	uint32_t ExternalInterruptHandling : 1; // 0
	uint32_t Reserved1 : 2; // 1-2
	uint32_t NMIExiting : 1; // 3
	uint32_t Reserved2 : 1; // 4
	uint32_t VirtualNMIs : 1; // 5
	uint32_t ActivateVMXPreEmptionTimer : 1; // 6
	uint32_t ProcessPostedInterrupts : 1; // 7
	uint32_t Reserved3 : 24; // 8 - 31
};
// shift by bit positions
#define PIN_BASED_VM_EXECUTION_CONTROLS_EXTERNAL_INTERRUPT_HANDLING 1ull
#define PIN_BASED_VM_EXECUTION_CONTROLS_NMI_EXITING (1ull << 3)
#define PIN_BASED_VM_EXECUTION_CONTROLS_VIRTUAL_NMI (1ull << 5)
#define PIN_BASED_VM_EXECUTION_CONTROLS_ACTIVATE_PREEMPTION_TIMER (1ull << 6)
#define PIN_BASED_VM_EXECUTION_CONTROLS_PROCESS_POSTED_INTERRUPTS (1ull << 7)

typedef struct PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS
{
	uint32_t Reserved1 : 2; // 0-1
	uint32_t InterruptWindowExiting : 1; // 2
	uint32_t UseTSCOffsetting : 1; // 3
	uint32_t Reserved2 : 3; // 4-6
	uint32_t HLTExiting : 1; // 7
	uint32_t Reserved3 : 1; // 8
	uint32_t INVLPGExiting : 1; // 9
	uint32_t MWAITExiting : 1; // 10
	uint32_t RDPMCExiting : 1; // 11
	uint32_t RDTSCExiting : 1; // 12
	uint32_t Reserved4 : 2; // 13-14
	uint32_t CR3LoadExiting : 1; // 15
	uint32_t CR3StoreExiting : 1; // 16
	uint32_t ActivateTeritaryControls : 1; // 17
	uint32_t Reserved5 : 1; // 18
	uint32_t CR8LoadExiting : 1; // 19
	uint32_t CR8StoreExiting : 1; // 20
	uint32_t UseTPRShadowing : 1; // 21
	uint32_t NMIWindowExiting : 1; // 22
	uint32_t MovDebugRegisterExiting : 1; // 23
	uint32_t UnconditionalIOExiting : 1; // 24
	uint32_t UseIOBitmaps : 1; // 25
	uint32_t Reserved6 : 1; // 26
	uint32_t MonitorTrapFlag : 1; // 27
	uint32_t UseMSRBitmaps : 1; // 28
	uint32_t MonitorExiting : 1; // 29
	uint32_t PauseExiting : 1; // 30
	uint32_t ActivateSecondaryControls : 1; // 31
};
// shift by bit positions
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_INTERRUPT_WINDOW_EXITING (1ull << 2)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_USE_TSC_OFFSETTING (1ull << 3)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_HLT_EXITING (1ull << 7)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_INVPLG_EXITING (1ull << 9)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_MWAIT_EXITING (1ull << 10)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_RDPMC_EXITING (1ull << 11)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_RDTSC_EXITING (1ull << 12)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_CR3_LOAD_EXITING (1ull << 15)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_CR3_STORE_EXITING (1ull << 16)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ACTIVATE_TERITARY_CONTROLS (1ull << 17)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_CR8_LOAD_EXITING (1ull << 19)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_CR8_STORE_EXITING (1ull << 20)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_USE_TPR_SHADOWING (1ull << 21)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_NMI_WINDOW_EXITING (1ull << 22)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_MOVE_DEBUG_REGISTER_EXITING (1ull << 23)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_UNCONDITIONAL_IO_EXITING (1ull << 24)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_USE_IO_BITMAPS (1ull << 25)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_MONITOR_TRAP_FLAG (1ull << 27)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_USE_MSR_BITMAPS (1ull << 28)
#define __VMEXIT_ALL_MSRS__ 0
#define __USE_MSR_BITMAPS__ 1
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_MONITOR_EXITING (1ull << 29)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_PAUSE_EXITING (1ull << 30)
#define PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ACTIVATE_SECONDARY_CONTROLS (1ull << 31)

typedef struct SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS
{
	uint32_t VirtualizeAPICAccesses : 1; // 0
	uint32_t EnableEPT : 1; // 1
	uint32_t DescriptorTableExiting : 1; // 2
	uint32_t EnableRDTSCP : 1; // 3
	uint32_t VirtualizeX2APICMode : 1; // 4
	uint32_t EnableVPID : 1; // 5
	uint32_t WBINVDExiting : 1; // 6
	uint32_t UnrestrictedGuest : 1; // 7
	uint32_t APICRegisterVirtualization : 1; // 8
	uint32_t VirtualInterruptDelivery : 1; // 9
	uint32_t PauseLoopExiting : 1; // 10
	uint32_t RDRANDExiting : 1; // 11
	uint32_t EnableINVPCID : 1; // 12
	uint32_t EnableVMFunctions : 1; // 13
	uint32_t VMCSShadowing : 1; // 14
	uint32_t EnableENCLSExiting : 1; // 15
	uint32_t RDSEEDExiting : 1; // 16
	uint32_t EnablePageModificationLog : 1; // 17
	uint32_t EPTVirtualizationExceptions : 1; // 18
	uint32_t ConcealVMXFromProcessorTrace : 1; // 19
	uint32_t EnableXSAVESAndXRSTORS : 1; // 20
	uint32_t PASIDTranslation : 1; // 21
	uint32_t ModeBasedExecuteControlForEPT : 1; // 22
	uint32_t SubpageWritePermissionForEPT : 1; // 23
	uint32_t IntelProcessorTraceUsesGuestPhysicalAddresses : 1; // 24
	uint32_t UseTSCScaling : 1; // 25
	uint32_t EnableUserPauseAndWait : 1; // 26
	uint32_t EnablePConfig : 1; // 27
	uint32_t ENCLVExiting : 1; // 28
	uint32_t Reserved1 : 1; // 29
	uint32_t VMMBusLockDetection : 1; // 30
	uint32_t InstructionTimeout : 1; // 31
};
// shift by bit positions
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_VIRTUAL_APIC_ACCESSES 1ull
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_EPT (1ull << 1)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_DESCRIPTOR_TABLE_EXITING (1ull << 2)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_RDTSCP (1ull << 3)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_VIRTUALIZE_X2APIC_MODE (1ull << 4)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_VPID (1ull << 5)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_WBINVD_EXITING (1ull << 6)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_UNRESTRICTED_GUEST (1ull << 7)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_APIC_REGISTER_VIRTUALIZATION (1ull << 8)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_VIRTUAL_INTERRUPT_DELIVERY (1ull << 9)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_PAUSE_LOOP_EXITING (1ull << 10)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_RDRAND_EXITING (1ull << 11)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_INVPCID (1ull << 12)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_VM_FUNCTION (1ull << 13)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_VMCS_SHADOWING (1ull << 14)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_ENCLS_EXITING (1ull << 15)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_RDSEED_EXITING (1ull << 16)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_PML (1ull << 17)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_EPT_VIRTUALIZATION_EXCEPTIONS (1ull << 18)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_CONCEAL_VMX_FROM_PT (1ull << 19)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_XSAVES_AND_XRSTORS (1ull << 20)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_PASID_TRANSLATION (1ull << 21)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_MODE_BASED_EXECUTE_CONTROL_FOR_EPT (1ull << 22)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_SUBPAGE_WRITE_PERMISSION_FOR_EPT (1ull << 23)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_INTEL_PT_USES_GUEST_PHYSICAL_ADDRESSES (1ull << 24)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_USE_TSC_SCALING (1ull << 25)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_USER_PAUSE_AND_WAIT (1ull << 26)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_PCONFIG (1ull << 27)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENCLV_EXITING (1ull << 28)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_VMM_BUS_LOCK_DETECTION (1ull << 30)
#define SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_INSTRUCTION_TIMEOUT (1ull << 31)

#if (__INTEL_GENERATION__ >= 14)
typedef struct TERITARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS
{
	uint32_t LoadIWKeyExiting : 1; // 0
	uint32_t EnableHLAT : 1; // 1
	uint32_t EPTPageWritingControl : 1; // 2
	uint32_t GuestPagingVerification : 1; // 3
	uint32_t IPITranslation : 1; // 4
	uint32_t Virtualize_IA32_SPEC_CTRL : 1; // 5
	uint32_t Reserved : 26; // 6 - 31
};
#define TERITARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_LOAD_IW_KEY_EXITING 1
#define TERITARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_ENABLE_HLAT (1 << 1)
#define TERITARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_EPT_PAGE_WRITE_CONTROL (1 << 2)
#define TERITARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_GUEST_PAGING_VERIFICATION (1 << 3)
#define TERITARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_IPI_TRANSLATION (1 << 4)
#define TERITARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS_VIRTUALIZE_IA32_SPEC_CTRL (1 << 5)
#endif

typedef struct EXCEPTION_BITMAP
{
	uint32_t DivideErrorException : 1; // vector 0
	uint32_t DebugException : 1; // vector 1
	uint32_t NonMaskableInterrupt : 1; // vector 2
	uint32_t BreakpointException : 1; // vector 3
	uint32_t OverflowException : 1; // vector 4
	uint32_t BoundRangeExceededException : 1;  // vector 5
	uint32_t InvalidOpcodeUDException : 1;  // vector 6
	uint32_t DeviceNotAvailableException : 1; // vector 7
	uint32_t DoubleFaultException : 1; // vector 8
	uint32_t CoprocessorSegmentOverrun : 1; // vector 9
	uint32_t InvaidTSSException : 1; // vector 10
	uint32_t SegmentNotPreset : 1;  // vector 11
	uint32_t StackFaultException : 1;  // vector 12
	uint32_t GeneralProtectionException : 1; // vector 13
	uint32_t PageFaultException : 1; // vector 14
	uint32_t Vector15 : 1;
	uint32_t x87FPUFloatingPointError : 1; // vector 16
	uint32_t AlignmentCheckException : 1; // vector 17
	uint32_t MachineCheckException : 1; // vector 18
	uint32_t SIMDFloatingPointException : 1; // vector 19
	uint32_t VirtualizationException : 1; // vector 20
	uint32_t ControlProtectionException : 1; // vector 21
	uint32_t Vector22 : 1;
	uint32_t Vector23 : 1;
	uint32_t Vector24 : 1;
	uint32_t Vector25 : 1;
	uint32_t Vector26 : 1;
	uint32_t Vector27 : 1;
	uint32_t Vector28 : 1;
	uint32_t Vector29 : 1;
	uint32_t Vector30 : 1;
	uint32_t Vector31 : 1;
};

typedef struct TPR_THRESHOLD
{
	uint32_t Threshold : 3; // 0-2
	uint32_t Value : 3; // 3-5
	uint32_t Reserved : 26; // 6-31
};
#define TPR_THRESHOLD_THRESHOLD 7ull
#define TPR_THRESHOLD_VALUE (7ull << 3)

typedef struct EOI_EXIT_BITMAP
{
	uint64_t EOIExit0;
	uint64_t EOIExit1;
	uint64_t EOIExit2;
	uint64_t EOIExit3;
};

typedef struct POSTED_INTERRUPT_NOTIFICATION_VECTOR
{
	uint8_t InterruptVector;
	uint8_t Reserved;
};

typedef struct MSR_BITMAPS // indexes are per bit, allowing an insane amount
{
	uint64_t ReadBitmapLowMsrs; // (MSR Bitmap BaseAddress), MSR Values checked for this value: 0000 - 1FFF
	uint64_t ReadBitmapHighMsrs; // (MSR Bitmap BaseAddress + 1024), MSRS Values checked for this value: C0000000 - C0001FFF
	uint64_t WriteBitmapLowMsrs; // (MSR Bitmap BaseAddress + 2048), MSR Values checked for this value: 0000 - 1FFF
	uint64_t WriteBitmapHighMsrs; // (MSR Bitmap BaseAddress + 3072), MSRS Values checked for this value: C0000000 - C0001FFF
};

typedef struct EXTENDEND_PAGE_TABLE_POINTER
{
	uint64_t EPTPagingStructureMemoryType : 3; // 0-2
	uint64_t EPTPageWalklength : 2; // minus 1 the real value of the page walk length = this value // 3-4
	uint64_t AccessedAndDirtyFlags : 1; // 5
	uint64_t Reserved1 : 4; // 6-9
	uint64_t EPT_PML4TableAndReservedBits : 54; // the physical address width is determined by cpuid but can MAX OUT at 52, this contains the physical address of the EPT PML4 Table and all bits beyond the physical addr width are reserved
};
#define EXTENDEND_PAGE_TABLE_POINTER_EPT_PAGING_STRUCTURE_MEMORY_TYPE 7ull
#define EXTENDEND_PAGE_TABLE_POINTER_EPT_PAGE_WALK_LENGTH (3ull << 3)
#define EXTENDEND_PAGE_TABLE_POINTER_ACCESSED_AND_DIRTY_FLAGS (1ull << 5)
#define EXTENDEND_PAGE_TABLE_POINTER_EPT_PML4_TABLE_AND_RESERVED_BITS (0x3FFFFFFFFFFFFFull << 10)

typedef struct VM_FUNCTION_CONTROLS
{
	uint64_t EPTPSwitching : 1;
	uint64_t Reserved : 63; // bruh lol
};
#define VM_FUNCTION_CONTROLS_EPTP_SWITCHING 1

typedef struct CONTROLS_FOR_VIRTUALIZATION_EXCEPTIONS
{
	uint64_t VirtualilizationExceptionInformationAddress; // EPT Violation physical address 
	uint16_t EPTPTableIndex; // not fully sure if this field is used by something to actually index into the EPTPTable outside of exception shit
};

typedef struct SUB_PAGE_PERMISSION_TABLE_POINTER
{
	uint64_t Reserved : 12; // 0-11
	uint64_t PhysicalAddressOfRootSSPTableAndReservedBits : 52; // max physical address width then past that is all reserved bits
};
#define SUB_PAGE_PERMISSION_TABLE_POINTER_PHYSICAL_ADDRESS_OF_ROOT_SSP_TABLE_AND_RESERVED_BITS (0xFFFFFFFFFFFFFull << 12)

typedef struct HYPERVISOR_MANAGED_LINEAR_ADDRESS_TRANSLATION_POINTER // HLATP
{
	uint64_t Reserved1 : 3; // 0-2
	uint64_t PageLevelWriteThrough : 1; // 3
	uint64_t PageLevelCacheDisable : 1; // 4
	uint64_t Reserved2 : 7; // 5-11
	uint64_t GuestPhysicalAddressOfFirstPagingStructureAndReservedBits : 52; // this would be the physical address of the PML4/PML5 Table, all bits passed the physical address width are reserved
};
#define HYPERVISOR_MANAGED_LINEAR_ADDRESS_TRANSLATION_POINTER_PAGE_LEVEL_WRITE_THROUGH (1ull << 3)
#define HYPERVISOR_MANAGED_LINEAR_ADDRESS_TRANSLATION_POINTER_PAGE_LEVEL_CACHE_DISABLE (1ull << 4)
#define HYPERVISOR_MANAGED_LINEAR_ADDRESS_TRANSLATION_POINTER_GUEST_PHYSICAL_ADDRESS_OF_FIRST_PAGING_STRUCTURE_AND_RESERVED_BITS (1ull << 12)

typedef struct PASID_TRANSLATIONS
{
	uint64_t LowPASIDDirectoryPhysicalAddress;
	uint64_t HighPasidDirectoryPhysicalAddress;
};

typedef struct PRIMARY_VM_EXIT_CONTROLS
{
	uint32_t Reserved1 : 2; // 0-1
	uint32_t SaveDebugControls : 1; // 2
	uint32_t Reserved2 : 6; // 3-8
	uint32_t HostAddressSpaceSize : 1; // 9
	uint32_t Reserved3 : 2; // 10-11
	uint32_t Load_IA32_PERF_GLOBAL_CTRL : 1; // 12
	uint32_t Reserved4 : 2; // 13-14
	uint32_t AcknowledgeInterruptOnExit : 1; // 15
	uint32_t Reserved5 : 2; // 16-17
	uint32_t Save_IA32_PAT : 1; // 18
	uint32_t Load_IA32_PAT : 1; // 19
	uint32_t Save_IA32_EFER : 1; // 20
	uint32_t Load_IA32_EFER : 1; // 21
	uint32_t SaveVMXpreemptionTimerValue : 1; // 22
	uint32_t Clear_IA32_BNDCFGS : 1; // 23
	uint32_t ConcealVMXFromProcessorTrace : 1;  // 24
	uint32_t Clear_IA32_RTIT_CTL : 1; // 25
	uint32_t Clear_IA32_LBR_CTL : 1; // 26
	uint32_t Clear_UINV : 1; // 27
	uint32_t Load_CET_State : 1; // 28
	uint32_t Load_IA32_PKRS : 1; // 29
	uint32_t Save_IA32_PERF_GLOBAL_CTL : 1; // 30
	uint32_t ActivateSecondaryControls : 1; // 31
};
#define PRIMARY_VM_EXIT_CONTROLS_SAVE_DEBUG_CONTROLS (1ull << 2)
#define PRIMARY_VM_EXIT_CONTROLS_HOST_ADDRESS_SPACE_SIZE (1ull << 9)
#define PRIMARY_VM_EXIT_CONTROLS_LOAD_IA32_PERF_GLOBAL_CTRL (1ull << 12)
#define PRIMARY_VM_EXIT_CONTROLS_ACKNOWLEDGE_INTERRUPT_ON_EXIT (1ull << 15)
#define PRIMARY_VM_EXIT_CONTROLS_SAVE_IA32_PAT (1ull << 18)
#define PRIMARY_VM_EXIT_CONTROLS_LOAD_IA32_PAT (1ull << 19)
#define PRIMARY_VM_EXIT_CONTROLS_SAVE_IA32_EFER (1ull << 20)
#define PRIMARY_VM_EXIT_CONTROLS_LOAD_IA32_EFER (1ull << 21)
#define PRIMARY_VM_EXIT_CONTROLS_SAVE_VMX_PREEMPTION_TIMER_VALUE (1ull << 22)
#define PRIMARY_VM_EXIT_CONTROLS_CLEAR_IA32_BNDCFGS (1ull << 23)
#define PRIMARY_VM_EXIT_CONTROLS_CONCEAL_VMX_FROM_PT (1ull << 24)
#define PRIMARY_VM_EXIT_CONTROLS_CLEAR_IA32_RTIT_CTL (1ull << 25)
#define PRIMARY_VM_EXIT_CONTROLS_CLEAR_IA32_LBR_CTL (1ull << 26)
#define PRIMARY_VM_EXIT_CONTROLS_CLEAR_UINV (1ull << 27)
#define PRIMARY_VM_EXIT_CONTROLS_LOAD_CET_STATE (1ull << 28)
#define PRIMARY_VM_EXIT_CONTROLS_LOAD_IA32_PKRS (1ull << 29)
#define PRIMARY_VM_EXIT_CONTROLS_SAVE_IA32_PERF_GLOBAL_CTL (1ull << 30)
#define PRIMARY_VM_EXIT_CONTROLS_ACTIVATE_SECONDARY_CONTROLS (1ull << 31)

typedef struct SECONDARY_VM_EXIT_CONTROLS
{
	uint64_t Reserved; // intel has nothing defined here
};

typedef struct MSR_ENTRY
{
	uint32_t MSRIndex;
	uint32_t Reserved;
	uint64_t MSRData;
};

typedef struct VM_ENTRY_CONTROLS
{
	uint32_t Reserved1 : 2; // 0-1
	uint32_t LoadDbgControls : 1; // 2
	uint32_t Reserved2 : 6; // 3-8
	uint32_t IA32eGuestMode : 1; // 9
	uint32_t EntryToSMM : 1; // 10
	uint32_t DeactivateDualMonitorTreatment : 1; // 11
	uint32_t Reserved3 : 1; // 12
	uint32_t Load_IA32_PERF_GLOBAL_CTRL : 1; // 13
	uint32_t Load_IA32_PAT : 1; // 14
	uint32_t Load_IA32_EFER : 1; // 15
	uint32_t Load_IA32_BNDCFGS : 1; // 16
	uint32_t ConcealVMXFromProcessorTrace : 1; // 17
	uint32_t Load_IA32_RTIT_CTRL : 1; // 18
	uint32_t Load_UINV : 1; // 19
	uint32_t Load_CET_State : 1; // 20
	uint32_t Load_Guest_IA32_LBR_CTL : 1; // 21
	uint32_t Load_IA32_PKRS : 1; // 22
	uint32_t Reserved4 : 9; // 23-31
};
#define VM_ENTRY_CONTROLS_LOAD_DEBUG_CONTROLS (1ull << 2)
#define VM_ENTRY_CONTROLS_IA32E_GUEST_MODE (1ull << 9)
#define VM_ENTRY_CONTROLS_ENTRY_TO_SMM (1ull << 10)
#define VM_ENTRY_CONTROLS_DEACTIVATE_DUAL_MONITOR_TREATMENT (1ull << 11)
#define VM_ENTRY_CONTROLS_LOAD_IA32_PERF_GLOBAL_CTRL (1ull << 13)
#define VM_ENTRY_CONTROLS_LOAD_IA32_PAT (1ull << 14)
#define VM_ENTRY_CONTROLS_LOAD_IA32_EFER (1ull << 15)
#define VM_ENTRY_CONTROLS_LOAD_IA32_BNDCFGS (1ull << 16)
#define VM_ENTRY_CONTROLS_CONCEAL_VMX_FROM_PT (1ull << 17)
#define VM_ENTRY_CONTROLS_LOAD_IA32_RTIT_CTRL (1ull << 18)
#define VM_ENTRY_CONTROLS_LOAD_UINV (1ull << 19)
#define VM_ENTRY_CONTROLS_LOAD_CET_STATE (1ull << 20)
#define VM_ENTRY_CONTROLS_LOAD_GUEST_IA32_LBR_CTL (1ull << 21)
#define VM_ENTRY_CONTROLS_LOAD_IA32_PKRS (1ull << 22)

typedef struct VM_ENTRY_INTERRUPTION_INFORMATION_FIELD
{
	uint32_t VectorOfInterruptOrException : 8; // entry thats used in the IDT // 0-7
	uint32_t InterruptionType : 3; // usually should be Hardware Breakpoint, cannot be #BP, #OF or #DB // 8-10
	uint32_t DeliverErrorCode : 1; // determines if an error code is pushed onto the guest stack (???) // 11
	uint32_t Reserved2 : 19; // 12-30
	uint32_t Valid : 1; // must be set, cleared on every vm exit
};
#define VM_ENTRY_INTERRUPTION_INFORMATION_FIELD_VECTOR_OF_INTERRUPT_OR_EXCEPTION (0xFFull)
#define VM_ENTRY_INTERRUPTION_INFORMATION_FIELD_INTERRUPTION_TYPE (7ull << 8)
#define VM_ENTRY_INTERRUPTION_INFORMATION_FIELD_DELIVER_ERROR_CODE (1ull << 11)
#define VM_ENTRY_INTERRUPTION_INFORMATION_FIELD_VALID (1ull << 31)

typedef struct EXIT_REASON
{
	uint32_t BasicExitReason : 16; // 0-15
	uint32_t Reserved1 : 1; // 16
	uint32_t Reserved2 : 10; // 17-26
	uint32_t EnclaveModeVMExit : 1; // 27
	uint32_t PendingMTFExit : 1; // 28
	uint32_t VmExitFromRootOperation : 1; // 29
	uint32_t NotCurrentlyDefined : 1; // 30
	uint32_t VmEntryFailure : 1; // 31
};
#define EXIT_REASON_BASIC_EXIT_REASON (0xffffull)
#define EXIT_REASON_ENCLAVE_MODE_VM_EXIT (1ull << 27)
#define EXIT_REASON_PENDING_MTF_EXIT (1ull << 28)
#define EXIT_REASON_VM_EXIT_FROM_ROOT_OPERATION (1ull << 29)
#define EXIT_REASON_NOT_CURRENTLY_DEFINED (1ull << 30)
#define EXIT_REASON_VM_ENTRY_FAILURE (1ull << 31)

typedef struct VM_EXIT_INTERRUPTION_INFORMATION
{
	uint32_t VectorOfInterruptOrException : 8; // 0-7
	uint32_t InterruptionType : 3; // 8-10
	uint32_t ErrorCodeValid : 1; // 11
	uint32_t NMIUnblocking : 1; // 12
	uint32_t Reserved : 19; // 13-30
	uint32_t Valid : 1; // 31
};
#define VM_EXIT_INTERRUPTION_INFORMATION_VECTOR_OF_INTERRUPT_OR_EXCEPTION 0xffffull
#define VM_EXIT_INTERRUPTION_INFORMATION_INTERRUPTION_TYPE (7ull << 8)
#define VM_EXIT_INTERRUPTION_INFORMATION_ERROR_CODE_VALID (1ull << 11)
#define VM_EXIT_INTERRUPTION_INFORMATION_NMI_UNBLOCKING (1ull << 12)
#define VM_EXIT_INTERRUPTION_INFORMATION_VALID (1ull << 31)

typedef struct IDT_VECTORING_INFORMATION
{
	uint32_t VectorOfInterruptOrException : 8; // 0-7
	uint32_t InterruptionType : 3; // 8-10
	uint32_t ErrorCodeValid : 1; // 11
	uint32_t Reserved : 19; // 12-30
	uint32_t Valid : 1; // 31
};
#define IDT_VECTORING_INFORMATION_VECTOR_OF_INTERRUPT_OR_EXCEPTION 0xFF
#define IDT_VECTORING_INFORMATION_INTERRUPTION_TYPE (7 << 8)
#define IDT_VECTORING_INFORMATION_ERROR_CODE_VALID (1 << 11)
#define IDT_VECTORING_INFORMATION_VALID (1 << 31)

typedef struct INSTRUCTION_EXCEPTION_VM_EXITS
{
	uint32_t VmExitInstructionLength;
	uint32_t VmExitInstructionInformation;
};

typedef struct GUEST_STATE_AREA
{
	uint64_t CR0;
	uint64_t CR3;
	uint64_t CR4;
	uint64_t DR7;
	uint64_t RSP;
	uint64_t RIP;
	uint64_t RFLAGS;
	GDT_SEGMENT_REGISTER CS;
	GDT_SEGMENT_REGISTER SS;
	GDT_SEGMENT_REGISTER DS;
	GDT_SEGMENT_REGISTER ES;
	GDT_SEGMENT_REGISTER FS;
	GDT_SEGMENT_REGISTER GS;
	GDT_SEGMENT_REGISTER LDTR;
	GDT_SEGMENT_REGISTER TR;
	GLOBAL_DESCRIPTOR_TABLE_REGISTER GDTR;
	INTERRUPT_DESCRIPTOR_TABLE_REGISTER IDTR;
	uint64_t IA32_DEBUGCTL;
	uint32_t IA32_SYSENTER_CS;
	uint64_t IA32_SYSENTER_ESP;
	uint64_t IA32_SYSENTER_EIP;
	uint64_t IA32_PERF_GLOBAL_CTRL;
	uint64_t IA32_PAT;
	uint64_t IA32_EFER;
	uint64_t IA32_BNDCFGS;
	uint64_t IA32_RTIT_CTL;
#if (__INTEL_GENERATION__ >= 14)
	uint64_t IA32_LBR_CTL;
	uint64_t IA32_S_CET;
	uint64_t IA32_INTERRUPT_SSP_TABLE_ADDR;
	uint64_t IA32_PKRS;
	uint64_t SSP; // shadow stack pointer (1 setting of PKRS)
#endif
	uint32_t SMBASE; // base of SMRAM image
	uint32_t ActivityState;
	INTERRUPTIBILITY_STATE InterruptibilityState;
	PENDING_DEBUG_EXCEPTIONS PendingDebugExceptions;
	uint64_t VMCSLinkPointer;
	uint32_t VMXPreEmptionTimer;
	uint64_t PDPTE0;
	uint64_t PDPTE1;
	uint64_t PDPTE2;
	uint64_t PDPTE3;
	GUEST_INTERRUPT_STATUS GuestInterruptStatus;
	uint16_t PMLIndex;
}* PGUEST_STATE_AREA;

typedef struct HOST_STATE_AREA
{
	uint64_t CR0;
	uint64_t CR3;
	uint64_t CR4;
	uint64_t RSP;
	uint64_t RIP;
	uint16_t CS;
	uint16_t SS;
	uint16_t DS;
	uint16_t ES;
	uint16_t FS;
	uint16_t GS;
	uint16_t TR;
	uint64_t FSBaseAddress;
	uint64_t GSBaseAddress;
	uint64_t TRBaseAddress;
	uint64_t GDTRBaseAddress;
	uint64_t IDTRBaseAddress;
	uint32_t IA32_SYSENTER_CS;
	uint64_t IA32_SYSENTER_ESP;
	uint64_t IA32_SYSENTER_EIP;
	uint64_t IA32_PERF_GLOBAL_CTRL;
	uint64_t IA32_PAT;
	uint64_t IA32_EFER;
	uint64_t IA32_S_CET;
	uint64_t IA32_INTERRUPT_SSP_TABLE_ADDR;
	uint64_t IA32_PKRS;
	uint64_t SSP; // shadow stack pointer
}* PHOST_STATE_AREA;

typedef struct VM_CONTROL_STRUCTURE
{
	uint32_t RevisionId : 31;
	uint32_t Reserved : 1;
	uint32_t VmcsAbortIndicator;
	GUEST_STATE_AREA GuestStateArea;
	HOST_STATE_AREA HostStateArea;
	struct
	{
		PIN_BASED_VM_EXECUTION_CONTROLS PinBasedVmExecutionControls;
		PRIMARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS PrimaryProcessorBasedVmExecutionControls;
		SECONDARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS SecondaryProcessorBasedVmExecutionControls;
#if (__INTEL_GENERATION__ >= 12)
		TERITARY_PROCESSOR_BASED_VM_EXECUTION_CONTROLS TeritaryProcessorBasedVmExecutionControls;
#endif
		EXCEPTION_BITMAP ExceptionBitmap;
		uint64_t TSCOffset;
		uint64_t TSCMultiplier;
		uint64_t CR0GuestHostMask;
		uint64_t CR4GuestHostMask;
		uint64_t CR0ReadShadow;
		uint64_t CR4ReadShadow;
		uint64_t CR3TargetValue1;
		uint64_t CR3TargetValue2;
		uint64_t CR3TargetValue3;
		uint64_t CR3TargetValue4;
		uint64_t CR3TargetCount;
		uint64_t APICAccessAddress;
		uint64_t VirtualAPICAddress;
		TPR_THRESHOLD TPRThreshold;
		EOI_EXIT_BITMAP EOIExitBitmap;
		POSTED_INTERRUPT_NOTIFICATION_VECTOR PostedInterruptNotificationVector;
		uint64_t PostedInterruptDescriptorPhysicalAddress;
		uint64_t PostedInterruptDescriptorPointerTablePhysicalAddress;
		uint16_t LastPostedInterruptDescriptorPointerIndex; // contains the index of the last entry in the PID Table
		MSR_BITMAPS MsrsBitmap;
		uint64_t ExecutiveVMCSPointer; // used in SMM interrupts & SMM, SMM Vm exits also use this field
		EXTENDEND_PAGE_TABLE_POINTER ExtendedPageTablePointer; // base address of EPT PML4 Table (and some other bits for info)
		uint16_t VirtualProcessorIdentifier;
		uint32_t PLEGap;
		uint32_t PLEWindow;
		VM_FUNCTION_CONTROLS VmFunctionControls;
		uint64_t EPTPTable; // address pointing to a single page containing 512 pointers (4096 / 8) that are all Extended Page Table Pointer's
		uint64_t VMREADBitmapPhysicalAddress; // points to a page
		uint64_t VMWRITEBitmapPhysicalAddress; // points to a page
		uint64_t ENCLSExitingBitmap;
		uint64_t ENCLVExitingBitmap;
		uint64_t PCONFIGExitingBitmap;
		uint64_t PMLAddress; // 4kb aligned (virtual?) address (physical address is not specified so idk) of the Page Modification Log, consiting of 512 entries (4096 / 8)
		CONTROLS_FOR_VIRTUALIZATION_EXCEPTIONS ControlsForVirtualizationExceptions;
		uint64_t XSSExitingBitmap;
#if (__INTEL_GENERATION__ >= 12)
		SUB_PAGE_PERMISSION_TABLE_POINTER SubPagePermissionTablePointer;
		HYPERVISOR_MANAGED_LINEAR_ADDRESS_TRANSLATION_POINTER HypervisorManagedLinearAddressTranslationPointer;
		PASID_TRANSLATIONS PASIDTranslations;
#endif
	} VmExectionControlFields;
	struct
	{
		PRIMARY_VM_EXIT_CONTROLS PrimaryVmExitControls;
		SECONDARY_VM_EXIT_CONTROLS SecondaryVmExitControls;
		uint32_t VmExitMSRStoreCount;
		uint64_t VmExitMSRStorePhysicalAddress; // pointer to a 4KB aligned physical address that constitutes 2 pages (512 * 16)
		uint32_t VmExitMSRLoadCount;
		uint64_t VmExitMSRLoadPhysicalAddress; // pointer to a 4KB aligned physical address that constitutes 2 pages (512 * 16)
	} VmExitControlFields;
	struct
	{
		VM_ENTRY_CONTROLS VmEntryControls;
		uint32_t VmEntryMSRLoadCount;
		uint64_t VmEntryLoadMSRPhysicalAddress;
		VM_ENTRY_INTERRUPTION_INFORMATION_FIELD VmEntryInterruptionInformationField;
		uint32_t VmEntryExceptionErrorCode; // vm entry event-injection error code
		uint32_t VmEntryInstructionLength; // determine the value of RIP pushed onto the stack (probably the RSP of the host state or guest state)
	} VmEntryControlFields;
	struct
	{
		EXIT_REASON ExitReason;
		uint64_t ExitQualification;
		uint64_t GuestLinearAddress; // used in some other violations (check docs)
		uint64_t GuestPhysicalAddress; // used in EPT violations
		VM_EXIT_INTERRUPTION_INFORMATION VmExitInterruptionInformation;
		uint32_t VmExitInterruptionErrorCode;
		IDT_VECTORING_INFORMATION IDTVectoringInformation;
		uint32_t IDTVectoringErrorCode;
		INSTRUCTION_EXCEPTION_VM_EXITS InstructionExceptionVmExits; // vmexits caused by certain instructions
		uint64_t IORCX;
		uint64_t IORSI;
		uint64_t IORDI;
		uint64_t IORIP;
		uint32_t VMInstructionErrorField; // not used for VM Exits, instead its used for "errors encountered by a non faulting execution of one of the VMX Instructions"
	} VmExitInformationFields;
} *PVM_CONTROL_STRUCTURE;

typedef enum ACCESS_TYPE
{
	AC_FULL,
	AC_HIGH
};

typedef enum FIELD_TYPE
{
	FT_CONTROL,
	FT_VM_EXIT_INFORMATION,
	FT_GUEST_STATE,
	FT_HOST_STATE
};

typedef enum FIELD_WIDTH
{
	FW_16,
	FW_64,
	FW_32,
	FW_NATURAL
};

typedef struct VMX_OPERATION
{
	PVOID Aligned4KBVirtualReferenceToVMCS;
	PVM_CONTROL_STRUCTURE VmControlStructure;
	bool VmLaunchError;
};

typedef struct
{
	uint16_t Limit;
	uint64_t BaseAddress;
} DESCRIPTOR_TABLE_REGISTER, *PDESCRIPTOR_TABLE_REGISTER;

typedef enum HYPERVISOR_ERROR_CODES
{
	HV_OUT_OF_MEMORY,
	HV_INIT_FAILED,
	HV_VMX_ENTRY_FAILED,
	HV_FAILED_TO_SET_VMCS,
	HV_VMX_COULDNT_BE_ENABLED,
	HV_VMX_STARTUP_FAILED,
};

typedef struct APIC_ID
{
	uint32_t ApicId;
}* PAPIC_ID;

typedef struct IDT_INTERRUPT_ENTRY64
{
	uint16_t Offset1; // 0-15
	uint16_t SegmentSelector; // 16-31
	uint16_t Reserved : 5; // 32-36
	uint16_t Zeros1 : 3; // 37-39
	uint16_t Accessed : 1; // 40
	uint16_t Readable : 1; // 41
	uint16_t Conforming : 1; // 42
	uint16_t Type : 1; // 1 = code | 0 = data // 43
	uint16_t DescriptorType : 1; // 0 = system segment | 1 = code or data // 44
	uint16_t DPL : 2; // 45-46
	uint16_t Present : 1; // 47
	uint16_t Offset2; // 48-63
}* PIDT_INTERRUPT_ENTRY64;
#define IDT_INTERRUPT_ENTRY64_OFFSETLOWER 0xFFFFull
#define IDT_INTERRUPT_ENTRY64_SEGMENT_SELECTOR (0xFFFFull << 16)
#define IDT_INTERRUPT_ENTRY64_ZEROS1 (7ull << 37)
#define IDT_INTERRUPT_ENTRY64_ACCESSED (1ull << 40)
#define IDT_INTERRUPT_ENTRY64_READABLE (1ull << 41)
#define IDT_INTERRUPT_ENTRY64_CONFORMING (1ull << 42)
#define IDT_INTERRUPT_ENTRY64_TYPE (1ull << 43)
#define IDT_INTERRUPT_ENTRY64_DESCRIPTOR_TYPE (1 << 44)
#define IDT_INTERRUPT_ENTRY64_DPL (3ull << 45)
#define IDT_INTERRUPT_ENTRY64_PRESENT (1ull << 47)
#define IDT_INTERRUPT_ENTRY64_OFFSETUPPER (0xFFFFull << 48)

typedef struct IDT_INTERRUPT_ENTRY128 // all in physical memory
{
	uint16_t Offset1; // 0-15
	uint16_t SegmentSelector; // 16-31
	uint16_t IST : 3; // 32-34
	uint16_t Unk1 : 5; // set to 0 // 35-39
	uint16_t Accessed : 1; // 40
	uint16_t Readable : 1; // 41
	uint16_t Conforming : 1; // 42
	uint16_t Type : 1; // 1 = code | 0 = data // 43
	uint16_t DescriptorType : 1; // 0 = system segment | 1 = code or data // 44
	uint16_t DPL : 2; // 45-46
	uint16_t Present : 1; // 47
	uint16_t Offset2; // 48-63
	uint32_t Offset3; // 64 - 95
	uint32_t Reserved; // 96 - 127
}* PIDT_INTERRUPT_ENTRY128;
#define IDT_INTERRUPT_ENTRY128_OFFSETLOWER16 0xFFFFull
#define IDT_INTERRUPT_ENTRY128_SEGMENT_SELECTOR (0xFFFFull << 16)
#define IDT_INTERRUPT_ENTRY128_IST (7ull << 32)
#define IDT_INTERRUPT_ENTRY128_UNK1 (0x1Full << 35)
#define IDT_INTERRUPT_ENTRY128_ACCESSED (1ull << 40)
#define IDT_INTERRUPT_ENTRY128_READABLE (1ull << 41)
#define IDT_INTERRUPT_ENTRY128_CONFORMING (1ull << 42)
#define IDT_INTERRUPT_ENTRY128_TYPE (1ull << 43)
#define IDT_INTERRUPT_ENTRY128_DESCRIPTOR_TYPE (1ull << 44)
#define IDT_INTERRUPT_ENTRY128_DPL (3ull << 45)
#define IDT_INTERRUPT_ENTRY128_PRESENT (1ull << 47)
//#define IDT_INTERRUPT_ENTRY128_OFFSETUPPER48 (0xFFFFFFFFFFFF << 48)

typedef struct VMX_POINTER_TABLE_ENTRY
{
	uint32_t ApicId;
	PVOID VMCSReference; // Virtual Machine Control Structure virtual address that points to the physical address that holds the vmcs
	PVOID VMXONReference; // vmxon region virtual address that points to the physical address that holds the vmxon region
	PVOID VMCS; // virtual address of the vmcs
	PVOID VMXON; // virtual address of vmxon
	PVOID RSP; // Stack pointer of the vmexit handler
}* PVMX_POINTER_TABLE_ENTRY;

typedef struct CODE_SEGMENT_DESCRIPTOR
{
	uint64_t Reserved1 : 40; // 0-39
	uint64_t Accessed : 1; // 40
	uint64_t Readable : 1; // 41
	uint64_t Conforming : 1; // 42
	uint64_t Type : 1; // 1 = code | 0 = data // 43
	uint64_t DescriptorType : 1; // 0 = system segment | 1 = code or data // 44
	uint64_t DPL : 2; // 45-46
	uint64_t Present : 1; // 47
	uint64_t Reserved2 : 4; // 48-51
	uint64_t Available : 1; // 52
	uint64_t CodeSegmentTypeFlag : 1; // (L) 1 = 64 bit instructions | 0 = 32 bit instructions // 53
	uint64_t OperationSize : 1; // (D) 0 = 16 bit segment | 1 = 32 bit segment // 54
	uint64_t Granularity : 1; // defines whether Segment Limit defines the Amount of Bytes or Amount of Pages // 55
	uint64_t Reserved3 : 8; // 56-63
}* PCODE_SEGMENT_DESCRIPTOR;
#define CODE_SEGMENT_DESCRIPTOR_ACCESSED (1ull << 40)
#define CODE_SEGMENT_DESCRIPTOR_READABLE (1ull << 41)
#define CODE_SEGMENT_DESCRIPTOR_CONFORMING (1ull << 42)
#define CODE_SEGMENT_DESCRIPTOR_TYPE (1ull << 43)
#define CODE_SEGMENT_DESCRIPTOR_DESCRIPTOR_TYPE (1ull << 44)
#define CODE_SEGMENT_DESCRIPTOR_DPL (3ull << 45)
#define CODE_SEGMENT_DESCRIPTOR_PRESENT (1ull << 47)
#define CODE_SEGMENT_DESCRIPTOR_AVAILABLE (1ull << 52)
#define CODE_SEGMENT_DESCRIPTOR_CODE_SEGMENT_TYPE_FLAG (1ull << 53)
#define CODE_SEGMENT_DESCRIPTOR_OPERATION_SIZE (1ull << 54)
#define CODE_SEGMENT_DESCRIPTOR_GRANULARITY (1ull << 55)

typedef struct DATA_SEGMENT_DESCRIPTOR
{
	uint64_t SegmentLimit : 16; // 0-15
	uint64_t BaseAddressLower24 : 24; // 16-39
	uint64_t Accessed : 1; // 40
	uint64_t Writable : 1; // 41
	uint64_t ExpansionDirection : 1; // 0 = up | 1 = down // 42
	uint64_t Type : 1; // 1 = code | 0 = data // 43
	uint64_t DescriptorType : 1; // 0 = system segment | 1 = code or data // 44
	uint64_t DPL : 2; // 45-46
	uint64_t Present : 1; // 47
	uint64_t SegmentLimitUpper4 : 4; // 48-51
	uint64_t Available : 1; // 52
	uint64_t Reserved : 1; // 53
	uint64_t Big : 1; // (B) this flag when used by the SS register indicates the size of the stack pointer (1 = 32 bit | 0 = 16 bit) and can change what register the SP is in based on the size, when the segment is an expand down segment the B flag indicates the maximum address that can be reached (1 = 2^32 | 0 = 2^16) (both of these different definitions of the B flag can be employed at once)
	uint64_t Granularity : 1; // defines whether Segment Limit defines the Amount of Bytes or Amount of Pages // 55
	uint64_t BaseAddressUpper8 : 8; // 56-63
}* PDATA_SEGMENT_DESCRIPTOR;
#define DATA_SEGMENT_DESCRIPTOR_SEGMENT_LIMIT_LOWER16 (0xFFFFull)
#define DATA_SEGMENT_DESCRIPTOR_BASE_ADDRESS_LOWER24 (0xFFFFFFull << 16)
#define DATA_SEGMENT_DESCRIPTOR_ACCESSED (1ull << 40)
#define DATA_SEGMENT_DESCRIPTOR_WRITABLE (1ull << 41)
#define DATA_SEGMENT_DESCRIPTOR_EXPANSION_DIRECTION (1ull << 42)
#define DATA_SEGMENT_DESCRIPTOR_TYPE (1ull << 43)
#define DATA_SEGMENT_DESCRIPTOR_DESCRIPTOR_TYPE (1ull << 44)
#define DATA_SEGMENT_DESCRIPTOR_DPL (3ull << 45)
#define DATA_SEGMENT_DESCRIPTOR_PRESENT (1ull << 47)
#define DATA_SEGMENT_DESCRIPTOR_SEGMENT_LIMIT_UPPER (0xFull << 48)
#define DATA_SEGMENT_DESCRIPTOR_AVAILABLE (1ull << 52)
#define DATA_SEGMENT_DESCRIPTOR_BIG (1ull << 54)
#define DATA_SEGMENT_DESCRIPTOR_GRANULARITY (1ull << 55)
#define DATA_SEGMENT_DESCRIPTOR_BASE_ADDRESS_UPPER8 (0xFFull << 56)

typedef struct CALL_GATE_DESCRIPTOR
{
	uint16_t OffsetLower; // 0-15
	SEGMENT_SELECTOR SegmentSelector; // size is 16 bits // 16-31
	uint16_t ParamCount : 5; // 32-36
	uint16_t Unk1 : 3; // set to zero // 37-39
	uint16_t Type : 4; // 1100b // 40-43
	uint16_t Unk2 : 1; // set to zero // 44
	uint16_t DPL : 2; // 45-46
	uint16_t Present : 1; // 47
	uint16_t OffsetUpper; // 48-63
}* PCALL_GATE_DESCRIPTOR;
#define CALL_GATE_DESCRIPTOR_OFFSET_LOWER (0xFFFFull)
#define CALL_GATE_DESCRIPTOR_SEGMENT_SELECTOR (0xFFFFull << 16)
#define CALL_GATE_DESCRIPTOR_PARAM_COUNT (0x1Full << 32)
#define CALL_GATE_DESCRIPTOR_UNK1 (7ull << 37)
#define CALL_GATE_DESCRIPTOR_TYPE (0xFull << 40)
#define CALL_GATE_DESCRIPTOR_UNK2 (1ull << 44)
#define CALL_GATE_DESCRIPTOR_DPL (3ull << 45)
#define CALL_GATE_DESCRIPTOR (1ull << 47)
#define CALL_GATE_DESCRIPTOR_OFFSET_UPPER (0xFFFFull << 48)

typedef struct LDT_DESCRIPTOR // 16 bytes
{
	uint16_t SegmentLimit;
	uint32_t BaseAddressLower24 : 24;
	uint32_t Type : 4;
	uint32_t DescriptorType : 1; // 0 = system segment | 1 = code or data
	uint32_t DPL : 2;
	uint32_t Present : 1;
	uint64_t SegementLimitUpper4 : 4;
	uint64_t Available : 1;
	uint64_t Unk2 : 2;
	uint64_t Granularity : 1; // defines whether Segment Limit defines the Amount of Bytes or Amount of Pages
	uint64_t BaseAddressUpper40 : 40;
	uint64_t ReservedLower16 : 16; // cancer because retarded visual studio wants it to be aligned to a 64 bit number
	uint16_t ReservedUpper16;
}* PLDT_DESCRIPTOR;

typedef struct TSS_DESCRIPTOR
{
	uint64_t SegmentLimit : 16; // 0-15
	uint64_t BaseAddressLower24 : 24; // 16-39
	uint64_t Type : 4; // 40-43
	uint64_t Reserved1 : 1; // 44
	uint64_t DPL : 2; // 45-46
	uint64_t Present : 1; // 47
	uint64_t SegmentLimitUpper4 : 4; // 48-51
	uint64_t Available : 1; // 52
	uint64_t Reserved2 : 2; // 53-54
	uint64_t Granularity : 1; // 55
	uint64_t BaseAddressUpper40Low8 : 8; // 56-63
	uint64_t BaseAddressUpper32 : 32; // 64-95
	uint64_t Reserved3 : 24; // 96-127
}* PTSS_DESCRIPTOR;
#define TSS_DESCRIPTOR_SEGMENT_LIMIT 0xFFFFull
#define TSS_DESCRIPTOR_BASE_ADDRESS_LOWER_24 (0xFFFFFFull << 16)
#define TSS_DESCRIPTOR_TYPE (0xFull << 40)
#define TSS_DESCRIPTOR_RESERVED1 (1ull << 44)
#define TSS_DESCRIPTOR_DPL (3ull << 45)
#define TSS_DESCRIPTOR_PRESENT (1ull << 47)
#define TSS_DESCRIPTOR_SEGMENT_LIMIT_UPPER4 (0xFull << 48)
#define TSS_DESCRIPTOR_AVAILABLE (1ull << 52)
#define TSS_DESCRIPTOR_RESERVED2 (3ull << 53)
#define TSS_DESCRIPTOR_GRANULARITY (1ull << 55)
#define TSS_DESCRIPTOR_BASE_ADDRESS_UPPER40LOWER8 (0xFFull << 56)
#define TSS_DESCRIPTOR_UPPER_64_BASE_ADDRESS_UPPER40_UPPER32 (0xFFFFFFFFull)

typedef struct SEGMENT_DESCRIPTOR
{
	uint64_t SegementLimit : 16; // 0-15
	uint64_t BaseAddressLower24 : 24; // 16-39
	uint64_t Accessed : 1; // 40
	uint64_t Type : 2; // 41-42
	uint64_t SegmentType : 1; // 0 = data segment | 1 = code segment // 43
	uint64_t DescriptorType : 1; // 0 = system | 1 = code or data // 44
	uint64_t DPL : 2; // 45-46
	uint64_t Present : 1; // 47
	uint64_t SegementLimitUpper4 : 4; // 48-51
	uint64_t Available : 1; // 52
	uint64_t CodeSegementTypeFlag : 1; // (L) 1 = 64 bit instructions | 0 = 32 bit instructions // 53
	uint64_t OperationSize : 1; // (D) 0 = 16 bit segment | 1 = 32 bit segment // 54
	uint64_t Granularity : 1; // defines whether Segment Limit defines the Amount of Bytes or Amount of Pages // 55
	uint64_t BaseAddressUpper8 : 8; // 56-63
}* PSEGMENT_DESCRIPTOR;
#define SEGMENT_DESCRIPTOR_SEGMENT_LIMIT_LOWER16 (0xFFFFull)
#define SEGMENT_DESCRIPTOR_BASE_ADDRESS_LOWER24 (0xFFFFFFull << 16)
#define SEGMENT_DESCRIPTOR_ACCESSED (1ull << 40)
#define SEGMENT_DESCRIPTOR_TYPE (3ull << 41)
#define SEGMENT_DESCRIPTOR_SEGMENT_TYPE (1ull << 43)
#define SEGMENT_DESCRIPTOR_DESCRIPTOR_TYPE (1ull << 44)
#define SEGMENT_DESCRIPTOR_DPL (7ull << 45)
#define SEGMENT_DESCRIPTOR_PRESENT (1ull << 47)
#define SEGMENT_DESCRIPTOR_SEGMENT_LIMIT_UPPER4 (1ull << 48)
#define SEGMENT_DESCRIPTOR_AVAILABLE (1ull << 52)
#define SEGMENT_DESCRIPTOR_CODE_SEGMENT_TYPE_FLAG (1ull << 53)
#define SEGMENT_DESCRIPTOR_OPERATION_SIZE (1ull << 54)
#define SEGMENT_DESCRIPTOR_GRANULARITY (1ull << 55)
#define SEGMENT_DESCRIPTOR_BASE_ADDRESS_UPPER8 (0xFFull << 56)

typedef struct NONPRESENT_DESCRIPTOR
{
	uint64_t AvailableLower40 : 40;
	uint64_t Type : 4;
	uint64_t DescriptorType : 1; // 0 = system | 1 = code or data
	uint64_t DPL : 2;
	uint64_t Present : 1; // set to zero
	uint64_t AvailableUpper16 : 16; // 56 bits of total available space
}* PNONPRESENT_DESCRIPTOR;

typedef struct uint128_t
{
	uint64_t Lower;
	uint64_t Upper;
};

/*
typedef struct VMEXIT_REGISTERS
{
	uint64_t r15;
	uint64_t r14;
	uint64_t r13;
	uint64_t r12;
	uint64_t r11;
	uint64_t r10;
	uint64_t r9;
	uint64_t r8;
	uint64_t rdi;
	uint64_t rsi;
	uint64_t rbp;
	uint64_t rbx;
	uint64_t rdx;
	uint64_t rcx;
	uint64_t rax;
	uint64_t rip;
	uint64_t exit_reason;
	uint64_t instruction_length;
};
*/
typedef struct VMEXIT_REGISTERS
{
	uint64_t instruction_length;
	uint64_t exit_reason;
	uint64_t rip;
	uint64_t r15;
	uint64_t r14;
	uint64_t r13;
	uint64_t r12;
	uint64_t r11;
	uint64_t r10;
	uint64_t r9;
	uint64_t r8;
	uint64_t rdi;
	uint64_t rsi;
	uint64_t rbp;
	uint64_t rbx;
	uint64_t rdx;
	uint64_t rcx;
	uint64_t rax;
};

typedef struct CPUID_REGISTERS
{
	uint64_t rbx;
	uint64_t rcx;
	uint64_t rdx;
};

typedef struct GETSEC_REGISTERS
{
	uint64_t rbx;
	uint64_t rcx;
	uint64_t rdx;
};
#pragma pack(pop)

typedef enum ACTIVITY_STATE
{
	ACTIVITY_STATE_ACTIVE, // running normally
	ACTIVITY_STATE_HLT, // executed HLT
	ACTIVITY_STATE_SHUTDOWN, // triple fault or some other serious error
	ACTIVITY_STATE_WAIT_FOR_SIPI // inactive waiting for a startup IPI
};

typedef enum HYPERVISOR_SUPPORT
{
	HVS_VMWARE,
	HVS_CPU11
};