#pragma once
#include <cstddef>

class i_net_message
{
public:
	int get_group()
	{
		return memory::call_v_function<int(__thiscall*)(void*)>(this, 8)(this);
	}

	const char* get_name()
	{
		return memory::call_v_function<const char* (__thiscall*)(void*)>(this, 9)(this);
	}
};

class NET_SetConVar : public i_net_message
{
public:
    NET_SetConVar(const char* name, const char* value)
    {
        auto* match = memory::pattern_scanner(xorstr("engine.dll"),
            xorstr("48 8D 0D ? ? ? ? 48 89 7C 24 30 48 89 4C 24 20 41 B8 04 01 00 00"));
        if (!match || !name || !value)
            throw std::runtime_error("NET_SetConVar initialization failed");
        vtable = reinterpret_cast<void*>(memory::relative_to_absolute((uintptr_t)match, 3, 7));
        const auto copy_text = [](char (&dst)[260], const char* src) {
            size_t n = 0;
            while (n < sizeof(dst) - 1 && src[n]) { dst[n] = src[n]; ++n; }
            dst[n] = '\0';
        };
        copy_text(entry.name, name);
        copy_text(entry.value, value);
        data = &entry;
        allocation_count = 1;
        grow_size = -1;
        size = 1;
        elements = &entry;
    }
    NET_SetConVar(const NET_SetConVar&) = delete;
    NET_SetConVar& operator=(const NET_SetConVar&) = delete;

private:
    struct entry_t { char name[260]; char value[260]; };
    void* vtable = nullptr;
    bool reliable = true;
    char pad[7]{};
    void* channel = nullptr;
    void* handler = nullptr;
    entry_t* data = nullptr;
    int allocation_count = 0;
    int grow_size = 0;
    int size = 0;
    int padding = 0;
    entry_t* elements = nullptr;
    entry_t entry{};
};

static_assert(sizeof(NET_SetConVar) == 0x248);

class c_net_channel
{
public:
	char pad[8];
	int unk;
	int out_sequence_nr;
	int in_sequence_nr;
	int out_sequence_nr_ack;
	int out_reliable_state;
	int in_reliable_state;
	int choked_packets;

public:
	const char* get_address()
	{
		return memory::call_v_function<const char* (__thiscall*)(void*)>(this, 1)(this);
	}

	float get_latency(int flow)
	{
		return memory::call_v_function<float(__thiscall*)(void*, int)>(this, 9)(this, flow);
	}

	bool send_net_msg(i_net_message& msg, bool force_reliable = false, bool voice = false)
	{
		return memory::call_v_function<bool(__thiscall*)(void*, i_net_message&, bool, bool)>(this, 40)(this, msg, force_reliable, voice);
	}

	bool transmit(bool only_reliable = false)
	{
		return memory::call_v_function<bool(__fastcall*)(void*, bool)>(this, 47)(this, only_reliable);
	}
};

struct bf_write
{
	uint8_t* m_pData;
	int      m_nDataBytes;
	int      m_nDataBits;
	int      m_iCurBit;
	bool     m_bOverflow;
	bool     m_bAssertOnOverflow;
	char     pad[2];
	const char* m_pDebugName;

	void start_writing(void* data, int bytes)
	{
		m_pData = (uint8_t*)data;
		m_nDataBytes = bytes & ~3;
		m_nDataBits = m_nDataBytes * 8;
		m_iCurBit = 0;
		m_bOverflow = false;
		m_bAssertOnOverflow = true;
	}
};

struct bf_read
{
	uint8_t* m_pData;
	int      m_nDataBytes;
	int      m_nDataBits;
	int      m_iCurBit;
	bool     m_bOverflow;
	bool     m_bAssertOnOverflow;
	char     pad[2];
	const char* m_pDebugName;
};

class c_clc_move : public i_net_message
{
public:
	void* vtable;
	bool     m_bReliable;
	char     pad0[7];
	void* m_NetChannel;
	void* m_pMsgHandler;
	int      m_nBackupCommands;    // +0x20
	int      m_nNewCommands;       // +0x24
	int      m_nLength;            // +0x28
	char     pad1[4];              // +0x2c
	bf_read  m_DataIn;             // +0x30
	bf_write m_DataOut;            // +0x50

	static inline void** s_vtbl = nullptr;

	void construct()
	{
		*reinterpret_cast<void***>(this) = s_vtbl;
		m_bReliable = false;
		m_NetChannel = nullptr;
		m_pMsgHandler = nullptr;
		m_nBackupCommands = 0;
		m_nNewCommands = 0;
		m_nLength = 0;
		memset(&m_DataIn, 0, sizeof(m_DataIn));
		memset(&m_DataOut, 0, sizeof(m_DataOut));
		m_DataIn.m_nDataBits = -1;
		m_DataOut.m_nDataBits = -1;
		m_DataIn.m_bAssertOnOverflow = true;
		m_DataOut.m_bAssertOnOverflow = true;
	}

	static void capture_vtbl(i_net_message& live_msg)
	{
		if (!s_vtbl)
			s_vtbl = *reinterpret_cast<void***>(&live_msg);
	}
};
static_assert(sizeof(bf_read) == 0x20);
static_assert(sizeof(bf_write) == 0x20);
static_assert(offsetof(bf_write, m_iCurBit) == 0x10);
static_assert(offsetof(c_clc_move, m_nLength) == 0x28);
static_assert(offsetof(c_clc_move, m_DataIn) == 0x30);
static_assert(offsetof(c_clc_move, m_DataOut) == 0x50);
static_assert(sizeof(c_clc_move) == 0x70);
