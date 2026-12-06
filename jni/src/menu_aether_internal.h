#pragma once

// AETHER 菜单内部共享声明：框架（menu_aether.cpp）与页面（menu_pages.cpp）共用。

#include "imgui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace ma {

// ---------------- 主题 ----------------
struct Theme {
    const char* nameCn;
    const char* nameEn;
    ImU32 accent;
    ImU32 accent2;
    ImU32 previewTop;
    ImU32 previewBottom;
};

constexpr int kBackgroundCount = 3;
constexpr int kPageCount = 3;

extern const Theme kThemes[kBackgroundCount];

extern const char* kNavCn[kPageCount];
extern const char* kNavEn[kPageCount];
extern const char* kPageSubtitle[kPageCount];

// ---------------- 颜色（运行时调色板：皮肤切换时整体换值） ----------------
inline ImU32 C_TEXT = IM_COL32(22, 28, 37, 255);
inline ImU32 C_TEXT_SOFT = IM_COL32(54, 65, 79, 255);
inline ImU32 C_MUTED = IM_COL32(102, 114, 130, 255);
inline ImU32 C_PANEL_TOP = IM_COL32(250, 252, 255, 226);
inline ImU32 C_PANEL_BOTTOM = IM_COL32(237, 242, 249, 236);
inline ImU32 C_SIDEBAR_TOP = IM_COL32(250, 252, 255, 184);
inline ImU32 C_SIDEBAR_BOTTOM = IM_COL32(235, 240, 247, 210);
inline ImU32 C_CARD_TOP = IM_COL32(255, 255, 255, 168);
inline ImU32 C_CARD_BOTTOM = IM_COL32(244, 248, 253, 196);
inline ImU32 C_CARD_HOVER = IM_COL32(255, 255, 255, 224);
inline ImU32 C_BORDER = IM_COL32(77, 102, 133, 42);
inline ImU32 C_TRACK = IM_COL32(62, 80, 104, 38);
inline ImU32 C_KNOB = IM_COL32(255, 255, 255, 255);
inline ImU32 C_GOOD = IM_COL32(89, 228, 178, 255);
inline ImU32 C_CORAL = IM_COL32(255, 118, 151, 255);
inline ImU32 C_AMBER = IM_COL32(255, 190, 102, 255);

// 皮肤相关附加色（悬浮/选中/按钮/网格/扫描线/洗色）
inline ImU32 C_SEL_FILL = IM_COL32(255, 255, 255, 232);
inline ImU32 C_HOVER_FILL = IM_COL32(255, 255, 255, 108);
inline ImU32 C_BTN_FILL = IM_COL32(255, 255, 255, 128);
inline ImU32 C_GRID_LINE = IM_COL32(69, 91, 118, 13);
inline ImU32 C_SCAN_LINE = IM_COL32(255, 255, 255, 7);
inline ImU32 C_TOAST_FILL = IM_COL32(248, 250, 253, 242);
inline ImU32 C_SWATCH_EDGE = IM_COL32(0, 0, 0, 28);
inline ImU32 C_GLASS_TOP = IM_COL32(249, 251, 254, 255);
inline ImU32 C_GLASS_BOTTOM = IM_COL32(234, 239, 246, 255);
inline ImU32 C_INNER_HL = IM_COL32(255, 255, 255, 28);

// 皮肤：0=浅雾（原版玻璃拟态） 1=暗夜全息（霓虹流光）
constexpr int kSkinCount = 2;
extern const char* kSkinCn[kSkinCount];
extern const char* kSkinEn[kSkinCount];

void ApplySkinPalette();
// 当前皮肤下的主题主色/副色（暗夜全息用浅绿，浅雾用主题蓝）
ImU32 ThemeAccent(int index);
ImU32 ThemeAccent2(int index);

// ---------------- 全局状态 ----------------
struct BackgroundTexture {
    ImTextureID id = 0;
    int width = 0;
    int height = 0;
};

extern BackgroundTexture gBackgroundTextures[kBackgroundCount];
extern ImTextureID gLogoTexture;
extern int gLogoWidth;
extern int gLogoHeight;

struct State {
    bool grid = true;
    bool scanlines = true;
    bool motion = true;
    bool rain = true;
    int skin = 1;  // 0=浅雾 1=暗夜全息
    // ---- 动效开关 ----
    bool fxGlow = true;       // 霓虹光晕
    bool fxFlow = true;       // 边框流光
    bool fxScan = true;       // 扫描光带
    bool fxParticles = true;  // 上浮粒子
    bool fxAurora = true;     // 极光底噪
    bool fxGlitch = true;     // 全息入场故障
    bool fxRipple = true;     // 点击涟漪
    bool fx3d = true;         // 3D 立体（整块面板带厚度投影）
    int page = 0;
    int theme = 0;
    int accentChoice = 0;
    int colorProfile = 1;  // 1=真人 0=人机
    float menuSize = 0.92f;
    float fontScale = 1.40f;
    float menuOpacity = 0.62f;
    float atmosphere = 0.68f;
    char toast[96] = {};
    float toastTime = 0.0f;
};

extern State gState;

extern ImFont* gUiFont;
extern ImFont* gDisplayFont;
extern float gScale;
extern float gPanelX;
extern float gPanelY;
extern float gPanelW;
extern float gPanelH;
extern float gBaseW;
extern float gBaseH;
extern bool gPortrait;
extern bool gLaidOut;
extern int gLastScreenW;
extern int gLastScreenH;
extern float gLastMenuSize;
extern float gTime;
extern float gNavPosition;
extern float gPageReveal;
extern float gMenuTransition;
extern ImU32 gAccent;
extern ImU32 gAccent2;
extern bool gMenuInputEnabled;

// ---------------- 基础工具 ----------------
float D(float value);
ImVec2 V(float x, float y);
ImVec2 P(float x, float y);
ImU32 Alpha(ImU32 color, float alpha);
ImU32 MixColor(ImU32 a, ImU32 b, float t);
float SmoothTo(const char* id, float target, float rate);

// ---------------- 文本 ----------------
ImVec2 TextSize(ImFont* font, float sizeDp, const char* text);
void Text(ImDrawList* draw, ImFont* font, float sizeDp, ImVec2 pos, ImU32 color,
          const char* text);
void TextR(ImDrawList* draw, ImFont* font, float sizeDp, float rightDp, float yDp,
           ImU32 color, const char* text);
void TextC(ImDrawList* draw, ImFont* font, float sizeDp, ImVec2 center, ImU32 color,
           const char* text);
void TextCenterY(ImDrawList* draw, ImFont* font, float sizeDp, float xDp, float centerYDp,
                 ImU32 color, const char* text);

// ---------------- 命中 / 绘制块 ----------------
bool ButtonState(const char* id, ImVec2 min, ImVec2 max, bool* hovered, bool* active);
bool Hit(const char* id, ImVec2 min, ImVec2 max);
void RoundedGradient(ImDrawList* draw, ImVec2 min, ImVec2 max, float radius, ImU32 top,
                     ImU32 bottom, ImU32 border = 0, ImU32 hairline = 0);
void Card(ImDrawList* draw, float x, float y, float w, float h, float radius = 16.0f,
          ImU32 top = C_CARD_TOP, ImU32 bottom = C_CARD_BOTTOM);
void SectionTitle(ImDrawList* draw, float x, float y, const char* english, const char* chinese);
void Divider(ImDrawList* draw, float x, float y, float w, float alpha = 0.7f);
void Pill(ImDrawList* draw, float x, float y, float w, float h, ImU32 fill, const char* text,
          ImU32 textColor);

// ---------------- 图片 ----------------
bool HasBackgroundTexture(int index);
void ImageCoverRounded(ImDrawList* draw, int index, ImVec2 min, ImVec2 max, float rounding,
                       ImU32 tint);
void ImageContainRounded(ImDrawList* draw, int index, ImVec2 min, ImVec2 max, float rounding,
                         ImU32 tint, ImU32 backdrop);

// ---------------- 控件 ----------------
bool Toggle(ImDrawList* draw, const char* id, float x, float y, bool value,
            const char* label = nullptr, const char* detail = nullptr);
float Slider(ImDrawList* draw, const char* id, float x, float y, float width, float value,
             float minValue, float maxValue, const char* label, const char* suffix,
             int precision = 0);
void Segment(ImDrawList* draw, const char* id, float x, float y, float width,
             const char* const* items, int count, int* selected);
bool TextButton(ImDrawList* draw, const char* id, float x, float y, float w, float h,
                const char* text, bool emphasized = false);
void ToggleRow(ImDrawList* draw, const char* id, float x, float y, float w, const char* label,
               bool* value, const char* detail = nullptr);
// 网格开关：左侧文字，右侧开关，整行可点
void ToggleCell(ImDrawList* draw, const char* id, float x, float y, float w, const char* label,
                bool* value);
// 颜色行：左侧文字 + 一排预设色块
void ColorRow(ImDrawList* draw, const char* id, float x, float y, float w, const char* label,
              float col[4]);
void LabelRow(ImDrawList* draw, float x, float y, const char* label, const char* value,
              ImU32 valueColor = C_TEXT_SOFT);
void Chip(ImDrawList* draw, float x, float y, const char* text, ImU32 fill, ImU32 textColor);

// ---------------- 框架 ----------------
void DrawBackground(ImDrawList* draw, int screenW, int screenH);
void DrawPanelFrame(ImDrawList* draw);
void DrawSidebar(ImDrawList* draw, float w);
void DrawTopBar(ImDrawList* draw, float x, float w);
void PageHeader(ImDrawList* draw, float x, float y, float w, int page);
void DrawToast(ImDrawList* draw, int screenW, int screenH);
void Draw3DHandle(ImDrawList* draw);
void UpdateLayout();

void ShowToast(const char* text);

// ---------------- 页面 ----------------
void DrawVisualPage(ImDrawList* draw, float x, float y, float w, float h);
void DrawSettingsPage(ImDrawList* draw, float x, float y, float w, float h);
void DrawThemesPage(ImDrawList* draw, float x, float y, float w, float h);

}  // namespace ma
