int __fastcall hooks::handles::html_panel_paint(void* html_panel)
{
    static std::once_flag once;
    std::call_once(once, [&]() { globals::menu_panel = html_panel; });
    return originals::html_panel_paint(html_panel);
}
