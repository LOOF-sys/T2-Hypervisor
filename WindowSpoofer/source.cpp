#include "source.hpp"

// create hooks into RegisterClass and CreateWindow and randomize the names
void MainFunction()
{

}

int __stdcall DllMain(HMODULE Module, DWORD CallReason, PVOID)
{
	if (CallReason == DLL_PROCESS_ATTACH)
	{
		std::thread(MainFunction).detach();
		return;
	}
	return 0;
}