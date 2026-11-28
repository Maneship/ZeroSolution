#include "../../../utils/performance.h"
#include "../../../features/menu/menu.h"

static struct MenuHotkeyInitializer {
    MenuHotkeyInitializer() {
        if (settings::menu::menu_hotkey.key == ImGuiKey_None) {
            settings::menu::menu_hotkey.key = ImGuiKey_Insert;
            settings::menu::menu_hotkey.type = hotkey_t::toggle;
        }
    }
} menu_hotkey_init;

HRESULT APIENTRY hooks::handles::present(IDirect3DDevice9* device, CONST RECT* src, CONST RECT* dest, HWND wnd_override, CONST RGNDATA* dirty_region)
{
    render_manager::setup_imgui(device);
    render_manager::setup_states(device);
    render_manager::start_render();


    // Проверяем хоткей меню
    check_menu_hotkey();

    menu::render(device);
    miscellaneous::spectators_list();
    hitmarkers::draw();
    render_manager::end_render();
    render_manager::backup_states(device);
    performance::flush();

    return originals::present(device, src, dest, wnd_override, dirty_region);
}