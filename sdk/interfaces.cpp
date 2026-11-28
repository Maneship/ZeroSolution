#include "interfaces.h"

void interfaces::initialize()
{
	engine = memory::capture_interface<c_engine_client>(xorstr("engine.dll"), xorstr("VEngineClient015"));
	if (!engine)
		throw std::runtime_error("interfaces::initialize: engine is null");

	panel = memory::capture_interface<i_panel>(xorstr("vgui2.dll"), xorstr("VGUI_Panel009"));
	if (!panel)
		throw std::runtime_error("interfaces::initialize: panel is null");

	render_view = memory::capture_interface<i_render_view>(xorstr("engine.dll"), xorstr("VEngineRenderView014"));
	if (!render_view)
		throw std::runtime_error("interfaces::initialize: render_view is null");

	entity_list = memory::capture_interface<c_entity_list>(xorstr("client.dll"), xorstr("VClientEntityList003"));
	if (!entity_list)
		throw std::runtime_error("interfaces::initialize: entity_list is null");

	material_system = memory::capture_interface<c_material_system>(xorstr("materialsystem.dll"), xorstr("VMaterialSystem080"));
	if (!material_system)
		throw std::runtime_error("interfaces::initialize: material_system is null");

	hl_client = memory::capture_interface<c_hl_client>(xorstr("client.dll"), xorstr("VClient017"));
	if (!hl_client)
		throw std::runtime_error("interfaces::initialize: hl_client is null");

	engine_vgui = memory::capture_interface<c_engine_vgui>(xorstr("engine.dll"), xorstr("VEngineVGui001"));
	if (!engine_vgui)
		throw std::runtime_error("interfaces::initialize: engine_vgui is null");

	model_info = memory::capture_interface<c_model_info>(xorstr("engine.dll"), xorstr("VModelInfoClient006"));
	if (!model_info)
		throw std::runtime_error("interfaces::initialize: model_info is null");

	engine_trace = memory::capture_interface<i_engine_trace>(xorstr("engine.dll"), xorstr("EngineTraceClient003"));
	if (!engine_trace)
		throw std::runtime_error("interfaces::initialize: engine_trace is null");

	lua_shared = memory::capture_interface<c_lua_shared>(xorstr("lua_shared.dll"), xorstr("LUASHARED003"));
	if (!lua_shared)
		throw std::runtime_error("interfaces::initialize: lua_shared is null");

	cvar = memory::capture_interface<c_cvar>(xorstr("vstdlib.dll"), xorstr("VEngineCvar004"));
	if (!cvar)
		throw std::runtime_error("interfaces::initialize: cvar is null");

	model_render = memory::capture_interface<c_model_render>(xorstr("engine.dll"), xorstr("VEngineModel016"));
	if (!model_render)
		throw std::runtime_error("interfaces::initialize: model_render is null");

	prediction = memory::capture_interface<i_prediction>(xorstr("client.dll"), xorstr("VClientPrediction001"));
	if (!prediction)
		throw std::runtime_error("interfaces::initialize: prediction is null");

	game_movement = memory::capture_interface<i_game_movement>(xorstr("client.dll"), xorstr("GameMovement001"));
	if (!game_movement)
		throw std::runtime_error("interfaces::initialize: game_movement is null");

	physics_surface_props = memory::capture_interface<i_physics_surface_props>(xorstr("vphysics.dll"), xorstr("VPhysicsSurfaceProps001"));
	if (!physics_surface_props)
		throw std::runtime_error("interfaces::initialize: physics_surface_props is null");

	move_helper = memory::get_vmt_from_instruction<i_move_helper>((uintptr_t)memory::pattern_scanner(xorstr("client.dll"), xorstr("48 89 05 ? ? ? ? E9 ? ? ? ? CC CC CC CC CC CC 48 83 EC 28")));
	if (!move_helper)
		throw std::runtime_error("interfaces::initialize: move_helper is null");

	view_render = memory::get_vmt_from_instruction<i_view_render>((uintptr_t)memory::pattern_scanner(xorstr("client.dll"), xorstr("48 8B 0D ? ? ? ? 48 8B 01 FF 50 18 48 8B 0D ? ? ? ? E8 ? ? ? ?")));
	if (!view_render)
		throw std::runtime_error("interfaces::initialize: view_render is null");

	input = memory::get_vmt_from_instruction<c_input>((uintptr_t)memory::pattern_scanner(xorstr("client.dll"), xorstr("48 8B 0D ? ? ? ? 48 8B 01 48 FF A0 90 00 00 00 CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC 48 8B 0D ? ? ? ?")));
	if (!input)
		throw std::runtime_error("interfaces::initialize: input is null");

	render = memory::get_vmt_from_instruction<c_render>((uintptr_t)memory::pattern_scanner(xorstr("engine.dll"), xorstr("48 8B 0D ? ? ? ? 48 8B 01 48 FF 60 60 CC CC 48 8D 05 ? ? ? ?")));
	if (!render)
		throw std::runtime_error("interfaces::initialize: render is null");

	client_mode_shared = memory::get_vmt_from_instruction<c_client_mode_shared>((uintptr_t)memory::pattern_scanner(xorstr("client.dll"), xorstr("48 8B 0D ? ? ? ? 48 8B 01 48 FF 60 50 CC CC 48 83 EC 28")));
	if (!client_mode_shared)
		throw std::runtime_error("interfaces::initialize: client_mode_shared is null");

	auto global_vars_address = memory::relative_to_absolute((uintptr_t)memory::pattern_scanner(xorstr("client.dll"), xorstr("48 8B 05 ? ? ? ? 83 78 1C 01 75 29 0F B6 45 3E 41 88 86")), 0x3, 7);
	if (!global_vars_address)
		throw std::runtime_error("Global vars signature not found");
	global_vars = *(c_global_vars**)global_vars_address;
	if (!global_vars)
		throw std::runtime_error("interfaces::initialize: global_vars is null");

	client_state = (c_client_state*)memory::relative_to_absolute(memory::get_virtual((PVOID**)engine, 84), 0x3, 0x7);
	if (!client_state)
		throw std::runtime_error("interfaces::initialize: client_state is null");

	random_stream = memory::get_vmt_from_instruction<c_uniform_random_stream>((uintptr_t)GetProcAddress(GetModuleHandleA(xorstr("vstdlib.dll")), xorstr("RandomSeed")), 0x2);
	if (!random_stream)
		throw std::runtime_error("interfaces::initialize: random_stream is null");

	game_event_manager = memory::capture_interface<c_game_event_manager>(xorstr("engine.dll"), xorstr("GAMEEVENTSMANAGER002"));
	if (!game_event_manager)
		throw std::runtime_error("interfaces::initialize: game_event_manager is null");

	window = FindWindowW(xorstr(L"Valve001"), NULL);
	if (!window)
		throw std::runtime_error("interfaces::initialize: window is null");
}
