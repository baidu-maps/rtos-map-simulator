# Changelog

## [Unreleased] - 2026-12-18

### Added

- **路线检索与模拟导航**：新增摩托车路线规划。步行、骑行和摩托车路线均可选择实线或虚线，规划完成后可从路线全览启动模拟导航，支持暂停、继续和切换视图模式。
- **地名地理编码搜索**：输入地名和城市即可查询经纬度，点击搜索结果可将地图定位到对应位置。
- **地图比例尺**：在右侧面板勾选“显示比例尺”即可查看当前地图比例尺。
- **红绿灯与巡航**：新增导航红绿灯倒计时和无路线巡航接口，补齐 macOS 与 Windows 的 WebSocket 适配。使用随仓静态库（`-lib`）构建时，红绿灯和巡航演示未启用。

### Changed

- 更新 macOS 和 Windows（MSYS2 MinGW64）的地图 SDK 静态库、地图样式和图标资源。
- **头文件路径调整**：地图和导航接口分别改用 `view/map_view_api.h` 和 `navi/navi_api.h`，平台适配接口统一放在 `src/adapter/common/`。
- **表冠旋转事件**：`RotateEvent::rotateDegree` 改为 `rotateAngle`，旋转量由角度改为非负弧度，旋转方向仍由 `direction` 指定。
- Demo 列表改用中文名称，默认隐藏地图左上角的状态文字。可通过 `SHOW_DEMO_STATUS_TEXT=1` 重新开启。

### Fixed

- 修正 macOS 预编译库的 BVT 瓦片服务地址，与 Windows 统一使用正式 HTTPS 服务。
- 修复路线瓦片下载、取消和删除操作使用默认地图而非当前地图实例的问题。
- 修复虚线间隙出现杂点，以及切换比例尺显示时文字位置偏移的问题。

### Removed

- 移除独立的 GeoJSON 路线全览、步行路线规划和步行导航预览入口。步行路线规划和导航预览可从“路线检索”进入。

## 2026-08-25

### Added

- **MECP（多要素识别/AOI 提取）能力**：新增 `includes/mecp/rtos_mecp.h`、`rtos_mecp_types.h` C API，新增 `src/mecp_runtime.cpp`、`src/demo/mecp_page.cpp` 演示页面，支持数据下载、本地查询/删除、AOI 识别与提取；CMake 新增 `MAPSDK_ENABLE_MECP` 开关，随 `.a` 库能力自动检测。
- **多地图实例 Demo**：新增 `src/demo/multi_map_page.cpp`，配合新增的 `MapViewApi`（`includes/map_view_api.h`）支持创建/管理多个地图视图句柄（`MapViewHandle`）。
- **图片加载能力重构为可插拔 Provider**：新增 `includes/map/ImageProviderCommonInterface.h` 抽象接口与 `src/image_provider_impl.cpp` 平台实现，`VImage` 通过 `SetImageProvider` 注入，替代原先基于 `IMAGE_TYPE` 宏和函数指针的实现方式。
- **窗口自适应缩放**：右侧面板新增"适配屏幕"按钮，可在默认大小与等比放大（适配当前显示器可用区域）之间切换；SDK 仍按原生分辨率渲染，仅显示层等比缩放（`src/main.cpp`）。
- **导航轨迹录制**：`NaviApi` 新增 `EnableTrackRecording()`，支持导航过程中录制轨迹并在退出后保存为 `navi_track.data`；`WalkingRouteNavi` Demo 相应支持"Start"与"Start+录轨迹"两种模式。
- **导航接口可关联指定地图视图**：`NaviApi::Init(...)` 新增 `MapViewHandle` 参数（默认 `kDefaultMapViewHandle`），用于指定导航结果渲染/查询关联的地图视图（非多实例并发导航）。
- `run_demo.sh` 的 `-lib` 参数支持省略路径，默认自动使用 `libs/libmapsdk_posix.a`（Windows 下为 `libs/libmapsdk_posix_windows.a`）。
- `CMakeLists.txt` 新增 FreeRTOS 内核自动检测：仅从 `libs/freertos/` 加载，缺失时给出克隆/放置提示而非静默失败。
- `.gitignore` 新增忽略 `dist_macos/*`。

### Changed

- **地图接口重命名**：`map_component_api.h`（`MapComponentApi`）移除，改为 `map_view_api.h`（`MapViewApi`），接口以 `MapViewHandle` 显式传参，为多地图实例铺路。
- **命令服务器截图流程**：`HasPendingMapScreenshotCommand` / `CompletePendingMapScreenshotCommand` 重构为 `CapturePendingMapScreenshotCommand` / `CompleteCapturedMapScreenshotCommand`，语义更明确。
- 更新 macOS 与 Windows（MSYS2 MinGW64）SDK 产物（`libs/libmapsdk_posix.a` / `libs/libmapsdk_posix_windows.a`）。
- 项目结构精简：移除内部专属的 `mapsdk-rtos` 源码依赖路径，改为直接链接预编译静态库。
- 文档（README.md、CLAUDE.md、`docs/MAPAPP_DEMO.md`）同步更新，仅保留 macOS 与 Windows MSYS2 MinGW64 两种受支持环境说明。

### Removed

- 移除 `scripts/package_macos.sh`、`includes/MANIFEST.mapsdk_headers.txt` 等内部发布流程专用文件。
- 移除文档中遗留的内部路径与内部专属打包脚本引用。
