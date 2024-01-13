#include "..\Source.hpp"
#include "../Functions/Functions.hpp"
#include "../vmx/vmx.hpp"
using namespace Functions;

namespace HV
{
	void IPIHandler()
	{

	}

	// places all other processors under virtualization and handles virtualization shutdown
	HYPERVISOR_ERROR_CODES CreateHostHypervisor()
	{
		USING_STDCOUT;
		auto IDTR = (PDESCRIPTOR_TABLE_REGISTER)AllocateMemory(NonPagedPool, sizeof(DESCRIPTOR_TABLE_REGISTER));
		if (!IDTR) return HV_OUT_OF_MEMORY;

		getidt(IDTR);
		auto IDT = (PIDT_INTERRUPT_ENTRY128)IDTR->BaseAddress;
	}
}