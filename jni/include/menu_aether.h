#pragma once

#include "imgui.h"

// ============================================================
//  AETHER 菜单（整合进LS内核）对外接口
//  实现在 src/menu_aether.cpp / src/menu_pages.cpp
// ============================================================

float MenuAether_UiScale(int screen_width, int screen_height);
const char* MenuAether_GlyphText();

void MenuAether_LoadConfig();
bool MenuAether_SaveConfig();

void MenuAether_SetFonts(ImFont* ui_font, ImFont* display_font);
void MenuAether_SetBackgroundTexture(int index, ImTextureID texture, int width, int height);
void MenuAether_SetLogoTexture(ImTextureID texture, int width, int height);

// 每帧在 drawBegin() 之后调用。visible 指向LS的 悬浮窗 开关，
// 菜单右上角 × 会把它置为 false（只隐藏，不结束进程）。
void MenuAether_Render(bool* visible);

// ---------------- LS侧钩子（在 悬浮窗.cpp 实现） ----------------
bool BiziMenu_IsConnected();
void BiziMenu_Connect();
void BiziMenu_SaveAll();
void BiziMenu_ReloadAll();
void BiziMenu_Exit();
