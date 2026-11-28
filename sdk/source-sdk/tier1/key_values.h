#pragma once

namespace key_values
{
    inline void* key_values()
    {
        using key_values_fn = void* (__fastcall*)(unsigned int);

        static key_values_fn key_values = (key_values_fn)memory::pattern_scanner(xorstr("client.dll"), xorstr("40 53 48 83 EC 20 48 8B D9 ? ? ? ? ? ? 8B D3 48 8B C8 4C 8B 00 48 83 C4 20 5B"));
        if (!key_values)
            throw;

        return key_values(0x40);
    }

    inline void* initialize(void* kv, const char* name)
    {
        using init_fn = void* (__fastcall*)(void*, const char*);

        static init_fn initialize = (init_fn)memory::pattern_scanner(xorstr("client.dll"), xorstr("40 53 48 83 EC 20 48 8B D9 C7 01 FF FF FF FF C6 41 20 00 48 8B C2 33 C9 B2 01"));
        if (!initialize)
            throw std::runtime_error("KeyValues constructor signature not found");

        return initialize(kv, name);
    }

    inline bool load_from_buffer(void* kv, char const* resource_name, const char* buffer, void* file_system = NULL, const char* path_id = NULL)
    {
        using load_from_buffer_fn = bool(__fastcall*)(void*, char const*, const char*, void*, const char*, void*);

        static load_from_buffer_fn load_from_buffer = (load_from_buffer_fn)memory::relative_to_absolute((uintptr_t)memory::pattern_scanner(xorstr("client.dll"), xorstr("E8 ? ? ? ? 0F B6 D8 FF 15 ? ? ? ?")), 1, 5);
        if (!load_from_buffer)
            throw;

        return load_from_buffer(kv, resource_name, buffer, file_system, path_id, 0);
    }
}
