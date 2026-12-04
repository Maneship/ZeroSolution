#pragma once
namespace zero_menu {
inline void drawIcon(ImDrawList* draw,const char* glyph,ImVec2 centre,float size,ImU32 color) {
    auto* font=fonts::font_icon;
    if(!font) return;
    unsigned int codepoint=0;
    ImTextCharFromUtf8(&codepoint,glyph,nullptr);
    const auto* shape=font->FindGlyphNoFallback(static_cast<ImWchar>(codepoint));
    if(!shape) return;
    const float scale=size/font->FontSize;
    const ImVec2 origin{centre.x-(shape->X0+shape->X1)*scale*.5f,
                        centre.y-(shape->Y0+shape->Y1)*scale*.5f};
    draw->AddText(font,size,origin,color,glyph);
}
inline void navigationIcon(ImDrawList* draw,int section,ImVec2 centre,float size,ImU32 color) {
    const char* glyph=ICON_FA_TH_LARGE;
    switch(section) {
    case 11:glyph=ICON_FA_BULLSEYE;break;
    case 12:glyph=ICON_FA_EYE;break;
    case 13:glyph=ICON_FA_CODE;break;
    case 14:glyph=ICON_FA_FOLDER_OPEN;break;
    case 15:glyph=ICON_FA_LIST_UL;break;
    case 0:glyph=ICON_FA_SLIDERS_H;break;
    default:break;
    }
    drawIcon(draw,glyph,centre,size,color);
}
}
