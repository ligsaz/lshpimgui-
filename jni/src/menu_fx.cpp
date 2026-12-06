// ============================================================
//  AETHER 动效层实现（NEO 暗夜全息）
//  纯 ImDrawList 绘制，无着色器、无额外贴图，安卓 GLES3 同样适用。
// ============================================================

#include "menu_fx.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <unordered_map>
#include <vector>

namespace ma {
namespace {

constexpr float kPi = 3.14159265358979f;
constexpr float kTau = 6.28318530717959f;

inline float Frac(float v) { return v - std::floor(v); }

// 有符号伪随机：同一 (band, tick) 稳定，跨帧变化
float HashSigned(int a, int b) {
    unsigned int h = static_cast<unsigned int>(a) * 374761393u +
                     static_cast<unsigned int>(b) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return static_cast<float>(h & 0xFFFFu) / 32767.5f - 1.0f;
}

// 0..1 稳定随机
float HashUnit(int i, int salt) {
    unsigned int h = static_cast<unsigned int>(i) * 374761393u +
                     static_cast<unsigned int>(salt) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return static_cast<float>(h & 0xFFFFFFu) / 16777215.0f;
}

struct RippleState {
    float start = 0.0f;
    ImVec2 center = ImVec2(0.0f, 0.0f);
};

std::unordered_map<ImGuiID, RippleState> gRipples;

}  // namespace

bool NeoSkin() { return gState.skin == 1; }

float FxMotion() { return gState.motion ? gTime : 0.0f; }

// ---------------- 圆角矩形周长取样 ----------------
ImVec2 RoundedRectPoint(ImVec2 mn, ImVec2 mx, float radius, float u) {
    const float hw = (mx.x - mn.x) * 0.5f;
    const float hh = (mx.y - mn.y) * 0.5f;
    const float r = std::max(0.0f, std::min(radius, std::min(hw, hh)));
    const float sx = std::max(0.0f, (mx.x - mn.x) - 2.0f * r);
    const float sy = std::max(0.0f, (mx.y - mn.y) - 2.0f * r);
    const float arc = 1.5707963268f * r;
    const float total = 2.0f * (sx + sy) + 4.0f * arc;
    if (total <= 0.001f) return mn;

    float d = std::clamp(u, 0.0f, 0.9999999f) * total;

    if (d < sx) return V(mn.x + r + d, mn.y);
    d -= sx;
    if (d < arc) {
        const float a = -1.5707963268f + (d / arc) * 1.5707963268f;
        return V(mx.x - r + std::cos(a) * r, mn.y + r + std::sin(a) * r);
    }
    d -= arc;
    if (d < sy) return V(mx.x, mn.y + r + d);
    d -= sy;
    if (d < arc) {
        const float a = (d / arc) * 1.5707963268f;
        return V(mx.x - r + std::cos(a) * r, mx.y - r + std::sin(a) * r);
    }
    d -= arc;
    if (d < sx) return V(mx.x - r - d, mx.y);
    d -= sx;
    if (d < arc) {
        const float a = 1.5707963268f + (d / arc) * 1.5707963268f;
        return V(mn.x + r + std::cos(a) * r, mx.y - r + std::sin(a) * r);
    }
    d -= arc;
    if (d < sy) return V(mn.x, mx.y - r - d);
    d -= sy;
    const float a = 3.1415926536f + (d / std::max(0.001f, arc)) * 1.5707963268f;
    return V(mn.x + r + std::cos(a) * r, mn.y + r + std::sin(a) * r);
}

// ---------------- 光晕 ----------------
void FxGlowRect(ImDrawList* draw, ImVec2 mn, ImVec2 mx, float radius, ImU32 color,
                float strength, int layers) {
    if (!gState.fxGlow || strength <= 0.004f) return;
    const int count = std::clamp(layers, 1, 6);
    for (int i = count; i >= 1; --i) {
        const float fi = static_cast<float>(i);
        const float spread = D(0.75f) * fi * fi;
        const float a = strength * 0.16f / fi;
        draw->AddRect(V(mn.x - spread, mn.y - spread), V(mx.x + spread, mx.y + spread),
                      Alpha(color, a), radius + spread, 0, D(1.1f) * fi);
    }
}

// 霓虹描边：整圈渐变（主色→副色）+ 沿周长流动的高光
void FxNeonBorder(ImDrawList* draw, ImVec2 mn, ImVec2 mx, float radius, float strength) {
    if (strength <= 0.004f) return;
    const float time = FxMotion();
    const float breath = gState.motion ? (0.90f + 0.10f * std::sin(gTime * 1.9f)) : 1.0f;
    const bool flowing = gState.fxFlow && gState.motion;

    // 外发光
    FxGlowRect(draw, mn, mx, radius, MixColor(gAccent, gAccent2, 0.45f), 1.7f * strength, 5);

    const int segs = 132;
    for (int i = 0; i < segs; ++i) {
        const float u0 = static_cast<float>(i) / static_cast<float>(segs);
        const float u1 = static_cast<float>(i + 1) / static_cast<float>(segs);

        float head = 0.0f;
        if (flowing) {
            for (int k = 0; k < 2; ++k) {
                const float hx =
                    Frac(u0 - time * (k == 0 ? 0.11f : 0.07f) + static_cast<float>(k) * 0.5f);
                const float dx = std::min(hx, 1.0f - hx);
                head = std::max(head, std::exp(-(dx * dx) / 0.0026f));
            }
        }

        const ImVec2 p0 = RoundedRectPoint(mn, mx, radius, u0);
        const ImVec2 p1 = RoundedRectPoint(mn, mx, radius, u1);
        const ImU32 base = MixColor(gAccent, gAccent2, u0);
        // 整圈渐变底描边（带缓慢呼吸）
        const float rim = (0.58f + 0.14f * std::sin(u0 * kTau * 2.0f + time * 0.9f)) * breath;
        draw->AddLine(p0, p1, Alpha(base, (rim + 0.55f * head) * strength),
                      D(2.0f) + D(1.8f) * head);
        if (head > 0.20f) {
            draw->AddLine(p0, p1, Alpha(IM_COL32_WHITE, head * 0.60f * strength),
                          D(1.0f) + D(2.0f) * head);
            draw->AddLine(p0, p1, Alpha(base, head * 0.26f * strength), D(6.0f) * head);
        }
    }

    // 内侧细高光，压出玻璃厚度
    draw->AddRect(V(mn.x + D(1.2f), mn.y + D(1.2f)), V(mx.x - D(1.2f), mx.y - D(1.2f)),
                  Alpha(MixColor(gAccent2, IM_COL32_WHITE, 0.45f), 0.16f * strength),
                  radius - D(1.2f), 0, D(0.8f));
}
// HUD 四角角标
void FxCornerBrackets(ImDrawList* draw, ImVec2 mn, ImVec2 mx, float length, float strength) {
    if (!NeoSkin() || strength <= 0.004f) return;
    const ImU32 c = Alpha(MixColor(gAccent, gAccent2, 0.35f), 0.78f * strength);
    const ImU32 soft = Alpha(gAccent2, 0.20f * strength);
    const float pad = D(9.0f);
    const float l = D(length);
    const float t = std::max(1.0f, D(1.6f));
    const ImVec2 corners[4] = {
        V(mn.x + pad, mn.y + pad), V(mx.x - pad, mn.y + pad),
        V(mx.x - pad, mx.y - pad), V(mn.x + pad, mx.y - pad),
    };
    const float sx[4] = {1.0f, -1.0f, -1.0f, 1.0f};
    const float sy[4] = {1.0f, 1.0f, -1.0f, -1.0f};
    for (int i = 0; i < 4; ++i) {
        draw->AddLine(corners[i], V(corners[i].x + sx[i] * l, corners[i].y), c, t);
        draw->AddLine(corners[i], V(corners[i].x, corners[i].y + sy[i] * l), c, t);
        draw->AddCircleFilled(V(corners[i].x + sx[i] * (l + D(4.0f)), corners[i].y),
                              D(1.4f), soft, 8);
        draw->AddCircleFilled(V(corners[i].x, corners[i].y + sy[i] * (l + D(4.0f))),
                              D(1.4f), soft, 8);
    }
}

// ---------------- 发光文字 ----------------
void FxTextGlow(ImDrawList* draw, ImFont* font, float sizeDp, ImVec2 pos, ImU32 color,
                ImU32 glowColor, float strength, const char* text) {
    if (text == nullptr) return;
    if (strength > 0.01f && gState.fxGlow) {
        const float r = D(1.8f) * std::max(0.45f, strength);
        for (int i = 0; i < 6; ++i) {
            const float a = kTau * static_cast<float>(i) / 6.0f;
            draw->AddText(font ? font : gUiFont, D(sizeDp * gState.fontScale * 1.34f),
                          V(pos.x + std::cos(a) * r, pos.y + std::sin(a) * r),
                          Alpha(glowColor, 0.17f * strength), text);
        }
    }
    Text(draw, font, sizeDp, pos, color, text);
}

void FxTextGlowR(ImDrawList* draw, ImFont* font, float sizeDp, float rightDp, float yDp,
                 ImU32 color, ImU32 glowColor, float strength, const char* text) {
    if (text == nullptr) return;
    const ImVec2 size = TextSize(font, sizeDp, text);
    FxTextGlow(draw, font, sizeDp, V(P(rightDp, 0).x - size.x, P(0, yDp).y), color, glowColor,
               strength, text);
}

// ---------------- 背景氛围 ----------------
void FxAurora(ImDrawList* draw, ImVec2 mn, ImVec2 mx, float strength) {
    if (!gState.fxAurora || strength <= 0.004f) return;
    const float time = FxMotion();
    const float w = mx.x - mn.x;
    const float h = mx.y - mn.y;
    const float base = std::min(w, h);

    struct Blob {
        float x;
        float y;
        float radius;
        ImU32 color;
    };
    const Blob blobs[3] = {
        {0.24f + 0.14f * std::sin(time * 0.23f), 0.20f + 0.10f * std::cos(time * 0.19f), 0.56f,
         gAccent},
        {0.78f + 0.10f * std::sin(time * 0.17f + 2.2f), 0.72f + 0.11f * std::cos(time * 0.26f),
         0.62f, gAccent2},
        {0.52f + 0.20f * std::sin(time * 0.12f + 4.1f), 0.46f + 0.14f * std::cos(time * 0.15f),
         0.48f, IM_COL32(150, 110, 255, 255)},
    };

    const int rings = 7;
    for (int b = 0; b < 3; ++b) {
        const ImVec2 c = V(mn.x + blobs[b].x * w, mn.y + blobs[b].y * h);
        const float rMax = base * blobs[b].radius;
        for (int k = rings; k >= 1; --k) {
            const float rr = rMax * static_cast<float>(k) / static_cast<float>(rings);
            draw->AddCircleFilled(c, rr, Alpha(blobs[b].color, 0.026f * strength), 40);
        }
    }
}

void FxParticles(ImDrawList* draw, ImVec2 mn, ImVec2 mx, float strength) {
    if (!gState.fxParticles || strength <= 0.004f) return;
    const float time = FxMotion();
    const float w = mx.x - mn.x;
    const float h = mx.y - mn.y;
    constexpr int kCount = 44;
    for (int i = 0; i < kCount; ++i) {
        const float seed = HashUnit(i, 7);
        const float speed = 0.018f + seed * 0.055f;
        const float xN = 0.02f + seed * 0.96f + 0.010f * std::sin(time * 0.8f + seed * 9.0f);
        const float yN = 1.0f - Frac(seed * 3.17f + time * speed);
        const ImVec2 p = V(mn.x + xN * w, mn.y + yN * h);
        const float fade = std::sin(std::clamp(yN, 0.0f, 1.0f) * kPi);
        const ImU32 col = (i % 3 == 0) ? gAccent2 : gAccent;
        const float rad = D(0.8f + seed * 1.3f);
        draw->AddCircleFilled(p, rad * 3.0f, Alpha(col, 0.075f * strength * fade), 12);
        draw->AddCircleFilled(p, rad, Alpha(col, 0.80f * strength * fade), 12);
    }
}

void FxScanBand(ImDrawList* draw, ImVec2 mn, ImVec2 mx, float strength) {
    if (!gState.fxScan || strength <= 0.004f) return;
    const float time = FxMotion();
    const float h = mx.y - mn.y;
    const float band = D(118.0f);
    const float pos = Frac(time * 0.085f) * (h + band * 2.0f) - band;
    const float y0 = mn.y + pos;
    const float y1 = y0 + band * 0.5f;
    const float y2 = y0 + band;
    const ImU32 clearCol = IM_COL32(0, 0, 0, 0);
    const ImU32 midCol = Alpha(gAccent2, 0.085f * strength);
    draw->AddRectFilledMultiColor(V(mn.x, y0), V(mx.x, y1), clearCol, clearCol, midCol, midCol);
    draw->AddRectFilledMultiColor(V(mn.x, y1), V(mx.x, y2), midCol, midCol, clearCol, clearCol);
    draw->AddLine(V(mn.x, y1), V(mx.x, y1), Alpha(IM_COL32_WHITE, 0.14f * strength),
                  std::max(1.0f, D(0.8f)));
}

// 圆角矩形内做垂直淡出：面板顶部压暗用（原来用直角矩形，会把圆角盖成方的）
void FxRoundedFade(ImDrawList* draw, ImVec2 mn, ImVec2 mx, float radius, ImU32 color,
                   float fadeHeight) {
    if (draw == nullptr) return;
    const int start = draw->VtxBuffer.Size;
    draw->AddRectFilled(mn, mx, IM_COL32_WHITE, radius);
    const float h = std::max(1.0f, fadeHeight);
    const int baseAlpha = static_cast<int>((color >> IM_COL32_A_SHIFT) & 0xFFu);
    for (int i = start; i < draw->VtxBuffer.Size; ++i) {
        ImDrawVert& vertex = draw->VtxBuffer[i];
        const float t = std::clamp((vertex.pos.y - mn.y) / h, 0.0f, 1.0f);
        const int alpha = static_cast<int>(static_cast<float>(baseAlpha) * (1.0f - t));
        vertex.col = (color & ~IM_COL32_A_MASK) |
                     (static_cast<ImU32>(alpha) << IM_COL32_A_SHIFT);
    }
}

// 圆角矩形 + 四角双线性渐变（对角光泽）
void FxRoundedQuadGradient(ImDrawList* draw, ImVec2 mn, ImVec2 mx, float radius, ImU32 tl,
                           ImU32 tr, ImU32 br, ImU32 bl) {
    if (draw == nullptr) return;
    const int start = draw->VtxBuffer.Size;
    draw->AddRectFilled(mn, mx, IM_COL32_WHITE, radius);
    const float w = std::max(1.0f, mx.x - mn.x);
    const float h = std::max(1.0f, mx.y - mn.y);
    for (int i = start; i < draw->VtxBuffer.Size; ++i) {
        ImDrawVert& vertex = draw->VtxBuffer[i];
        const float u = std::clamp((vertex.pos.x - mn.x) / w, 0.0f, 1.0f);
        const float t = std::clamp((vertex.pos.y - mn.y) / h, 0.0f, 1.0f);
        const ImU32 col = MixColor(MixColor(tl, tr, u), MixColor(bl, br, u), t);
        const int edgeAlpha = static_cast<int>((vertex.col >> IM_COL32_A_SHIFT) & 0xFFu);
        const int fillAlpha = static_cast<int>((col >> IM_COL32_A_SHIFT) & 0xFFu);
        vertex.col = (col & ~IM_COL32_A_MASK) |
                     (static_cast<ImU32>(edgeAlpha * fillAlpha / 255) << IM_COL32_A_SHIFT);
    }
}

// 面板外圈的暗场，让菜单从游戏画面里“浮”出来（圆角跟着面板走）
void FxScreenVignette(ImDrawList* draw, ImVec2 mn, ImVec2 mx, float radius, float strength) {
    if (strength <= 0.004f) return;
    // 只做贴近面板的两层柔影，避免大范围黑斑
    for (int i = 2; i >= 1; --i) {
        const float fi = static_cast<float>(i);
        const float spread = D(7.0f) * fi;
        draw->AddRect(V(mn.x - spread, mn.y - spread), V(mx.x + spread, mx.y + spread),
                      Alpha(IM_COL32(2, 4, 10, 255), 0.16f * strength / fi), radius + spread,
                      0, D(9.0f) * fi);
    }
}

// ---------------- 交互反馈 ----------------
void FxClickPulse(const char* id) {
    if (id == nullptr || !gState.fxRipple) return;
    RippleState state;
    state.start = gTime;
    state.center = ImGui::GetIO().MousePos;
    gRipples[ImGui::GetID(id)] = state;
}

void FxDrawRipple(ImDrawList* draw, const char* id, float radius, float strength) {
    if (id == nullptr || !gState.fxRipple) return;
    const auto found = gRipples.find(ImGui::GetID(id));
    if (found == gRipples.end()) return;
    const float age = gTime - found->second.start;
    if (age > 0.42f || age < 0.0f) {
        gRipples.erase(found);
        return;
    }
    const float t = age / 0.42f;
    const float r = D(radius) * (0.18f + 0.82f * t);
    const float fade = 1.0f - t;
    draw->AddCircle(found->second.center, r, Alpha(gAccent2, 0.50f * fade * strength), 40,
                    D(2.4f) * fade + D(0.5f));
    draw->AddCircle(found->second.center, r * 0.62f, Alpha(IM_COL32_WHITE, 0.28f * fade * strength),
                    32, D(1.2f) * fade + D(0.4f));
}

// ---------------- 入场 ----------------
void FxApplyReveal(ImDrawList* draw, int startIndex, float reveal) {
    const float t = std::clamp(reveal, 0.0f, 1.0f);
    const float eased = t * t * (3.0f - 2.0f * t);
    const bool glitch = gState.fxGlitch && gState.motion && t < 0.999f;
    const float bandH = std::max(1.0f, D(20.0f));
    const float panelTop = P(0, 0).y;
    const int tick = static_cast<int>(gTime * 26.0f);
    for (int i = startIndex; i < draw->VtxBuffer.Size; ++i) {
        ImDrawVert& vertex = draw->VtxBuffer[i];
        vertex.pos.y += D(12.0f) * (1.0f - eased);
        if (glitch) {
            const int band = static_cast<int>((vertex.pos.y - panelTop) / bandH);
            vertex.pos.x += HashSigned(band, tick) * D(9.0f) * (1.0f - eased);
        }
        const int alpha =
            static_cast<int>(((vertex.col >> IM_COL32_A_SHIFT) & 0xFFu) * eased);
        vertex.col = (vertex.col & ~IM_COL32_A_MASK) |
                     (static_cast<ImU32>(alpha) << IM_COL32_A_SHIFT);
    }
}

// ============================================================
//  3D 立体：把整块菜单当成一张有厚度的板子，顶点级做透视投影
//  后端仍然只是 2D 三角形，不依赖矩阵栈 / 着色器 / FBO
// ============================================================
View3D gView3D;

namespace {

struct Section3D {
    int start = 0;
    int end = 0;
    float depth = 0.0f;
};

std::vector<Section3D> gSections3D;

}  // namespace

void Fx3DBeginFrame() { gSections3D.clear(); }

void Fx3DSectionMark(ImDrawList* draw, int startIndex, float depthDp) {
    if (!gState.fx3d || draw == nullptr) return;
    if (draw->VtxBuffer.Size <= startIndex) return;
    Section3D section;
    section.start = startIndex;
    section.end = draw->VtxBuffer.Size;
    section.depth = depthDp;
    gSections3D.push_back(section);
}

bool Fx3DActive() {
    return gState.fx3d && (std::abs(gView3D.yaw) > 0.0008f || std::abs(gView3D.pitch) > 0.0008f);
}

void Fx3DPageSwing(float direction) {
    if (!gState.fx3d) return;
    gView3D.swing += -0.26f * direction;
    gView3D.swing = std::clamp(gView3D.swing, -0.55f, 0.55f);
}

void Fx3DDragInput(float dx, float dy) {
    gView3D.dragging = true;
    gView3D.userYaw = std::clamp(gView3D.userYaw + dx * D(0.0042f), -kYawLimit, kYawLimit);
    gView3D.userPitch =
        std::clamp(gView3D.userPitch + dy * D(0.0026f), -kPitchLimit, kPitchLimit);
}

// 按下手柄的瞬间：从当前姿态接着转，避免起手第一帧跳角
void Fx3DBeginDrag() {
    gView3D.dragging = true;
    gView3D.userYaw = std::clamp(gView3D.yaw, -kYawLimit, kYawLimit);
    gView3D.userPitch = std::clamp(gView3D.pitch, -kPitchLimit, kPitchLimit);
}

void Fx3DUpdate(float dt) {
    View3D& view = gView3D;
    if (!gState.fx3d) {
        view.yaw = 0.0f;
        view.pitch = 0.0f;
        view.userYaw = 0.0f;
        view.userPitch = 0.0f;
        view.swing = 0.0f;
        view.dragging = false;
        return;
    }

    // 手一松就结束拖拽状态，否则目标角永远停在拖拽角上 —— 这就是原来"松手不回正"的原因
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        view.dragging = false;
    }

    view.swing *= std::exp(-dt * 6.0f);
    if (std::abs(view.swing) < 0.0005f) view.swing = 0.0f;

    // 没有自动旋转：只有拖拽中（或预览器钉住姿态）才保持角度，松手一律回正
    const bool hold = view.dragging || view.poseLock;
    const float baseYaw = hold ? view.userYaw : 0.0f;
    const float basePitch = hold ? view.userPitch : 0.0f;
    const float targetYaw = std::clamp(baseYaw + view.swing, -kYawLimit, kYawLimit);
    const float targetPitch = std::clamp(basePitch, -kPitchLimit, kPitchLimit);

    // 拖拽跟手快、回正稍慢一点，收尾更顺
    const float speed = view.dragging ? 26.0f : (view.poseLock ? 18.0f : 13.0f);
    const float rate = std::min(1.0f, dt * speed);
    view.yaw += (targetYaw - view.yaw) * rate;
    view.pitch += (targetPitch - view.pitch) * rate;
    if (std::abs(view.yaw) < 0.0006f) view.yaw = 0.0f;
    if (std::abs(view.pitch) < 0.0006f) view.pitch = 0.0f;
}

// 屏幕坐标 → 面板坐标（反投影）。斜着的时候让点击落到正确的控件上。
ImVec2 Fx3DUnproject(ImVec2 screenPos) {
    if (!Fx3DActive()) return screenPos;
    const float cx = gPanelX + gPanelW * 0.5f;
    const float cy = gPanelY + gPanelH * 0.5f;
    const float focal = std::max(D(240.0f), gPanelW * 1.10f);
    const float cosY = std::cos(gView3D.yaw);
    const float sinY = std::sin(gView3D.yaw);
    const float cosP = std::cos(gView3D.pitch);
    const float sinP = std::sin(gView3D.pitch);
    if (std::abs(cosY) < 0.05f || std::abs(cosP) < 0.05f) return screenPos;

    const float sx = screenPos.x - cx;
    const float sy = screenPos.y - cy;
    float x = sx;
    float y = sy;
    for (int i = 0; i < 8; ++i) {
        const float z1 = -x * sinY;
        const float z2 = y * sinP + z1 * cosP;
        const float k = focal / std::max(D(60.0f), focal - z2);
        const float invK = 1.0f / std::max(0.05f, k);
        const float x1 = sx * invK;
        const float y1 = sy * invK;
        x = x1 / cosY;
        y = (y1 + z1 * sinP) / cosP;
    }
    return V(cx + x, cy + y);
}

void Fx3DApply(ImDrawList* draw, int vertexStart, int cmdStart) {
    if (draw == nullptr || !Fx3DActive()) return;
    if (gSections3D.empty()) return;

    const float cx = gPanelX + gPanelW * 0.5f;
    const float cy = gPanelY + gPanelH * 0.5f;
    const float focal = std::max(D(240.0f), gPanelW * 1.10f);
    const float yaw = gView3D.yaw;
    const float pitch = gView3D.pitch;
    const float cosY = std::cos(yaw);
    const float sinY = std::sin(yaw);
    const float cosP = std::cos(pitch);
    const float sinP = std::sin(pitch);

    float minX = FLT_MAX;
    float minY = FLT_MAX;
    float maxX = -FLT_MAX;
    float maxY = -FLT_MAX;

    for (size_t s = 0; s < gSections3D.size(); ++s) {
        const Section3D& section = gSections3D[s];
        const float zLayer = D(section.depth);
        const int from = std::max(section.start, vertexStart);
        const int to = std::min(section.end, draw->VtxBuffer.Size);
        for (int i = from; i < to; ++i) {
            ImDrawVert& vertex = draw->VtxBuffer[i];
            const float x = vertex.pos.x - cx;
            const float y = vertex.pos.y - cy;
            // 绕 Y（左右转）
            const float x1 = x * cosY + zLayer * sinY;
            const float z1 = zLayer * cosY - x * sinY;
            // 绕 X（上下压）
            const float y1 = y * cosP - z1 * sinP;
            const float z2 = y * sinP + z1 * cosP;
            // 归一化透视：静止姿态（yaw=pitch=0）时 k 恒等于 1，不动手时完全不影响布局
            const float k = (focal - zLayer) / std::max(D(60.0f), focal - z2);
            vertex.pos.x = cx + x1 * k;
            vertex.pos.y = cy + y1 * k;
            // 纵深明暗：转远的一侧变暗
            const float rel = (z2 - zLayer) / focal;
            const float shade = std::clamp(1.0f + rel * 1.35f, 0.62f, 1.16f);
            if (shade < 0.995f || shade > 1.005f) {
                const ImU32 col = vertex.col;
                const ImU32 alpha = (col >> IM_COL32_A_SHIFT) & 0xFFu;
                int r = static_cast<int>((col >> IM_COL32_R_SHIFT) & 0xFFu);
                int g = static_cast<int>((col >> IM_COL32_G_SHIFT) & 0xFFu);
                int b = static_cast<int>((col >> IM_COL32_B_SHIFT) & 0xFFu);
                r = std::min(255, static_cast<int>(r * shade));
                g = std::min(255, static_cast<int>(g * shade));
                b = std::min(255, static_cast<int>(b * shade));
                vertex.col = (alpha << IM_COL32_A_SHIFT) |
                             (static_cast<ImU32>(b) << IM_COL32_B_SHIFT) |
                             (static_cast<ImU32>(g) << IM_COL32_G_SHIFT) |
                             (static_cast<ImU32>(r) << IM_COL32_R_SHIFT);
            }
            minX = std::min(minX, vertex.pos.x);
            minY = std::min(minY, vertex.pos.y);
            maxX = std::max(maxX, vertex.pos.x);
            maxY = std::max(maxY, vertex.pos.y);
        }
    }

    if (minX > maxX) return;

    // 顶点已挪出原来的矩形裁剪区，把菜单相关绘制指令的裁剪框放宽到旋转后的包围盒
    // 注意：不能靠 VtxOffset 过滤——部分后端不启用 RendererHasVtxOffset，该字段恒为 0
    const float pad = D(6.0f);
    const int lastCmd = std::min(cmdStart, draw->CmdBuffer.Size);
    for (int i = 0; i < draw->CmdBuffer.Size; ++i) {
        if (i < lastCmd) continue;
        ImDrawCmd& cmd = draw->CmdBuffer[i];
        const ImVec4 cur = cmd.ClipRect;
        cmd.ClipRect = ImVec4(std::min(cur.x, minX - pad), std::min(cur.y, minY - pad),
                              std::max(cur.z, maxX + pad), std::max(cur.w, maxY + pad));
    }
}

// 板子厚度：沿面板的圆角轮廓向外扫出一圈半透明侧壁（圆角跟着走，不再是直角拼块）
void Fx3DExtrude(ImDrawList* draw, ImVec2 mn, ImVec2 mx, float radius) {
    if (!gState.fx3d || draw == nullptr) return;
    const float yaw = gView3D.yaw;
    const float strength = std::clamp(std::abs(yaw) / 0.22f, 0.16f, 1.0f);
    const float thick = D(13.0f) * strength;
    const float drop = D(6.0f) * strength;
    const float dir = yaw <= 0.0f ? 1.0f : -1.0f;  // 靠近观察者的一侧
    const ImVec2 off(dir * thick, drop);

    // 半透明玻璃侧壁（跟随当前皮肤的主色调）
    const ImU32 side = Alpha(gAccent2, 0.22f);
    const ImU32 edgeOuter = Alpha(gAccent2, 0.72f);
    const ImU32 edgeInner = Alpha(gAccent, 0.28f);

    const int segs = 128;
    for (int i = 0; i < segs; ++i) {
        const float u0 = static_cast<float>(i) / static_cast<float>(segs);
        const float u1 = static_cast<float>(i + 1) / static_cast<float>(segs);
        const ImVec2 a = RoundedRectPoint(mn, mx, radius, u0);
        const ImVec2 b = RoundedRectPoint(mn, mx, radius, u1);
        // 顺时针遍历轮廓，外法线 = (dy, -dx)；只画朝向观察者的一侧
        const float nx = b.y - a.y;
        const float ny = -(b.x - a.x);
        if (nx * off.x + ny * off.y <= 0.0f) continue;
        const ImVec2 ao(a.x + off.x, a.y + off.y);
        const ImVec2 bo(b.x + off.x, b.y + off.y);
        draw->AddQuadFilled(a, b, bo, ao, side);
        draw->AddLine(ao, bo, edgeOuter, std::max(1.0f, D(1.4f)));
        draw->AddLine(a, b, edgeInner, std::max(1.0f, D(1.0f)));
    }
}
}  // namespace ma
