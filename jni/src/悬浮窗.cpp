
#include "imgui.h"
#include "图片调用.h"
#include "辅助类.h"
#include "menu_aether.h"

#include <linux/input.h>
#include <atomic>
#include <chrono>
#include <dirent.h>
#include <thread>

extern 绘制 绘制;

bool 悬浮窗 = true;
bool 数据已连接 = false;
int 数据() {
    DIR *dir = opendir("/dev/input/");
    if (!dir) {
        perror("无法打开/dev/input/目录");
        return -1;
    }

    struct dirent *ptr = NULL;
    int count = 0;

    while ((ptr = readdir(dir)) != NULL) {
        if (strstr(ptr->d_name, "event")) {
            count++;
        }
    }

    closedir(dir);
    return count ? count : -1;
}

int 音量() {
    int EventCount = 数据();
    if (EventCount < 0) {
        fprintf(stderr, "未找到输入设备\n");
        return -1;
    }

    int *fdArray = (int *)malloc(EventCount * sizeof(int));
    if (!fdArray) {
        perror("内存分配失败");
        return -1;
    }

    for (int i = 0; i < EventCount; i++) {
        fdArray[i] = -1;
    }

    for (int i = 0; i < EventCount; i++) {
        char temp[128];
        snprintf(temp, sizeof(temp), "/dev/input/event%d", i);
        fdArray[i] = open(temp, O_RDWR | O_NONBLOCK);
        if (fdArray[i] < 0) {
            perror("无法打开输入设备");
            continue;
        }
    }

    struct input_event ev;
    while (1) {
        for (int i = 0; i < EventCount; i++) {
            if (fdArray[i] < 0) continue;

            memset(&ev, 0, sizeof(ev));
            ssize_t bytes = read(fdArray[i], &ev, sizeof(ev));

            if (bytes < 0) {
                if (errno != EAGAIN) {
                    perror("读取输入事件失败");
                    close(fdArray[i]);
                    fdArray[i] = -1;
                }
                continue;
            }

            if (bytes == sizeof(ev) && ev.type == EV_KEY) {
                if (ev.code == KEY_VOLUMEUP && ev.value == 1) {
                    悬浮窗 = true;
                } else if (ev.code == KEY_VOLUMEDOWN && ev.value == 1) {
                    悬浮窗 = false;
                }
            }
        }
        usleep(5000);
    }

    for (int i = 0; i < EventCount; i++) {
        if (fdArray[i] >= 0) {
            close(fdArray[i]);
        }
    }
    free(fdArray);
    return 0;
}

// ------------------------------------------------------------
// LS侧钩子：供 AETHER 菜单调用
// ------------------------------------------------------------
bool BiziMenu_IsConnected() { return 数据已连接; }

void BiziMenu_Connect() {
    if (数据已连接) {
        return;
    }
    绘制.初始化绘制("com.tencent.tmgp.pubgmhd", abs_ScreenX, abs_ScreenY);
    绘制.按钮.绘制 = true;
    数据已连接 = true;
}

void BiziMenu_SaveAll() { 绘制.保存配置(); }

void BiziMenu_ReloadAll() { 绘制.读取配置(); }

void BiziMenu_Exit() {
    MenuAether_SaveConfig();
    绘制.保存配置();
    exit(1);
}

// ------------------------------------------------------------
// 每帧绘制：ESP / 快捷自瞄按钮 / AETHER 菜单
// ------------------------------------------------------------
void 布局::绘制悬浮窗() {
    drawBegin();

    if (绘制.按钮.绘制) {
        绘制.运行绘制();
    }

    // 快捷自瞄悬浮按钮（保留原有交互）
    if (绘制.自瞄.自瞄控件) {
        static bool 按下 = false;
        static bool 已按下 = false;
        static bool 激活 = false;

        ImGui::SetNextWindowPos(ImVec2(60, 120), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize({200, 200});
        if (ImGui::Begin("自瞄控件", nullptr,
                         ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoTitleBar |
                             ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar)) {
            auto Pos = ImGui::GetWindowPos();

            bool mouseDown = ImGui::IsMouseDown(ImGuiMouseButton_Left);
            bool windowHovered = ImGui::IsWindowHovered();

            if (mouseDown && !按下 && windowHovered &&
                ImGui::IsMouseHoveringRect(Pos, {Pos.x + 100, Pos.y + 100})) {
                按下 = true;
                已按下 = true;
            } else if (!mouseDown && 按下 && 已按下) {
                激活 = !激活;
                按下 = false;
                已按下 = false;
            }

            if (激活) {
                绘制.自瞄.初始化 = true;
                ImGui::GetWindowDrawList()->AddImage(手持图片[4].textureId,
                                                     {Pos.x + 20, Pos.y + 20},
                                                     {Pos.x + 120, Pos.y + 120});
            } else {
                绘制.自瞄.初始化 = false;
                ImGui::GetWindowDrawList()->AddImage(手持图片[3].textureId,
                                                     {Pos.x + 20, Pos.y + 20},
                                                     {Pos.x + 120, Pos.y + 120});
            }
        }
        ImGui::End();
    }

    // AETHER 菜单主体
    MenuAether_Render(&悬浮窗);

    drawEnd();
}

void 布局::开启悬浮窗() {
    timer WindowDrawing;
    WindowDrawing.SetFps(60);
    WindowDrawing.AotuFPS_init();
    WindowDrawing.setAffinity();
    while (true) {
        绘制悬浮窗();
        WindowDrawing.SetFps(绘制.按钮.当前帧率);
        WindowDrawing.AotuFPS();
        std::this_thread::sleep_for(1ms);
    }
}
