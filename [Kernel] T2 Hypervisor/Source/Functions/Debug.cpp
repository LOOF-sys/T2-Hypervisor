#include "..\Source.hpp"
#include "..\Functions/Functions.hpp"
#include "..\vmx/vmx.hpp"
#include "..\Hypervisor/Hypervisor.hpp"
using namespace Functions;

// Ae = And exit for executing the routine then exiting the thread (useful for single use threads)
namespace Debug
{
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
			DbgPrintEx(0, 0, "IDT Info: {\n     BaseAddress: %p\n     Limit: %i\n}\n", IDT->BaseAddress, IDT->Limit);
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
			DbgPrintEx(0, 0, "IDT Info: {\n     BaseAddress: %p\n     Limit: %i\n}\n", IDT->BaseAddress, IDT->Limit);
			ExitThread(0);
			return;
		}

		getidt(IDT);
		ExitThread(0);
	}
}