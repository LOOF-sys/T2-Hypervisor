#include "..\Source.hpp"

#define DriverDirectory(drivername) "\\SystemRoot\\System32\\drivers\\"##drivername
#define DriverDirectoryA(drivername) "\\SystemRoot\\System32\\drivers\\"##drivername
#define DriverDirectoryW(drivername) L"\\SystemRoot\\System32\\drivers\\"##drivername

namespace Functions
{
	PVOID AllocateAlignedMemory(POOL_TYPE AllocationProtect, uint64_t Size, uint64_t AlignTo)
	{
		PVOID Address = ExAllocatePool(AllocationProtect, Size + AlignTo);
		if (!Address) return nullptr;
		Address = (PVOID)((uint64_t)Address + AlignTo);
		Address = (PVOID)((uint64_t)Address & (~AlignTo)); // align to 4 KB boundary
		return Address;
	}

	PVOID AllocateContiguousAlignedMemory(uint64_t Size, uint64_t AlignTo, void** PhysicalAddress)
	{
		if (!Size) return nullptr;
		PHYSICAL_ADDRESS MaxPhysicalAddress = {};
		MaxPhysicalAddress.QuadPart = MAXULONG64;

		PVOID VirtualAddress = MmAllocateContiguousMemory(Size + AlignTo, MaxPhysicalAddress);
		VirtualAddress = (PVOID)((uint64_t)VirtualAddress + AlignTo);
		VirtualAddress = (PVOID)((uint64_t)VirtualAddress & (~AlignTo));
		if (PhysicalAddress) *PhysicalAddress = (PVOID)MmGetPhysicalAddress(VirtualAddress).QuadPart;
		return VirtualAddress;
	}

	PVOID GetPhysicalAddressFromVirtual(PVOID VirtualAddress)
	{
		return (PVOID)MmGetPhysicalAddress(VirtualAddress).QuadPart;
	}
}