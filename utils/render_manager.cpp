#include "../dependencies/data/fonts/fa_solid_data.h"
#include "../features/menu/zero_fonts.h"
#include "render_manager.h"
#include "../features/menu/menu.h"

void render_manager::load_fonts() {
	ImGuiIO& io = GetIO();

	static const ImWchar unicode_ranges[] = { 0x0020, 0xFFFF, 0 };

	ImFontConfig fontCfg2;
	fontCfg2.FontDataOwnedByAtlas = false;
	fontCfg2.PixelSnapH = true;
	fontCfg2.OversampleH = fontCfg2.OversampleV = 1;
	fontCfg2.FontBuilderFlags |= ImGuiFreeTypeBuilderFlags::ImGuiFreeTypeBuilderFlags_MonoHinting | ImGuiFreeTypeBuilderFlags_Monochrome;

	fonts::esp_font = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\Tahoma.ttf", 13.0f, &fontCfg2, unicode_ranges);

	ImFontConfig fontCfg;
	fontCfg.FontDataOwnedByAtlas = false;

	fonts::josefin_sans_regular = io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(zero_menu::outfit_regular), sizeof(zero_menu::outfit_regular), 17.0f, &fontCfg);
	fontCfg.MergeMode = true;
	io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\Tahoma.ttf", 16.0f, &fontCfg, unicode_ranges);

	fontCfg.MergeMode = false;
	fonts::josefin_sans_header = io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(zero_menu::outfit_bold), sizeof(zero_menu::outfit_bold), 22.0f, &fontCfg);
	fontCfg.MergeMode = true;
	io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\Tahoma.ttf", 18.0f, &fontCfg, unicode_ranges);

    ImFontConfig icons;
    icons.FontDataOwnedByAtlas=false;
    icons.PixelSnapH=true;
    icons.OversampleH=icons.OversampleV=2;
    static const ImWchar icon_ranges[]={0xf000,0xf8ff,0};
    fonts::font_icon=io.Fonts->AddFontFromMemoryTTF(
        const_cast<unsigned char*>(zero_menu::fa_solid_data),sizeof(zero_menu::fa_solid_data),18.f,&icons,icon_ranges);

}

void render_manager::setup_imgui(IDirect3DDevice9* device)
{
	static std::once_flag once;
	std::call_once(once, [&]
		{
			CreateContext();
			ImGui_ImplWin32_Init(interfaces::window);
			ImGui_ImplWin32_GetDpiScaleForHwnd(interfaces::window);
			ImGui_ImplDX9_Init(device);

			draw_list = new ImDrawList(GetDrawListSharedData());

			StyleColorsDark();
			render_manager::load_fonts();
		});
}

void render_manager::shutdown()
{
	menu::shutdown();
	release_device_objects();
	if (!GetCurrentContext())
		return;

	if (draw_list)
	{
		delete draw_list;
		draw_list = nullptr;
	}

	ImGui_ImplDX9_Shutdown();
	ImGui_ImplWin32_Shutdown();
	DestroyContext();
}

void render_manager::start_render()
{
	c_mat_render_context* ctx = interfaces::material_system->get_render_context();
	if (ctx)
	{
		ctx->begin_render();
		rt = ctx->get_render_target();
		ctx->set_render_target(nullptr);
		ctx->end_render();
	}

	ImGui_ImplDX9_NewFrame();
	ImGui_ImplWin32_NewFrame();
	NewFrame();
}

void render_manager::end_render()
{
	EndFrame();
	Render();

    // Submit visuals and menu in one backend pass (one VB/IB upload and state capture).
    ImDrawData* data=GetDrawData();
    if (interfaces::engine->is_in_game() && draw_list
        && draw_list->VtxBuffer.Size>0 && draw_list->IdxBuffer.Size>0)
    {
        data->AddDrawList(draw_list);
        // The ESP list belongs behind every menu/window list.
        std::rotate(data->CmdLists.begin(),data->CmdLists.end()-1,data->CmdLists.end());
    }
    ImGui_ImplDX9_RenderDrawData(data);

	if (rt)
	{
		c_mat_render_context* ctx = interfaces::material_system->get_render_context();
		if (ctx)
		{
			ctx->begin_render();
			ctx->set_render_target(rt);
			ctx->end_render();
		}
	}

	rt = nullptr;
}

void render_manager::setup_states(IDirect3DDevice9* device)
{
    if (!pixel_state && FAILED(device->CreateStateBlock(D3DSBT_ALL, &pixel_state)))
        return;
    if (FAILED(pixel_state->Capture()))
    {
        release_device_objects();
        return;
    }

	device->SetRenderState(D3DRS_LIGHTING, FALSE);
	device->SetRenderState(D3DRS_FOGENABLE, FALSE);
	device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
	device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);

	device->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
	device->SetRenderState(D3DRS_SCISSORTESTENABLE, TRUE);
	device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
	device->SetRenderState(D3DRS_STENCILENABLE, FALSE);

	device->SetRenderState(D3DRS_MULTISAMPLEANTIALIAS, TRUE);
	device->SetRenderState(D3DRS_ANTIALIASEDLINEENABLE, TRUE);

	device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
	device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
	device->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, TRUE);
	device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	device->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_INVDESTALPHA);
	device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	device->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_ONE);

	device->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
	device->SetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA);
}

void render_manager::backup_states(IDirect3DDevice9* device)
{
	if (pixel_state) pixel_state->Apply();
}

void render_manager::release_device_objects()
{
    if (pixel_state) { pixel_state->Release(); pixel_state=nullptr; }
    rt=nullptr;
}
