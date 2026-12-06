// ============================================================
//  AETHER 菜单页面（LS 版）
//  视觉 / 设置 / 主题
//  所有开关直接绑定 绘制.按钮 / 绘制.Colorset
// ============================================================

#include "menu_aether_internal.h"
#include "menu_aether.h"
#include "menu_fx.h"

#ifdef MENU_PREVIEW
#include "preview_stub.h"
#else
#include "辅助类.h"
#endif

#include <algorithm>
#include <cstdio>

#ifndef MENU_PREVIEW
extern 绘制 绘制;
#endif

namespace ma {
namespace {

// ---------------- 小工具 ----------------
void PageTitle(ImDrawList* draw, float x, float y, const char* cn, const char* en) {
    Text(draw, gDisplayFont, 15.0f, P(x, y), C_TEXT, cn);
    const ImVec2 titleSize = TextSize(gDisplayFont, 15.0f, cn);
    Text(draw, gUiFont, 6.6f, V(P(x, y).x + titleSize.x + D(9), P(0, y + 8).y),
         Alpha(gAccent, 0.72f), en);
}

void SaveAll() { 绘制.保存配置(); }

bool CellSave(ImDrawList* draw, const char* id, float x, float y, float w, const char* label,
              bool* value) {
    const bool before = *value;
    ToggleCell(draw, id, x, y, w, label, value);
    if (before != *value) SaveAll();
    return before != *value;
}

bool RowSave(ImDrawList* draw, const char* id, float x, float y, float w, const char* label,
             bool* value, const char* detail = nullptr) {
    const bool before = *value;
    ToggleRow(draw, id, x, y, w, label, value, detail);
    if (before != *value) SaveAll();
    return before != *value;
}

bool SliderSave(ImDrawList* draw, const char* id, float x, float y, float w, float* value,
                float mn, float mx, const char* label, const char* suffix, int precision) {
    const float before = *value;
    *value = Slider(draw, id, x, y, w, *value, mn, mx, label, suffix, precision);
    if (before != *value) SaveAll();
    return before != *value;
}

void IntSliderSave(ImDrawList* draw, const char* id, float x, float y, float w, int* value,
                   float mn, float mx, const char* label, const char* suffix) {
    const float before = static_cast<float>(*value);
    const float now = Slider(draw, id, x, y, w, before, mn, mx, label, suffix, 0);
    if (now != before) {
        *value = static_cast<int>(now + 0.5f);
        SaveAll();
    }
}

// 左文字 + 右开关的紧凑行（雷达小项）
void ToggleLabel(ImDrawList* draw, const char* id, float x, float y, const char* label,
                 bool* value) {
    const bool before = *value;
    const ImVec2 labelSize = TextSize(gUiFont, 8.0f, label);
    TextCenterY(draw, gUiFont, 8.0f, x, y + 11, C_TEXT_SOFT, label);
    *value = Toggle(draw, id, x + labelSize.x / std::max(0.001f, gScale) + 8.0f, y, *value);
    if (before != *value) SaveAll();
}

void ColorSave(ImDrawList* draw, const char* id, float x, float y, float w, const char* label,
               float col[4]) {
    float before[4] = {col[0], col[1], col[2], col[3]};
    ColorRow(draw, id, x, y, w, label, col);
    if (before[0] != col[0] || before[1] != col[1] || before[2] != col[2]) SaveAll();
}

void StatusRow(ImDrawList* draw, float x, float y, float w, const char* label,
               const char* value, ImU32 valueColor) {
    Text(draw, gUiFont, 8.6f, P(x, y), C_MUTED, label);
    const ImVec2 size = TextSize(gUiFont, 8.6f, value);
    Text(draw, gUiFont, 8.6f, V(P(x + w, 0).x - size.x, P(0, y).y), valueColor, value);
}

}  // namespace

// ============================================================
//  视觉
// ============================================================
void DrawVisualPage(ImDrawList* draw, float x, float y, float w, float h) {
    (void)w;
    (void)h;
    // ---- 绘制元素 ----
    Card(draw, x, y, 300, 532);
    PageTitle(draw, x + 14, y + 14, "绘制元素", "ESP ELEMENTS");

    struct VisualToggle {
        const char* name;
        bool* value;
    };
    VisualToggle toggles[] = {
        {"绘制总开关", &绘制.按钮.绘制},
        {"绘制人数", &绘制.按钮.人数},
        {"方框", &绘制.按钮.方框},
        {"血量", &绘制.按钮.血量},
        {"距离", &绘制.按钮.距离},
        {"名字", &绘制.按钮.名字},
        {"骨骼", &绘制.按钮.骨骼},
        {"射线", &绘制.按钮.射线},
        {"手持", &绘制.按钮.手持},
        {"车辆", &绘制.按钮.车辆},
        {"载具油量", &绘制.按钮.载具油量},
        {"手雷预警", &绘制.按钮.手雷预警},
        {"背敌预警", &绘制.按钮.背敌预警},
        {"盒子", &绘制.按钮.盒子},
        {"自救救援", &绘制.按钮.自救救人},
        {"忽略人机", &绘制.按钮.忽略人机},
        {"头甲包", &绘制.按钮.头甲包显示},
    };
    for (int i = 0; i < IM_ARRAYSIZE(toggles); ++i) {
        const int col = i % 2;
        const int row = i / 2;
        char id[48];
        std::snprintf(id, sizeof(id), "##vis_t%d", i);
        CellSave(draw, id, x + 14 + col * 142, y + 64 + row * 32, 134, toggles[i].name,
                 toggles[i].value);
    }

    SliderSave(draw, "##bone_range", x + 14, y + 400, 272, &绘制.骨骼距离限制, 0.0f, 300.0f,
               "骨骼距离", "m", 0);

    // ---- 雷达 ----
    Card(draw, x + 312, y, 262, 532);
    PageTitle(draw, x + 328, y + 14, "地图雷达", "RADAR");
    RowSave(draw, "##radar_on", x + 328, y + 62, 230, "雷达开关", &绘制.按钮.雷达);
    ToggleLabel(draw, "##radar_dot", x + 328, y + 98, "圆点", &绘制.按钮.显示敌人圆点);
    ToggleLabel(draw, "##radar_dist", x + 410, y + 98, "距离", &绘制.按钮.显示距离);
    ToggleLabel(draw, "##radar_dir", x + 492, y + 98, "视角", &绘制.按钮.显示敌人视角朝向);

    SliderSave(draw, "##radar_x", x + 328, y + 150, 230, &绘制.按钮.雷达X, 0.0f, 3000.0f,
               "雷达 X", "", 0);
    SliderSave(draw, "##radar_y", x + 328, y + 196, 230, &绘制.按钮.雷达Y, 0.0f, 2120.0f,
               "雷达 Y", "", 0);
    SliderSave(draw, "##radar_scale", x + 328, y + 242, 230, &绘制.按钮.雷达大小, 0.3f, 3.0f,
               "雷达大小", "x", 1);
    SliderSave(draw, "##radar_dot_size", x + 328, y + 288, 230, &绘制.按钮.圆点大小, 1.0f,
               10.0f, "圆点大小", "px", 1);
    SliderSave(draw, "##radar_range", x + 328, y + 334, 230, &绘制.按钮.雷达视距, 50.0f,
               300.0f, "雷达视距", "m", 0);

    Divider(draw, x + 328, y + 362, 230, 0.6f);
    SliderSave(draw, "##box_thick", x + 328, y + 406, 230, &绘制.按钮.方框粗细, 0.1f, 5.0f,
               "方框粗细", "", 1);
    SliderSave(draw, "##ray_thick", x + 328, y + 452, 230, &绘制.按钮.射线粗细, 0.1f, 5.0f,
               "射线粗细", "", 1);
    SliderSave(draw, "##bone_thick", x + 328, y + 498, 230, &绘制.按钮.骨骼粗细, 0.1f, 5.0f,
               "骨骼粗细", "", 1);

    // ---- 颜色 ----
    Card(draw, x + 586, y, 264, 532);
    PageTitle(draw, x + 602, y + 14, "配色", "COLOR SET");
    static const char* profiles[] = {"人机", "真人"};
    Text(draw, gUiFont, 8.0f, P(x + 602, y + 56), C_TEXT_SOFT, "配置对象");
    Segment(draw, "##color_profile", x + 602, y + 72, 232, profiles, 2, &gState.colorProfile);

    int idx = gState.colorProfile == 0 ? 0 : 1;
    ColorSave(draw, "##col_box", x + 602, y + 120, 232, "方框", 绘制.Colorset[idx].方框颜色);
    ColorSave(draw, "##col_ray", x + 602, y + 150, 232, "射线", 绘制.Colorset[idx].射线颜色);
    ColorSave(draw, "##col_bone", x + 602, y + 180, 232, "骨骼", 绘制.Colorset[idx].骨骼颜色);
    ColorSave(draw, "##col_hp", x + 602, y + 210, 232, "血量", 绘制.Colorset[idx].血量颜色);
    ColorSave(draw, "##col_dist", x + 602, y + 240, 232, "距离", 绘制.Colorset[idx].距离颜色);
    ColorSave(draw, "##col_name", x + 602, y + 270, 232, "名称", 绘制.Colorset[idx].名称颜色);
    ColorSave(draw, "##col_loot", x + 602, y + 300, 232, "物资", 绘制.物资颜色);

    Divider(draw, x + 602, y + 330, 232, 0.6f);
    Text(draw, gUiFont, 8.0f, P(x + 602, y + 344), C_TEXT_SOFT, "手持绘图");
    static const char* handStyles[] = {"武器文字", "武器图片"};
    Segment(draw, "##hand_style", x + 602, y + 360, 232, handStyles, 2, &绘制.按钮.手持绘图);
    Text(draw, gUiFont, 7.2f, P(x + 602, y + 404), C_MUTED,
         "点击色块立即生效并写入配置。");
    Text(draw, gUiFont, 7.2f, P(x + 602, y + 424), C_MUTED,
         "真人 / 人机使用两套独立颜色。");
    Text(draw, gUiFont, 7.2f, P(x + 602, y + 444), C_MUTED,
         "雷达位置与大小支持拖动滑杆。");
}

// ============================================================
//  设置
// ============================================================
void DrawSettingsPage(ImDrawList* draw, float x, float y, float w, float h) {
    (void)h;
    // 外观参数统一收在「主题」页，这里只留操作与状态
    Card(draw, x, y, w, 300);
    PageTitle(draw, x + 18, y + 14, "操作", "ACTIONS");

    if (TextButton(draw, "##save_cfg", x + 18, y + 56, 180, 38, "保存全部配置", true)) {
        const bool ok = MenuAether_SaveConfig();
        BiziMenu_SaveAll();
        ShowToast(ok ? "配置已保存" : "菜单配置写入失败");
    }
    if (TextButton(draw, "##reload_cfg", x + 210, y + 56, 180, 38, "读取配置")) {
        MenuAether_LoadConfig();
        BiziMenu_ReloadAll();
        ShowToast("已重新载入配置");
    }
    if (TextButton(draw, "##link", x + 18, y + 104, w - 36, 38, "连接数据通道",
                   !BiziMenu_IsConnected())) {
        BiziMenu_Connect();
        ShowToast(BiziMenu_IsConnected() ? "数据通道已连接" : "连接失败，请检查 root 与驱动");
    }

    Divider(draw, x + 18, y + 152, w - 36, 0.6f);
    const bool connected = BiziMenu_IsConnected();
    StatusRow(draw, x + 18, y + 166, w - 36, "驱动状态", connected ? "已连接" : "待连接",
              connected ? C_GOOD : C_AMBER);
    char world[32];
    std::snprintf(world, sizeof(world), "%d", 绘制.世界数量);
    StatusRow(draw, x + 18, y + 194, w - 36, "世界对象", world, C_TEXT_SOFT);
    char fpsText[32];
    std::snprintf(fpsText, sizeof(fpsText), "%u FPS", 绘制.按钮.当前帧率);
    StatusRow(draw, x + 18, y + 222, w - 36, "菜单帧率", fpsText, C_TEXT_SOFT);

    Divider(draw, x + 18, y + 252, w - 36, 0.6f);
    if (TextButton(draw, "##exit", x + 18, y + 266, w - 36, 38, "退出程序")) {
        MenuAether_SaveConfig();
        BiziMenu_SaveAll();
        BiziMenu_Exit();
    }

    // ---- 关于 ----
    Card(draw, x, y + 312, w, 220);
    PageTitle(draw, x + 18, y + 312 + 14, "关于", "ABOUT / NOTICE");
    Text(draw, gUiFont, 8.6f, P(x + 18, y + 312 + 56), C_TEXT,
         "AETHER UI 2.2  ·  LS");
    Text(draw, gUiFont, 7.6f, P(x + 18, y + 312 + 82), C_MUTED,
         "渲染：OpenGL ES 3.0 / ImGui 1.90.1 / SurfaceFlinger 独立图层");
    Text(draw, gUiFont, 7.6f, P(x + 18, y + 312 + 108), C_MUTED,
         "快捷键：音量+ 打开菜单 / 音量- 隐藏菜单 / 顶部标题栏可拖动窗口");
    Text(draw, gUiFont, 7.6f, P(x + 18, y + 312 + 134), C_MUTED,
         "外观、皮肤与动效统一在「主题」页；3D 旋转手柄在左侧侧栏。");
    Text(draw, gUiFont, 7.6f, P(x + 18, y + 312 + 160), C_MUTED,
         "菜单配置：/data/LSAETHER菜单.conf");
    Text(draw, gUiFont, 7.2f, P(x + 18, y + 312 + 186), Alpha(C_MUTED, 0.8f),
         "本程序仅供逆向学习研究，请在 24 小时内删除；使用即表示同意原项目免责声明。");
}

// ============================================================
//  主题
// ============================================================
static float RainHash(uint32_t value) {
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    value *= 0x846ca68bu;
    value ^= value >> 16;
    return static_cast<float>(value & 0x00ffffffu) / 16777215.0f;
}

static void DrawThemeRain(ImDrawList* draw, float x, float y, float w, float h) {
    if (!gState.rain) return;
    constexpr int kDropCount = 150;
    constexpr float kTravel = 1.22f;
    const float time = gTime;
    for (int i = 0; i < kDropCount; ++i) {
        const float seed = RainHash(static_cast<uint32_t>(i * 2654435761u + 97u));
        const float speed =
            0.55f + RainHash(static_cast<uint32_t>(i * 2246822519u + 13u)) * 0.72f;
        const float phase = RainHash(static_cast<uint32_t>(i * 3266489917u + 719u));
        const float xNorm = 0.015f + seed * 0.97f;
        const float wrapped = std::fmod(phase + time * speed, kTravel);
        const float yNorm = wrapped - 0.16f;
        const float length = 11.0f + seed * 23.0f;
        const float slant = 1.4f + seed * 2.2f;
        const int alpha = 38 + static_cast<int>(seed * 72.0f);
        draw->AddLine(P(x + xNorm * w, y + yNorm * h),
                      P(x + xNorm * w - slant, y + yNorm * h + length),
                      IM_COL32(221, 238, 255, alpha), D(0.75f + seed * 0.55f));
    }
}

void DrawThemesPage(ImDrawList* draw, float x, float y, float w, float h) {
    DrawThemeRain(draw, x, y, w, h);
    const float gap = 14;
    const int columns = 3;
    const float cardW = (w - gap * (columns - 1)) / columns;
    const float cardH = 170.0f;
    for (int i = 0; i < kBackgroundCount; ++i) {
        const float cx = x + i * (cardW + gap);
        const float cy = y;
        const ImVec2 min = P(cx, cy);
        const ImVec2 max = P(cx + cardW, cy + cardH);
        if (i == gState.theme && NeoSkin()) {
            FxGlowRect(draw, min, max, D(15), ThemeAccent(i), 0.85f, 3);
        }
        if (HasBackgroundTexture(i)) {
            ImageCoverRounded(draw, i, min, max, D(15), IM_COL32_WHITE);
            RoundedGradient(draw, min, max, D(15), IM_COL32(4, 8, 16, 20),
                            IM_COL32(10, 16, 25, 190));
        } else {
            RoundedGradient(draw, min, max, D(15), kThemes[i].previewTop,
                            kThemes[i].previewBottom);
        }
        draw->AddRect(min, max, i == gState.theme ? ThemeAccent(i) : Alpha(C_BORDER, 0.9f),
                      D(15), 0, D(i == gState.theme ? 1.5f : 0.8f));
        draw->AddCircleFilled(P(cx + cardW - 30, cy + 27), D(18),
                              Alpha(ThemeAccent(i), 0.15f), 28);
        draw->AddCircle(P(cx + cardW - 30, cy + 27), D(13), ThemeAccent(i), 24, D(1.2f));
        Text(draw, gDisplayFont, 17.0f, P(cx + 15, cy + cardH - 62), IM_COL32_WHITE,
             kThemes[i].nameCn);
        Text(draw, gUiFont, 6.8f, P(cx + 15, cy + cardH - 26),
             IM_COL32(230, 245, 255, 255), kThemes[i].nameEn);
        if (i == gState.theme) {
            Pill(draw, cx + cardW - 62, cy + cardH - 34, 46, 22, Alpha(ThemeAccent(i), 0.88f),
                 "使用中", IM_COL32_WHITE);
        }
        char id[48];
        std::snprintf(id, sizeof(id), "##theme_%d", i);
        if (Hit(id, min, max)) {
            gState.theme = i;
            gState.accentChoice = i;
            std::snprintf(gState.toast, sizeof(gState.toast), "已切换到%s主题",
                          kThemes[i].nameCn);
            gState.toastTime = 2.0f;
        }
    }

    const float settingsY = y + cardH + gap + 5;
    const float settingsH = std::max(150.0f, h - (settingsY - y));
    const float leftW = 402.0f;
    const float gapX = 14.0f;
    const float rightX = x + leftW + gapX;
    const float rightW = w - leftW - gapX;

    // ---------------- 左：外观参数 ----------------
    Card(draw, x, settingsY, leftW, settingsH);
    PageTitle(draw, x + 18, settingsY + 16, "外观参数", "APPEARANCE");
    Text(draw, gUiFont, 8.8f, P(x + 18, settingsY + 66), C_TEXT_SOFT, "强调色");
    for (int i = 0; i < kBackgroundCount; ++i) {
        const ImVec2 center = P(x + 132 + i * 46, settingsY + 74);
        if (NeoSkin()) {
            draw->AddCircleFilled(center, D(16.0f), Alpha(ThemeAccent(i), 0.18f), 26);
        }
        draw->AddCircleFilled(center, D(11), ThemeAccent(i), 24);
        if (gState.accentChoice == i) {
            draw->AddCircle(center, D(15.5f), C_TEXT, 24, D(1.3f));
        }
        char id[40];
        std::snprintf(id, sizeof(id), "##accent_%d", i);
        if (Hit(id, V(center.x - D(16), center.y - D(16)),
                V(center.x + D(16), center.y + D(16)))) {
            gState.accentChoice = i;
            FxClickPulse(id);
        }
    }
    TextR(draw, gUiFont, 8.4f, x + leftW - 74, settingsY + 60, C_TEXT_SOFT, "下雨特效");
    gState.rain = Toggle(draw, "theme_rain", x + leftW - 61, settingsY + 54, gState.rain);
    Divider(draw, x + 18, settingsY + 112, leftW - 36, 0.65f);
    Text(draw, gUiFont, 8.2f, P(x + 18, settingsY + 128), C_TEXT_SOFT, "当前背景");
    TextR(draw, gUiFont, 8.2f, x + leftW - 18, settingsY + 128, gAccent,
          kThemes[gState.theme].nameCn);
    Text(draw, gUiFont, 7.6f, P(x + 18, settingsY + 152), C_MUTED,
         "背景始终清晰显示 · 不做高斯模糊");

    Divider(draw, x + 18, settingsY + 176, leftW - 36, 0.65f);
    gState.menuSize = Slider(draw, "##theme_size", x + 18, settingsY + 210, leftW - 36,
                             gState.menuSize, 0.58f, 1.0f, "菜单大小", "%%");
    gState.fontScale = Slider(draw, "##theme_font", x + 18, settingsY + 254, leftW - 36,
                              gState.fontScale, 0.88f, 1.45f, "字体大小", "%%");
    gState.menuOpacity = Slider(draw, "##theme_opacity", x + 18, settingsY + 298, leftW - 36,
                                gState.menuOpacity, 0.35f, 1.0f, "菜单透明度", "%%");
    Text(draw, gUiFont, 7.0f, P(x + 18, settingsY + 322), C_MUTED,
         "写入 /data/LSAETHER菜单.conf");

    // ---------------- 右：界面风格 + 动效开关 ----------------
    Card(draw, rightX, settingsY, rightW, settingsH);
    PageTitle(draw, rightX + 18, settingsY + 16, "界面风格", "SKIN / EFFECTS");
    const int skinBefore = gState.skin;
    Segment(draw, "##skin_seg", rightX + 18, settingsY + 46, rightW - 36, kSkinCn, kSkinCount,
            &gState.skin);
    if (skinBefore != gState.skin) {
        MenuAether_SaveConfig();
        ShowToast(gState.skin == 1 ? "已切换到暗夜全息" : "已切换到浅雾");
    }
    Text(draw, gUiFont, 7.4f, P(rightX + 18, settingsY + 86), C_MUTED,
         gState.skin == 1 ? "霓虹描边 + 流光高光 + 极光粒子，夜间开黑更透。"
                          : "浅色毛玻璃，画面更亮，更接近原版 AETHER。");
    Divider(draw, rightX + 18, settingsY + 112, rightW - 36, 0.65f);
    // 只留 3D 立体一个开关：其余动效默认开启（配置里可关，界面不再暴露）
    const bool fxBefore = gState.fx3d;
    ToggleCell(draw, "##fx_3d", rightX + 20, settingsY + 132, 180, "3D 立体", &gState.fx3d);
    if (fxBefore != gState.fx3d) {
        MenuAether_SaveConfig();
        ShowToast(gState.fx3d ? "3D 立体已开启" : "3D 立体已关闭");
    }
    TextR(draw, gUiFont, 7.6f, rightX + rightW - 20, settingsY + 140, C_MUTED,
         gState.fx3d ? "拖动左侧手柄旋转" : "已切换为纯平面");

    Text(draw, gUiFont, 7.2f, P(rightX + 18, settingsY + 176), C_MUTED,
         "霓虹光晕 / 边框流光 / 扫描光带 / 上浮粒子 / 极光 / 涟漪");
    Text(draw, gUiFont, 7.2f, P(rightX + 18, settingsY + 194), C_MUTED,
         "默认全部开启；如需关闭，改配置文件里的 fx_* 字段。");

    Divider(draw, rightX + 18, settingsY + 216, rightW - 36, 0.65f);
    float fps = static_cast<float>(绘制.按钮.当前帧率);
    const float newFps = Slider(draw, "##menu_fps", rightX + 18, settingsY + 250, rightW - 36,
                                fps, 10.0f, 240.0f, "菜单帧率", "FPS", 0);
    if (newFps != fps) {
        绘制.按钮.当前帧率 = static_cast<unsigned int>(newFps + 0.5f);
        SaveAll();
    }
    Text(draw, gUiFont, 7.0f, P(rightX + 18, settingsY + 292), C_MUTED,
         "帧率越高越顺滑，耗电也越高。");
}

}  // namespace ma
