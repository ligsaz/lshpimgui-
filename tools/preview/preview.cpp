// AETHER 菜单 Windows 预览器：DX11 离屏渲染，输出 BMP 用于视觉检查。
// 仅用于开发期布局验证，不参与 Android 构建。

#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "preview_stub.h"
#include "Font.h"
#include "menu_backgrounds.h"
#include "stb_image.h"

extern 绘制 绘制;

#include "menu_aether.cpp"
#include "menu_pages.cpp"

#include "imgui_impl_dx11.h"

extern int native_window_screen_x;
extern int native_window_screen_y;
extern bool 悬浮窗;

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

// ---------------- LS钩子桩 ----------------
bool BiziMenu_IsConnected() { return true; }
void BiziMenu_Connect() {}
void BiziMenu_SaveAll() {}
void BiziMenu_ReloadAll() {}
void BiziMenu_Exit() {}

namespace {

ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_context = nullptr;
ID3D11Texture2D* g_target = nullptr;
ID3D11RenderTargetView* g_rtv = nullptr;
ID3D11Texture2D* g_readback = nullptr;
ID3D11ShaderResourceView* g_bgViews[3] = {};
int g_bgWidth[3] = {};
int g_bgHeight[3] = {};
ID3D11ShaderResourceView* g_logoView = nullptr;
int g_logoWidth = 0;
int g_logoHeight = 0;

bool CreateDevice() {
    D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1};
    D3D_FEATURE_LEVEL obtained = D3D_FEATURE_LEVEL_11_0;
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2,
                                   D3D11_SDK_VERSION, &g_device, &obtained, &g_context);
    if (FAILED(hr)) {
        hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, 2,
                               D3D11_SDK_VERSION, &g_device, &obtained, &g_context);
    }
    if (FAILED(hr)) return false;

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = native_window_screen_x;
    desc.Height = native_window_screen_y;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_RENDER_TARGET;
    if (FAILED(g_device->CreateTexture2D(&desc, nullptr, &g_target))) return false;
    if (FAILED(g_device->CreateRenderTargetView(g_target, nullptr, &g_rtv))) return false;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    return SUCCEEDED(g_device->CreateTexture2D(&desc, nullptr, &g_readback));
}

ID3D11ShaderResourceView* CreateSrv(const unsigned char* data, int size, int* outW, int* outH) {
    int w = 0;
    int h = 0;
    int c = 0;
    stbi_uc* pixels = stbi_load_from_memory(data, size, &w, &h, &c, 4);
    if (!pixels) return nullptr;

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = static_cast<UINT>(w);
    desc.Height = static_cast<UINT>(h);
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sub = {};
    sub.pSysMem = pixels;
    sub.SysMemPitch = static_cast<UINT>(w * 4);
    ID3D11Texture2D* texture = nullptr;
    ID3D11ShaderResourceView* view = nullptr;
    if (SUCCEEDED(g_device->CreateTexture2D(&desc, &sub, &texture))) {
        g_device->CreateShaderResourceView(texture, nullptr, &view);
        texture->Release();
    }
    stbi_image_free(pixels);
    if (view) {
        *outW = w;
        *outH = h;
    }
    return view;
}

#pragma pack(push, 1)
struct BmpHeader {
    uint16_t signature;
    uint32_t fileSize;
    uint16_t reserved1;
    uint16_t reserved2;
    uint32_t dataOffset;
    uint32_t headerSize;
    int32_t width;
    int32_t height;
    uint16_t planes;
    uint16_t bpp;
    uint32_t compression;
    uint32_t imageSize;
    int32_t xppm;
    int32_t yppm;
    uint32_t colors;
    uint32_t importantColors;
};
#pragma pack(pop)

bool SaveBmp(const char* path) {
    g_context->CopyResource(g_readback, g_target);
    D3D11_MAPPED_SUBRESOURCE mapped = {};
    if (FAILED(g_context->Map(g_readback, 0, D3D11_MAP_READ, 0, &mapped))) return false;
    const int width = native_window_screen_x;
    const int height = native_window_screen_y;
    const int padded = (width * 3 + 3) & ~3;
    BmpHeader header = {};
    header.signature = 0x4D42;
    header.fileSize = sizeof(BmpHeader) + padded * height;
    header.dataOffset = sizeof(BmpHeader);
    header.headerSize = 40;
    header.width = width;
    header.height = height;
    header.planes = 1;
    header.bpp = 24;
    header.imageSize = padded * height;
    FILE* file = nullptr;
    fopen_s(&file, path, "wb");
    if (!file) {
        g_context->Unmap(g_readback, 0);
        return false;
    }
    std::fwrite(&header, sizeof(header), 1, file);
    std::vector<uint8_t> row(padded);
    for (int y = height - 1; y >= 0; --y) {
        const auto* source =
            static_cast<const uint8_t*>(mapped.pData) + y * mapped.RowPitch;
        for (int x = 0; x < width; ++x) {
            row[x * 3 + 0] = source[x * 4 + 2];
            row[x * 3 + 1] = source[x * 4 + 1];
            row[x * 3 + 2] = source[x * 4 + 0];
        }
        std::fwrite(row.data(), padded, 1, file);
    }
    std::fclose(file);
    g_context->Unmap(g_readback, 0);
    return true;
}

void RenderPage(int page, const char* path, bool tilted = true) {
    ma::gState.page = page;
    ma::gMenuTransition = 1.0f;
    ma::gPageReveal = 1.0f;
    ma::gNavPosition = static_cast<float>(page);
    ma::gWasVisible = true;
    ma::gAccent = ma::kThemes[ma::gState.accentChoice].accent;
    ma::gAccent2 = ma::kThemes[ma::gState.accentChoice].accent2;
    // 让预览直接呈现“闲置展示姿态”（3D 立体）
    ma::gTime = tilted ? 8.567f : 0.0f;
    ma::gView3D.poseLock = tilted;
    ma::gView3D.userYaw = tilted ? -0.245f : 0.0f;
    ma::gView3D.userPitch = tilted ? 0.052f : 0.0f;
    ma::gView3D.yaw = tilted ? -0.245f : 0.0f;
    ma::gView3D.pitch = tilted ? 0.052f : 0.0f;

    for (int i = 0; i < 24; ++i) {
        ImGui_ImplDX11_NewFrame();
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize =
            ImVec2(static_cast<float>(native_window_screen_x),
                   static_cast<float>(native_window_screen_y));
        io.DeltaTime = 1.0f / 60.0f;
        ImGui::NewFrame();
        bool visible = true;
        MenuAether_Render(&visible);
        ImGui::Render();
    }
    // 收敛后再钉一次姿态，避免暖机帧把角度带走
    ma::gView3D.poseLock = tilted;
    ma::gView3D.userYaw = tilted ? -0.245f : 0.0f;
    ma::gView3D.userPitch = tilted ? 0.052f : 0.0f;
    ma::gView3D.yaw = tilted ? -0.245f : 0.0f;
    ma::gView3D.pitch = tilted ? 0.052f : 0.0f;

    D3D11_VIEWPORT viewport = {0.0f, 0.0f, static_cast<float>(native_window_screen_x),
                               static_cast<float>(native_window_screen_y), 0.0f, 1.0f};
    g_context->RSSetViewports(1, &viewport);
    g_context->OMSetRenderTargets(1, &g_rtv, nullptr);
    const float clear[4] = {0.035f, 0.045f, 0.065f, 1.0f};
    g_context->ClearRenderTargetView(g_rtv, clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    SaveBmp(path);
    std::printf("rendered %s  yaw=%.3f pitch=%.3f fx3d=%d poseLock=%d\n", path,
                ma::gView3D.yaw, ma::gView3D.pitch, (int)ma::gState.fx3d,
                (int)ma::gView3D.poseLock);
}

void RenderAnimFrames(const char* prefix, int frames) {
    ma::gView3D.poseLock = true;
    ma::gView3D.userYaw = -0.24f;
    ma::gView3D.userPitch = 0.05f;
    ma::gView3D.yaw = -0.24f;
    ma::gView3D.pitch = 0.05f;
    ma::gState.page = 0;
    ma::gMenuTransition = 1.0f;
    ma::gPageReveal = 1.0f;
    ma::gNavPosition = 0.0f;
    ma::gWasVisible = true;
    ma::gAccent = ma::kThemes[ma::gState.accentChoice].accent;
    ma::gAccent2 = ma::kThemes[ma::gState.accentChoice].accent2;

    D3D11_VIEWPORT viewport = {0.0f, 0.0f, static_cast<float>(native_window_screen_x),
                               static_cast<float>(native_window_screen_y), 0.0f, 1.0f};
    const float clear[4] = {0.035f, 0.045f, 0.065f, 1.0f};
    for (int f = 0; f < frames; ++f) {
        if (f == 36) {
            ma::gState.page = 1;
            ma::gPageReveal = 0.0f;
        }
        if (f == 60) {
            ma::gState.page = 2;
            ma::gPageReveal = 0.0f;
        }
        ImGui_ImplDX11_NewFrame();
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2(static_cast<float>(native_window_screen_x),
                                static_cast<float>(native_window_screen_y));
        io.DeltaTime = 1.0f / 30.0f;
        ImGui::NewFrame();
        bool visible = true;
        MenuAether_Render(&visible);
        ImGui::Render();

        g_context->RSSetViewports(1, &viewport);
        g_context->OMSetRenderTargets(1, &g_rtv, nullptr);
        g_context->ClearRenderTargetView(g_rtv, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        char path[512];
        std::snprintf(path, sizeof(path), "%s-%03d.bmp", prefix, f);
        SaveBmp(path);
    }
    std::printf("anim frames: %d\n", frames);
}

}  // namespace

int main(int argc, char** argv) {
    const std::string prefix = argc > 1 ? argv[1] : "out/menu";
    const bool animMode = prefix == "anim";
    if (animMode) {
        native_window_screen_x = 1200;
        native_window_screen_y = 540;
    }
    if (argc > 3) {
        native_window_screen_x = std::atoi(argv[2]);
        native_window_screen_y = std::atoi(argv[3]);
    }
    if (!CreateDevice()) return 2;

    MenuAether_LoadConfig();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(static_cast<float>(native_window_screen_x),
                            static_cast<float>(native_window_screen_y));

    ImFontGlyphRangesBuilder builder;
    builder.AddRanges(io.Fonts->GetGlyphRangesDefault());
    builder.AddText(MenuAether_GlyphText());
    ImVector<ImWchar> ranges;
    builder.BuildRanges(&ranges);

    const float scale = MenuAether_UiScale(native_window_screen_x, native_window_screen_y);
    ImFontConfig config;
    config.OversampleH = 2;
    config.OversampleV = 2;
    config.PixelSnapH = true;
    ImFont* uiFont = io.Fonts->AddFontFromMemoryTTF((void*)OPPOSans_H, OPPOSans_H_size,
                                                    30.0f * scale, &config, ranges.Data);
    ImFont* displayFont = io.Fonts->AddFontFromMemoryTTF((void*)OPPOSans_H, OPPOSans_H_size,
                                                         52.0f * scale, &config, ranges.Data);
    MenuAether_SetFonts(uiFont, displayFont);
    io.FontDefault = uiFont;

    g_bgViews[0] = CreateSrv(menu_backgrounds::kBackground1,
                             (int)menu_backgrounds::kBackground1Size, &g_bgWidth[0],
                             &g_bgHeight[0]);
    g_bgViews[1] = CreateSrv(menu_backgrounds::kBackground2,
                             (int)menu_backgrounds::kBackground2Size, &g_bgWidth[1],
                             &g_bgHeight[1]);
    g_bgViews[2] = CreateSrv(menu_backgrounds::kBackground3,
                             (int)menu_backgrounds::kBackground3Size, &g_bgWidth[2],
                             &g_bgHeight[2]);
    for (int i = 0; i < 3; ++i) {
        MenuAether_SetBackgroundTexture(i, reinterpret_cast<ImTextureID>(g_bgViews[i]),
                                        g_bgWidth[i], g_bgHeight[i]);
    }
    g_logoView = CreateSrv(menu_backgrounds::kLogo, (int)menu_backgrounds::kLogoSize,
                           &g_logoWidth, &g_logoHeight);
    MenuAether_SetLogoTexture(reinterpret_cast<ImTextureID>(g_logoView), g_logoWidth,
                              g_logoHeight);

    // 预览用状态
    绘制.按钮.方框 = true;
    绘制.按钮.血量 = true;
    绘制.按钮.距离 = true;
    绘制.按钮.名字 = true;
    绘制.按钮.骨骼 = true;
    绘制.按钮.射线 = true;
    绘制.按钮.手持 = true;
    绘制.按钮.人数 = true;
    绘制.按钮.雷达 = true;

    if (!ImGui_ImplDX11_Init(g_device, g_context)) return 3;

    RenderPage(0, (prefix + "-01-visual.bmp").c_str());
    RenderPage(1, (prefix + "-02-settings.bmp").c_str());
    RenderPage(2, (prefix + "-03-theme.bmp").c_str());

    // 浅雾皮肤对照图
    ma::gState.skin = 0;
    RenderPage(0, (prefix + "-light-01-visual.bmp").c_str(), false);
    RenderPage(2, (prefix + "-light-03-theme.bmp").c_str(), false);
    ma::gState.skin = 1;

    if (animMode) {
        RenderAnimFrames("out/anim", 90);
    }

    std::printf("done\n");
    return 0;
}
