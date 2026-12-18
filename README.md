# RTOS 地图模拟器（mapAPP）

在 macOS 或 Windows（MSYS2 MinGW64）上运行地图应用 Demo。模拟器使用 SDL 显示界面、FreeRTOS 运行应用任务，并链接随仓提供的地图静态库，无需地图 SDK 源码。

## 快速开始

### 1. 安装平台依赖

macOS：准备 Homebrew 和 Xcode 命令行工具，在仓库根目录执行：

```bash
./scripts/setup_deps.sh
brew install sdl2_image sdl2_ttf
```

Windows：在 **MSYS2 MinGW64** shell 中执行：

```bash
./scripts/setup_deps_windows.sh
```

### 2. 手动准备 FreeRTOS

公开仓库不包含 FreeRTOS 源码，也不会自动下载。从 [FreeRTOS 完整仓库](https://github.com/FreeRTOS/FreeRTOS.git) 获取源码，将 `FreeRTOS/Source/` **内的文件和目录**（含 `include/`、`portable/`）复制到本项目的 `libs/freertos/`。最终应有 `libs/freertos/tasks.c`；缺失时，CMake 会报 `FreeRTOS Kernel not found`，补齐后直接重试即可。

### 3. 填写 AK 和包名，配置资源目录

在 `src/app_config.h` 中，将 `MAPSDK_AK` 和 `MAPSDK_PACKAGE_NAME` 的占位符替换成自己的有效配置。只在本地修改，不要提交实际值。

**资源目录名必须与 `MAPSDK_PACKAGE_NAME` 完全一致。** 如果仓库根目录还没有 `app/`，先在根目录解压资源包：

```bash
tar -xzf simulatorDevice/app.tar.gz
```

将 `app/bd_map/` 下的示例目录 `12345567xxx` 改名为实际包名，保留其中的 `cache/` 及全部资源。例如，若 `MAPSDK_PACKAGE_NAME` 为 `com.example.map`，目录应从 `app/bd_map/12345567xxx/cache/` 改为 `app/bd_map/com.example.map/cache/`。

以后更换包名时，也要同步修改 `app/bd_map/` 下的目录名。不要只改 `build/app/`，启动脚本每次都会用 `app/` 重新生成它。

### 4. 启动 Demo

```bash
./scripts/run_demo.sh -lib
```

`-lib` 在 macOS 使用 `libs/libmapsdk_posix.a`，在 Windows MinGW64 使用 `libs/libmapsdk_posix_windows.a`。需要 Debug 构建时，可以运行 `./scripts/run_demo.sh -lib -debug`。

## 使用 Demo 和查看日志

- 在窗口右侧选择 Demo，点击 **Confirm**。各 Demo 的入口和扩展说明见 [内置 Demo](docs/MAPAPP_DEMO.md)。
- 构建和运行日志会打印到终端，同时保存到 `logs/run_<时间戳>_<模式>.log`。终端按 `Ctrl+C` 可停止运行。

## 常见问题

| 问题 | 排查方法 |
|---|---|
| FreeRTOS Kernel not found | 确认 `libs/freertos/tasks.c` 存在，且 `include/` 和 `portable/` 也已复制。 |
| 找不到静态库或资源包无法解压 | 确认对应平台的 `.a` 和 `simulatorDevice/app.tar.gz` 已完整下载。如果文件只是 Git LFS 指针，先用 Git LFS 拉取实际内容。 |
| 地图鉴权失败 | 核对 `src/app_config.h` 中的 AK、包名及其授权关系，修改后重新构建。 |
| 地图资源找不到 | 确认 `app/bd_map/<实际包名>/cache/` 下有 `CommonTheme.sty`、`simhei.ttf` 和 `mapRes/`，包名与 `MAPSDK_PACKAGE_NAME` 一致，再从仓库根目录运行启动脚本。 |
| Windows HTTPS 请求失败 | 在 MinGW64 环境运行，确认 `build/certs/ca-bundle.crt` 已由启动脚本同步。 |

## 工程目录

- `src/`：模拟器界面、Demo 和平台适配实现。
- `includes/`：随仓提供的地图 SDK 公开 API 头文件。
- `src/adapter/common/`：平台适配契约头文件，供模拟器构建和接入使用。
