#include "min_hook.h"

#include <stdexcept>
#include <string>
#include <cstdint>

c_min_hook::c_min_hook()
{
	if (MH_Initialize() != MH_OK)
		throw;
}

c_min_hook::~c_min_hook()
{
	MH_RemoveHook(MH_ALL_HOOKS);
	MH_Uninitialize();
}

bool c_min_hook::create_hook(LPVOID target, PVOID detour, LPVOID* original)
{
	const auto status = MH_CreateHook(target, detour, original);
	if (status != MH_OK)
		throw std::runtime_error("MH_CreateHook target=" + std::to_string(reinterpret_cast<uintptr_t>(target)) + " status=" + std::to_string(static_cast<int>(status)));
	return true;
}

bool c_min_hook::enable_hook(PVOID hook)
{
	const auto status = MH_EnableHook(hook);
	if (status != MH_OK)
		throw std::runtime_error("MH_EnableHook status=" + std::to_string(static_cast<int>(status)));
	return true;
}

bool c_min_hook::remove_all_hooks()
{
	return MH_DisableHook(MH_ALL_HOOKS) == MH_OK;
}
