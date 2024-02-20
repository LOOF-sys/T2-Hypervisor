#include "Source.hpp"

int __stdcall DllMain(HMODULE Module, DWORD CallReason, PVOID)
{
	return 0;
}

int __declspec(dllexport) Shit()
{
	return 1 + 1;
}