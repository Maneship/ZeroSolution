LRESULT CALLBACK hooks::handles::wndproc(HWND hwnd, UINT msg, WPARAM w_param, LPARAM l_param)
{
    // Обрабатываем ESC для закрытия меню софта
    if (msg == WM_KEYDOWN && w_param == VK_ESCAPE) {
        if (settings::menu::opened && interfaces::engine->is_in_game()) {
            settings::menu::opened = false;
            // Пропускаем ESC дальше, чтобы закрылось и ESC меню игры
        }
    }

    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, w_param, l_param))
        return true;

    return CallWindowProcW(originals::wndproc, hwnd, msg, w_param, l_param);
}