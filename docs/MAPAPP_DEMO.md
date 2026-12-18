# mapAPP 内置 Demo 说明（模拟器 / 应用侧）

本文档仅描述 **rtos-mac-simulator（mapAPP）** 如何触发、组织内置 Demo，以及本工程特有的线程/路径/排障约定。

**环境准备与运行** → [README.md](../README.md)

---

## 如何在模拟器里触发

1. 启动 `mapapp_demo`，右侧列表选择 Demo。
2. 点击 **Confirm** → `RunMapDemoById(demo_id)`（`src/freertos_app.cpp`）。
3. 地图类走 `MapRuntime::RunDemo`；离线/搜索/逆地理等先 `EnterDemo()` 再渲染左侧面板（`src/demo/*_page.cpp`）。

`MapRuntime::DemoId` 见 `src/map_runtime.h`。

---

## 调度关系

```
main (SDL Confirm)
  └─ RunMapDemoById(demo_id)     [freertos_app.cpp]
       ├─ MapRuntime::RunDemo     地图 / 路线 / Marker
       ├─ OfflineRuntime::EnterDemo
       ├─ RouteSearchRuntime::EnterDemo / PoiSearchRuntime::EnterDemo
       ├─ RouteTileRuntime::EnterDemo
       └─ ReverseGeocodeRuntime::EnterDemo
```

---

## 扩展新 Demo（mapAPP 侧）

| 步骤 | 说明 |
|------|------|
| 1 | 参考本仓 `includes/` 的公开接口和现有 Demo，确认回调线程 |
| 2 | 地图类逻辑放 `map_runtime.cpp`；独立面板仿 `*_runtime.cpp` + `src/demo/*_page.cpp` |
| 3 | 同步注册 `DemoId`、`RunMapDemoById`、`main` 右侧列表 |
| 4 | 网络或搜索回调需要更新地图时，使用 `EnqueueMainThreadMapWork` |
| 5 | 需干净地图用 `EnsureMapReinitialized()`；**启动默认底图**勿对刚 Init 的实例再重入销毁 |
| 6 | 资源：Windows（含 MSYS）为 `<exe>/app/bd_map/`；mac 为 `src/v_config.h` 的 `ROOT_DIR` |

---

## 内置 Demo 与源码入口

| Demo | mapAPP 入口 | 逻辑文件 | UI 面板 | 备注 |
|------|-------------|----------|---------|------|
| DefaultMap | `RunDemoDefaultMap` | `map_runtime.cpp` | `default_map_page.cpp` | 启动后默认执行一次；勿重复 `EnsureMapReinitialized` |
| DrawMarker | `RunDemoDrawMarker` | `map_runtime.cpp` | `draw_marker_page.cpp` | 图标 `getResPath() + "location.png"` |
| 步行导航路书（WalkingGuidebookNavi） | `RunDemoWalkingRouteNavi` | `map_runtime.cpp` | `walking_route_plan_page.cpp` | `RouteWalkPlanSearch` + `guidebook_route.data`；支持 **Start**（无录制）和 **Start+录轨迹**（退出后保存到 `{cache}/navi_track.data`）|
| OfflineDownload | `OfflineRuntime::EnterDemo` | `offline_runtime.cpp` | `offline_download_page.cpp` | 可不 Init 地图 |
| RouteTileDownload | `RouteTileRuntime::EnterDemo` | `route_tile_runtime.cpp` | `route_tile_download_page.cpp` | geojson 在 `{cache}/route/` |
| RouteSearch | `RouteSearchRuntime::EnterDemo` | `route_search_runtime.cpp` | `route_search_page.cpp` | 步行/骑行/摩托规划后停在导航全览；信息区 Start / Pause / 视图模式（NORMAL→FOLLOW→OVERVIEW）/ 巡航（开始前先退出导航；红绿灯图层随导航 / 巡航创建和移除），控制器 `route_navi_demo.cpp` |
| PoiSearch | `PoiSearchRuntime::EnterDemo` | `poi_search_runtime.cpp` | `poi_search_page.cpp` | POI 周边搜索 |
| ReverseGeocode | `ReverseGeocodeRuntime::EnterDemo` | `reverse_geocode_runtime.cpp` | `reverse_geocode_page.cpp` | |

---

## 本工程辅助函数

| 函数 | 位置 | 用途 |
|------|------|------|
| `EnsureMapReinitialized` | `map_runtime.cpp` | 退出导航、销毁旧地图再 Init |
| `EnqueueMainThreadMapWork` | `freertos_app` | HTTP/搜索回调切回 SDL 主线程 |
| `PostMapRenderEvent` | `freertos_app` | 请求重绘 |

---

## 渲染链路（模拟器）

地图视图 → `MapCanvasImpl` → SDL。

- `MapCanvasImpl::stroke` 对 join/cap 做了近似，与实机绘制效果可能不同。
