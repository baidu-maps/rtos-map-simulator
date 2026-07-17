# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

FreeRTOS + mapsdk + QuickJS 地图应用模拟器壳工程，支持 macOS 和 Windows（MSYS2 MinGW64）。SDL 主循环运行在主线程，FreeRTOS 任务跑应用逻辑，`libs/` 下预编译静态库完成地图渲染。

## Build & Run

```bash
# macOS — 首次初始化依赖
./scripts/setup_deps.sh

# 构建并运行（使用 libs/libmapsdk_posix.a，Release）
./scripts/run_demo.sh -lib

# Debug 模式
./scripts/run_demo.sh -lib -debug

# tmux 三窗格工作台
./scripts/tmux_demo.sh
```

Windows（MSYS2 MinGW64）：

```bash
# 首次初始化依赖
./scripts/setup_deps_windows.sh

# 使用 libs/libmapsdk_posix_windows.a（-lib 在 Windows 下自动指向此文件）
./scripts/run_demo.sh -lib
```

## Architecture

```
SDL 主线程 (main.cpp)
  └── EnqueueMainThreadMapWork → 串行执行地图/网络回调
FreeRTOS 任务 (freertos_app.cpp)
  └── 地图渲染事件派发 → map_runtime.cpp (MapComponentApi 封装)
        └── map_canvas_impl.cpp (Canvas → SDL 绘制)
mapsdk_network_stub.cpp → libcurl，回调投递回主线程
```

**平台适配层**（CMake `if(WIN32)` 分支）：
- macOS：`src/adapter_impl/posix/`
- Windows（MSYS2 MinGW64）：`src/adapter_impl/windows/`

**FreeRTOS**：源码内嵌在 `libs/freertos/`（从 FreeRTOS 完整仓库 `FreeRTOS/Source/` 提取）。CMake 只查 `libs/freertos/tasks.c`，找不到直接报错提示。

**预编译静态库**：
- macOS：`libs/libmapsdk_posix.a`
- Windows MinGW：`libs/libmapsdk_posix_windows.a`（`-lib` 参数在 Windows 下自动指向此文件）

**Demo 扩展**：`src/demo/` 下各页面，通过右侧列表 → Confirm 触发。模拟器内置 Demo 见 `docs/MAPAPP_DEMO.md`。

**Headless API Test**：`src/api_test.cpp` + `src/api_test/*.h` 批量覆盖 SDK 接口，不启动 SDL/FreeRTOS UI。它提供轻量版 `EnqueueMainThreadMapWork`，让 `mapsdk_network_stub.cpp` 的回调在当前线程同步执行；测试入口先鉴权，再顺序跑离线、搜索、路线、地理编码、公交、GuideBook、WalkPlan、Navi/MergedInit 等用例。

**Command Control**：非 Windows 构建会编译 `src/command/map_command_server.cpp` 进 `mapapp_demo`，并生成 `mapapp_command` 客户端。模拟器启动后监听 Unix domain socket `/tmp/mapapp_demo_control.sock`，`scripts/control_demo.sh` 可发送地图、Demo、导航、离线包、路线瓦片、逆地理、POI 搜索等控制命令；用 `scripts/control_demo.sh help` 查看完整清单。命令通过 `SDL_USEREVENT` 投递到 SDL 主线程执行；截图只截取左上地图视角区域，默认写到 `logs/sdl_canvas_<timestamp>.bmp`。

**tmux Demo Workspace**：`scripts/tmux_demo.sh` 创建 `mapapp_demo` session，左侧 50% pane 自动执行 `scripts/run_demo.sh -lib -debug`，右上 25% pane 保持空终端，右下 25% pane 执行 `scripts/control_demo_repl.sh` 并作为默认焦点。在右下输入 `ping` 会自动转成 `scripts/control_demo.sh ping`；输入 `exit` 或 `quit-repl` 退出该输入循环。

tmux 常用命令：
```bash
./scripts/tmux_demo.sh              # 启动/进入本项目 tmux 工作台
tmux attach -t mapapp_demo          # 重新进入后台 session
tmux ls                             # 查看所有 session
tmux kill-session -t mapapp_demo    # 关闭本项目 session
tmux kill-server                    # 关闭所有 tmux session
```

tmux 常用快捷键：
```text
Ctrl-b 方向键   切换 pane
Ctrl-b o        切到下一个 pane
Ctrl-b q        显示 pane 编号（本项目工作台保持 3 秒）
Ctrl-b z        当前 pane 全屏/恢复
Ctrl-b x        关闭当前 pane
Ctrl-b d        detach，离开 tmux 但保持程序后台运行
Ctrl-b k        关闭整个 mapapp_demo session
```

## Key Constraints

- **AK 与包名配置**：`src/app_config.h` 中的 `MAPSDK_AK` / `MAPSDK_PACKAGE_NAME` 宏，可通过编译选项 `-DMAPSDK_AK="..."` 覆盖，不要直接硬编码在源码中。
- **线程模型**：`RequestRender` 必须在固定线程调用（mapAPP 中为 SDL 主线程）；SDK 不做内部线程调度，由应用层保证。网络回调必须通过 `EnqueueMainThreadMapWork` 在主线程串行执行，不能直接跨线程调用 SDK 接口。`status_` 等跨线程共享状态必须加锁，统一通过 `SetStatus()` 写入。
- **Canvas 适配**：`MapCanvasImpl` 继承 `CanvasContextCommonInterface`，`setCanvas` 注入平台渲染上下文，`setCanvasSize` 注入画布尺寸（SDK 通过 `mapApi.SetSize` 通知内部，不回调到 Canvas 层）。`canvas_width_`/`canvas_height_` 用于 `fillRect` 背景判断，须与 `mapApi.SetSize` 保持一致。
- Windows MSYS2 MinGW 需 exe 旁 `certs/ca-bundle.crt`（run_demo.sh 自动同步）；MSVC TLS 走 Schannel 无需证书文件。
- Debug/Release 构建时 SDK 与模拟器必须一致，否则 MSVC 出 LNK2038。
- `ENABLE_MAPSDK=OFF` / `ENABLE_QUICKJS=OFF` 为 CMake 默认值；run_demo.sh 构建时会显式开启。
- `BUILD_API_TEST=ON` 会强依赖 mapsdk host 静态库和 re2；缺少 SDK 库时配置阶段直接失败。
- `mapapp_command` / command server 目前仅 `NOT WIN32` 编译。不要在 Windows 文档或脚本中假设该控制通道可用。
- 导航自动化状态来自 `MapRuntime::WalkingRouteNaviState`，`navi wait-progress` 轮询 `progress_ratio`，适合端到端脚本等待导航推进。
