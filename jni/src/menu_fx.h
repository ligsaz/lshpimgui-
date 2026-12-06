#pragma once

// ============================================================
//  AETHER 动效层（NEO）
//  霓虹光晕 / 边框流光 / 极光底噪 / 上浮粒子 / 扫描光带 /
//  全息入场故障 / 点击涟漪 / HUD 角标
//  所有效果都受 gState.skin 与 gState.fx* 开关约束，
//  关闭 gState.motion 时整体静止（省电、低帧率设备友好）。
// ============================================================

#include "menu_aether_internal.h"

namespace ma {

// ---- 皮肤判定 ----
bool NeoSkin();
float FxMotion();  // 有动效时返回 gTime，否则 0

// ---- 形状 ----
// 圆角矩形周长上的取样点，u ∈ [0,1] 顺时针一圈
ImVec2 RoundedRectPoint(ImVec2 min, ImVec2 max, float radius, float u);

// ---- 光晕 / 描边 ----
void FxGlowRect(ImDrawList* draw, ImVec2 min, ImVec2 max, float radius, ImU32 color,
                float strength, int layers);
void FxNeonBorder(ImDrawList* draw, ImVec2 min, ImVec2 max, float radius, float strength);
void FxCornerBrackets(ImDrawList* draw, ImVec2 min, ImVec2 max, float length, float strength);
void FxTextGlow(ImDrawList* draw, ImFont* font, float sizeDp, ImVec2 pos, ImU32 color,
                ImU32 glowColor, float strength, const char* text);
void FxTextGlowR(ImDrawList* draw, ImFont* font, float sizeDp, float rightDp, float yDp,
                 ImU32 color, ImU32 glowColor, float strength, const char* text);

// ---- 背景氛围 ----
void FxAurora(ImDrawList* draw, ImVec2 min, ImVec2 max, float strength);
void FxParticles(ImDrawList* draw, ImVec2 min, ImVec2 max, float strength);
void FxScanBand(ImDrawList* draw, ImVec2 min, ImVec2 max, float strength);
void FxScreenVignette(ImDrawList* draw, ImVec2 min, ImVec2 max, float radius, float strength);
// 圆角矩形内的渐变（按圆角裁剪），避免直角把面板的圆角盖成方的
void FxRoundedFade(ImDrawList* draw, ImVec2 min, ImVec2 max, float radius, ImU32 color,
                   float fadeHeight);
void FxRoundedQuadGradient(ImDrawList* draw, ImVec2 min, ImVec2 max, float radius, ImU32 tl,
                           ImU32 tr, ImU32 br, ImU32 bl);

// ---- 交互反馈 ----
void FxClickPulse(const char* id);
void FxDrawRipple(ImDrawList* draw, const char* id, float radius, float strength);

// ---- 3D 立体（顶点级透视投影，纯 2D 后端也能转） ----
struct View3D {
    float yaw = 0.0f;       // 当前偏航（弧度）
    float pitch = 0.0f;     // 当前俯仰
    float userYaw = 0.0f;   // 拖拽产生的手动角度
    float userPitch = 0.0f;
    float swing = 0.0f;     // 翻页冲量
    bool dragging = false;  // 手柄正在被拖动
    bool poseLock = false;  // 仅预览器/截图用：钉住姿态
};
extern View3D gView3D;

constexpr float kYawLimit = 0.85f;    // ≈ ±48.7°
constexpr float kPitchLimit = 0.28f;  // ≈ ±16°

void Fx3DBeginFrame();
void Fx3DSectionMark(ImDrawList* draw, int startIndex, float depthDp);
void Fx3DApply(ImDrawList* draw, int vertexStart, int cmdStart);
void Fx3DUpdate(float dt);
void Fx3DPageSwing(float direction);
bool Fx3DActive();
void Fx3DDragInput(float dx, float dy);
void Fx3DBeginDrag();
void Fx3DExtrude(ImDrawList* draw, ImVec2 min, ImVec2 max, float radius);
// 屏幕坐标反投影回面板坐标：斜着的时候点击也不会错位
ImVec2 Fx3DUnproject(ImVec2 screenPos);

// ---- 入场 ----
// 对 [startIndex, 当前顶点数) 的顶点做：透明度渐入 + 上浮 + 全息故障切片位移
void FxApplyReveal(ImDrawList* draw, int startIndex, float reveal);

}  // namespace ma
