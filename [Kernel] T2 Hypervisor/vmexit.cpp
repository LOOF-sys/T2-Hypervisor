#include "source.hpp"
#include "functions.hpp"

// page fault BSOD when vmcall is done (prob cr3 change)
extern "C" void __stdcall cvmexit_handler(VMEXIT_REGISTERS* registers)
{
	__debugbreak();
	uint64_t RSP = 0;
	__vmx_vmread(VMX_GUESTSTATE_RSP, &RSP);
	uint64_t ExitReason = registers->exit_reason & 0xFFFF;
	switch (ExitReason)
	{
	case EXIT_CODE_CPUID:
	{
		registers->rax = __cpuid__(registers->rax, &registers->rbx, &registers->rcx, &registers->rdx);
		break;
	}
	case EXIT_CODE_GETSEC:
	{
		registers->rax = _getsec(registers->rax, &registers->rbx, &registers->rcx);
		break;
	}
	case EXIT_CODE_INVD:
	{
		_invd(); // invalidate caches
		break;
	}
	case EXIT_CODE_XSETBV:
	{
		uint64_t xcr_value = (registers->rax | (registers->rdx << 32));
		_xsetbv(registers->rcx, xcr_value);
		break;
	}
	case EXIT_CODE_WRMSR:
	{
		uint64_t msr_value = (registers->rax | (registers->rdx << 32));
		__writemsr(registers->rcx, msr_value);
		break;
	}
	case EXIT_CODE_RDMSR:
	{
		uint64_t value = __readmsr(registers->rcx);
		registers->rax = value & (0xffffffff);
		registers->rdx = value >> 32;
		break;
	}
	case EXIT_CODE_VMCALL:
	{
		registers->rax = 0xFAC4;
		break;
	}
	case EXIT_CODE_TRIPLE_FAULT:
	{
		break; // leave the cpu to restart itself
	}
	case EXIT_CODE_INIT:
	{
		_throw_dbg_exception_(registers, 0xA600DEAD);
		break;
	}
	case EXIT_CODE_TASK_SWITCH:
	{
		_throw_dbg_exception_(registers, 0xA500DEAD);
		break;
	}
	default: // unsupported
		_throw_dbg_exception_(registers, 0xA400DEAD);
		break;
	}
	registers->rip = registers->rip + registers->instruction_length;
}