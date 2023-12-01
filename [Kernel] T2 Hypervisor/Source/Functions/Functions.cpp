#include "..\Source.hpp"

#define DriverDirectory(drivername) "\\SystemRoot\\System32\\drivers\\"##drivername
#define DriverDirectoryA(drivername) "\\SystemRoot\\System32\\drivers\\"##drivername
#define DriverDirectoryW(drivername) L"\\SystemRoot\\System32\\drivers\\"##drivername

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
} *PINITALIZE_WITH_REFERENCE;

#define InitalizeReferenceInDetailedMemory(Target, DetailedMemory) Target.Reference.VirtualAddress = DetailedMemory.VirtualAddress; Target.Reference.PhysicalAddress = DetailedMemory.PhysicalAddress; Target.Reference.AlignedVirtualAddr = DetailedMemory.AlignedVirtualAddr; Target.Reference.AlignedPhysicalAddr = DetailedMemory.AlignedPhysicalAddr

namespace Functions
{
	DETAILED_MEMORY AllocateAlignedMemory(POOL_TYPE AllocationProtect, uint64_t Size, uint64_t AlignTo, INITALIZE_WITH_REFERENCE InitalizeWithReference)
	{
		PVOID Address = ExAllocatePool(AllocationProtect, Size + AlignTo);
		if (!Address) return {};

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
			ReferenceToTargetPool.VirtualAddress = Address;
			Address = (PVOID)((uint64_t)Address + 0x1000);
			Address = (PVOID)((uint64_t)Address & (~0x1000));
			ReferenceToTargetPool.AlignedVirtualAddr = Address;
			*(void**)(ReferenceToTargetPool.AlignedVirtualAddr) = DetailedMemory.AlignedVirtualAddr;
			InitalizeReferenceInDetailedMemory(DetailedMemory, ReferenceToTargetPool);
		}

		return DetailedMemory;
	}

	DETAILED_MEMORY AllocateContiguousAlignedMemory(uint64_t Size, uint64_t AlignTo, INITALIZE_WITH_REFERENCE InitalizeWithReference)
	{
		if (!Size) return {};
		PHYSICAL_ADDRESS MaxPhysicalAddress = {};
		MaxPhysicalAddress.QuadPart = MAXULONG64;

		PVOID VirtualAddress = MmAllocateContiguousMemory(Size + AlignTo, MaxPhysicalAddress);
		if (!VirtualAddress) return {};

		DETAILED_MEMORY DetailedMemory = {};
		DetailedMemory.VirtualAddress = VirtualAddress;
		VirtualAddress = (PVOID)((uint64_t)VirtualAddress + AlignTo);
		VirtualAddress = (PVOID)((uint64_t)VirtualAddress & (~AlignTo));
		DetailedMemory.AlignedVirtualAddr = VirtualAddress;
		DetailedMemory.PhysicalAddress = (PVOID)MmGetPhysicalAddress(DetailedMemory.AlignedVirtualAddr).QuadPart;

		if (InitalizeWithReference.Enabled)
		{
			DETAILED_MEMORY ReferenceToTargetPool = {};
			VirtualAddress = ExAllocatePool(NonPagedPool, 0x2000);
			if (!VirtualAddress) return DetailedMemory;
			ReferenceToTargetPool.VirtualAddress = VirtualAddress;
			VirtualAddress = (PVOID)((uint64_t)VirtualAddress + 0x1000);
			VirtualAddress = (PVOID)((uint64_t)VirtualAddress & (~0x1000));
			ReferenceToTargetPool.AlignedVirtualAddr = VirtualAddress;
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
}