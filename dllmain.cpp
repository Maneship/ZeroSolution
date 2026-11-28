#include "hooks/hooks.h"

namespace
{
    void log_initialization(const char* message)
    {
        OutputDebugStringA(message);
        OutputDebugStringA("\n");
        char path[MAX_PATH];
        const DWORD length = GetTempPathA(MAX_PATH, path);
        if (!length || length >= MAX_PATH)
            return;
        const std::string filename = std::string(path) + "sherygate-init.log";
        HANDLE file = CreateFileA(filename.c_str(), FILE_APPEND_DATA,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return;
        DWORD written;
        WriteFile(file, message, static_cast<DWORD>(strlen(message)), &written, nullptr);
        WriteFile(file, "\r\n", 2, &written, nullptr);
        CloseHandle(file);
    }
}

BOOL WINAPI dll_detach()
{
    hooks::shutdown();
    render_manager::shutdown();

#ifdef _DEBUG
    utilities::detach_console();
#endif

    return TRUE;
}

DWORD WINAPI dll_entry(LPVOID thread_parameter)
{
    log_initialization("x64: waiting for game modules");
    while (!utilities::game_is_full_loaded())
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

#ifdef _DEBUG
    utilities::attach_console();
#endif

    const char* stage = "interfaces";
    try
    {
        log_initialization(stage);
        interfaces::initialize();
        stage = "netvars";
        log_initialization(stage);
        netvars::get().initialize();
        stage = "hooks";
        log_initialization(stage);
        hooks::initialize();
        log_initialization("initialization complete");
    }
    catch (const std::exception& error)
    {
        log_initialization(stage);
        log_initialization(error.what());
        return EXIT_FAILURE;
    }

    while (!globals::unload)
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

    dll_detach();

    FreeLibraryAndExitThread(static_cast<HMODULE>(thread_parameter), EXIT_SUCCESS);
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    switch (reason)
    {
    case DLL_PROCESS_ATTACH:
    {
        DisableThreadLibraryCalls(instance);

        HANDLE handle = CreateThread(nullptr, NULL, dll_entry, instance, NULL, nullptr);
        if (handle)
            CloseHandle(handle);

        break;
    }
    }

    return TRUE;
}
