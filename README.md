# lshpimgui

Android arm64 原生项目，使用 ImGui 与 OpenGL ES 构建界面。项目由
`ndk-build` 构建，并包含所需的预编译静态库与界面资源。

## 目录结构

- `jni/Android.mk`、`jni/Application.mk`：Android NDK 构建配置。
- `jni/src/`：项目 C++ 源码及界面实现。
- `jni/include/`：ImGui、数学库和平台相关头文件。
- `jni/lib/`：项目使用的预编译静态库。
- `tools/`：辅助脚本及 Windows 预览工具。

## 构建

需要支持 `arm64-v8a` 的 Android NDK。

`jni/lib/libembree3.a` 为降低仓库传输体积保存为
`jni/lib/libembree3.a.gz`。首次构建前请在 Windows PowerShell 中恢复：

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\restore_prebuilt_libs.ps1
```

脚本会在解压后校验 SHA-256。恢复完成后执行：

```sh
ndk-build NDK_PROJECT_PATH=. \
  APP_BUILD_SCRIPT=./jni/Android.mk \
  NDK_APPLICATION_MK=./jni/Application.mk
```

Artifact 名称与输出位置由 [`jni/Android.mk`](jni/Android.mk) 中的
`LOCAL_MODULE` 和 NDK 配置决定。

## 获取仓库

其余预编译 `.a` 文件使用 Git LFS 管理。克隆前请先安装 Git LFS：

```sh
git lfs install
git clone https://github.com/ligsaz/lshpimgui-.git
```

## Windows 预览

`tools/preview/build.ps1` 会调用 Visual Studio 与 DirectX 11 编译界面预览。
请根据本机的 Visual Studio 安装路径和版本检查脚本中的 `vs` 变量。
