# CLAUDE.md

## 工程与运行

本仓是 RTOS 地图应用模拟器，支持 macOS 和 Windows（MSYS2 MinGW64）。SDL 主线程处理窗口、输入和渲染，FreeRTOS 任务运行应用逻辑。地图功能由随仓提供的预编译静态库实现，不依赖 SDK 源码。

- 环境准备、AK 和包名配置见 [README](README.md)。`src/app_config.h` 提交时必须保留占位值；实际值仅用于本地运行。
- FreeRTOS 由使用者手动放入 `libs/freertos/`，CMake 找不到 `tasks.c` 时直接报错。
- 从仓库根目录运行 `./scripts/run_demo.sh -lib`；需要调试时追加 `-debug`。终端日志同时写入 `logs/run_<时间戳>_<模式>.log`。
- 启动脚本按平台选择 `.a`，并从 `simulatorDevice/app.tar.gz` 准备 `build/app/` 下的资源。

## 模拟器代码入口

| 路径 | 职责 |
|---|---|
| `src/main.cpp` | SDL 主线程、窗口事件、Demo 列表与渲染 |
| `src/freertos_app.cpp` | FreeRTOS 任务、Demo 派发、回调投递 |
| `src/map_runtime.cpp` | 地图应用生命周期与通用 Demo 入口 |
| `src/demo/`、`src/*_runtime.cpp` | 各 Demo 的面板和运行逻辑 |
| `src/adapter/src/` | 模拟器适配实现，平台入口分别在 `posix/` 和 `windows/` |
| `includes/`、`src/adapter/common/` | 公开 API 头文件与平台适配契约 |
| `src/adapter/simulator/` | 模拟器自有适配头 |

## 修改 Demo 时的约定

- 地图渲染和 SDL 操作应在 SDL 主线程执行；网络回调中需要触发地图或界面更新时，使用 `EnqueueMainThreadMapWork` 投递到主线程。
- `MapCanvasImpl` 使用 SDL 渲染上下文；画布宽高应与地图视图尺寸一致。
- 添加 Demo 时同步更新 `DemoId`、`RunMapDemoById` 和窗口右侧列表。参考 [内置 Demo 说明](docs/MAPAPP_DEMO.md)。
