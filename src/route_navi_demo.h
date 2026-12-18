#pragma once

// RouteSearch 路线导航演示：步行 / 骑行 / 摩托规划成功并 InitNaviView、InitLampView 后停在全览，
// 由信息区按钮控制开始导航与回放模拟定位、暂停、视图模式切换、无路线巡航。
// 回放沿 routes_1.data 按 6 m 重采样，每 400 ms 推一个点（15 m/s），只喂给 NaviApi。
// 红绿灯日志以 [LampCountdown] 前缀打印到 stderr（test/lamp/tools/lamp_log_tool.py 解析）。
// 全部函数须在 SDK 主线程调用。

enum class RouteNaviKind { WALKING, RIDING, MOTORCYCLE };

enum class RouteNaviPhase {
    IDLE,       // 没有加载路线
    READY,      // 路线已加载，停在全览，等待 Start
    RUNNING,    // 已开始导航，正在回放
    FINISHED,   // 回放结束
    CRUISE      // 无路线巡航（已 ExitNavi）
};

struct RouteNaviDemoState {
    RouteNaviPhase phase = RouteNaviPhase::IDLE;
    bool paused = false;
    const char* viewMode = "OVERVIEW";  // 演示最后一次设置的视图模式
    bool cruiseSupported = false;       // 编译时开启了 ENABLE_LAMP（巡航随红绿灯开启）
    const char* cruiseState = "IDLE";   // 最近一次巡航状态回调；ENABLE_WEBSOCKET=0 时保持 IDLE / RUNNING 两种
};

// InitNaviView 成功后调用：作废上一次演示，注册灯态回调、挂载红绿灯图层，停在全览（StartNavi 后才请求红绿灯）
void PrepareRouteNaviDemo(RouteNaviKind kind);
// READY 时开始导航（切到跟随）并启动回放
void StartRouteNaviDemo();
// RUNNING 时暂停 / 继续推点
void ToggleRouteNaviDemoPause();
// RUNNING / FINISHED 时按 NORMAL → FOLLOW → OVERVIEW 循环切换视图模式；巡航中在 NORMAL / FOLLOW 间切换
void CycleRouteNaviDemoViewMode();
// 开始 / 停止无路线巡航：先 ExitNavi（与导航互斥），StartCruise + InitNaviView（车标）+ InitLampView，沿 routes_1.data 循环回放；停止后回到 IDLE
void ToggleRouteCruiseDemo();
// 作废回放，停止巡航、退出导航（移除红绿灯图层）。地图重建（重新规划、切换 demo）之前调用
void StopRouteNaviDemo();
RouteNaviDemoState GetRouteNaviDemoState();
