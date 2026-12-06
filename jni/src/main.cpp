
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <dirent.h>
#include <pthread.h>
#include <fstream>
#include <string.h>
#include <time.h>
#include <malloc.h>
#include <iostream>
#include <fstream>
#include<iostream>
#include<ctime>
using namespace std;

#include <Draw.h>
#include <limits.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <random>
#include <set>
#include "辅助类.h"
#include <iostream>
#include <cstdlib>
#include <unistd.h>
#include <dirent.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <limits.h>
#include <malloc.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/ptrace.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <csignal>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "图片调用.h"

/*LS防御*/
/*LS防御*/

string zmxx , ylj;

int abs_ScreenX, abs_ScreenY;

int 无后台, 自瞄选项, 漏打;

布局 布局;
绘制 绘制;

#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <sstream>

// 配置文件类
class 配置管理器 {
private:
    std::string 配置文件路径 = "/data/LS启动配置.txt";
    std::map<std::string, std::string> 配置数据;
    
public:
    // 保存配置到文件
    void 保存配置(int 无后台, int 自瞄模式, int 音量控制, int 漏打模式 = 0) {
        std::ofstream 文件(配置文件路径);
        if (!文件.is_open()) {
            printf("\033[1;33m[!] 无法保存配置，但程序可以继续运行\033[0m\n");
            return;
        }
        
        文件 << "无后台=" << 无后台 << "\n";
        文件 << "自瞄模式=" << 自瞄模式 << "\n";
        文件 << "音量控制=" << 音量控制 << "\n";
        文件 << "漏打模式=" << 漏打模式 << "\n";
        
        文件.close();
        printf("\033[1;32m[✓] 配置已自动保存\033[0m\n");
    }
    
    // 从文件读取配置
    bool 读取配置() {
        配置数据.clear();
        std::ifstream 文件(配置文件路径);
        
        if (!文件.is_open()) {
            return false; // 配置文件不存在
        }
        
        std::string 行;
        while (std::getline(文件, 行)) {
            size_t 等号位置 = 行.find('=');
            if (等号位置 != std::string::npos) {
                std::string 键 = 行.substr(0, 等号位置);
                std::string 值 = 行.substr(等号位置 + 1);
                配置数据[键] = 值;
            }
        }
        
        文件.close();
        return !配置数据.empty();
    }
    
    // 获取配置值
    int 获取整数配置(const std::string& 键, int 默认值 = 0) {
        auto 查找结果 = 配置数据.find(键);
        if (查找结果 != 配置数据.end()) {
            try {
                return std::stoi(查找结果->second);
            } catch (...) {
                return 默认值;
            }
        }
        return 默认值;
    }
    
    // 清空配置
    void 清空配置() {
        配置数据.clear();
        remove(配置文件路径.c_str());
    }
};

// 修改后的main函数部分
int main(int argc, char* argv[]) {

    int 防录屏 = 1;      // std::stoi(argv[1]);
    int 自瞄模式 = 0;    // std::stoi(argv[2]);
    int 无后台开关 = 0;  // std::stoi(argv[3]);
    int 漏打模式 = 0;    // std::stoi(argv[4]);
    int 无后台 = 0;

    配置管理器 配置;
    bool 使用上次配置 = false;
        system("clear");




        system("clear");

        布局.初始化程序();
        加载内存图片();
        system("clear");

    // 询问是否使用上次配置
    if (配置.读取配置()) {
        printf("\033[1;33m[♥] 是否使用上次启动配置\n");
        printf("    [1] 是，使用上次配置\n");
        printf("    [2] 否，重新选择配置\n");
        printf("    [+] 请输入选择: \033[0m");
        
        std::string 选择;
        std::cin >> 选择;
        
        if (选择 == "1" || 选择 == "一" || 选择 == "y" || 选择 == "Y") {
            使用上次配置 = true;
            
            // 从配置读取值
            int 上次无后台 = 配置.获取整数配置("无后台", 1);
            int 上次自瞄模式 = 配置.获取整数配置("自瞄模式", 0);
            int 上次音量控制 = 配置.获取整数配置("音量控制", 0);
            
            // 应用配置
            无后台 = 上次无后台;
            自瞄模式 = 上次自瞄模式;
            zmxx = std::to_string(上次自瞄模式 + 1); // 转换为用户输入格式
            ylj = std::to_string(上次音量控制);
            
            printf("\n\033[1;32m[✓] 已应用上次配置：\n");
            printf("    无后台: %s\n", 无后台 == 1 ? "有后台" : "无后台");
            printf("    自瞄模式: ");
            if (自瞄模式 == 0) printf("触摸自瞄\n");
            else if (自瞄模式 == 1) printf("无模块陀螺仪自瞄\n");
            else printf("单透模式\n");
            printf("    音量控制: %s\033[0m\n\n", 上次音量控制 == 1 ? "开启" : "关闭");
        }
    }
    
    // 如果用户不使用上次配置，则进行正常选择流程
    if (!使用上次配置) {
        // 无后台选择
        printf("\033[31;1m");
        std::cout << std::endl << "1.有后台 2.无后台: ";
        std::cin >> 无后台;
        if (无后台 == 1) {
            std::cout << "\033[1;32m[+] 有后台模式已开启\033[0m\n";
        } else {
            pid_t pids = fork();
            if (pids > 0) {
                exit(0);
            }
            std::cout << "\033[1;32m[+] 无后台模式已开启\033[0m\n";
        }
        
        // 自瞄模式：默认触摸自瞄（不再显示选择菜单）
        绘制.自瞄模式 = 0;

        // 音量控制选择
        printf("\033[35;1m");
        printf("\n🎛️ 请选择是否使用音量键控制悬浮窗\n");
        printf("📱 按 音量+ 键为打开悬浮窗\n");
        printf("📱 按 音量- 键为关闭悬浮窗\n\n");
        printf("🔘 [1=开启, 0=不开]: ");
        std::cin >> ylj;
        
        // 自动保存配置
        配置.保存配置(无后台, 绘制.自瞄模式, (ylj == "y" || ylj == "1") ? 1 : 0);
    }
    
    // 执行自瞄初始化
    if (绘制.自瞄模式 == 0) {
        Touch_Init(
            displayInfo.width, 
            displayInfo.height, 
            displayInfo.orientation, 
            false
        );
        绘制.自瞄.预判力度 = 1.55f;
        绘制.自瞄主线程();
        绘制.GetTouch();
        绘制.按钮.自瞄选项 = true;
    } else if (绘制.自瞄模式 == 1) {
        printf("\033[32;1m[✅] 已启用 陀螺仪自瞄\033[0m\n");
        Touch_Init(
            displayInfo.width, 
            displayInfo.height, 
            displayInfo.orientation, 
            true
        );
        绘制.自瞄.预判力度 = 1.55f;
        绘制.陀螺仪自瞄主线程();
        绘制.按钮.自瞄选项 = true;        
    } else if (绘制.自瞄模式 == 2) {
        Touch_Init(
            displayInfo.width, 
            displayInfo.height, 
            displayInfo.orientation, 
            true
        );
    }
    
    // 音量控制
    if (ylj == "y" || ylj == "1") {
        new std::thread(音量);
    }
    
    // 继续执行其他初始化
    绘制.读取配置();
    布局.开启悬浮窗();
    
    return 0;
}
