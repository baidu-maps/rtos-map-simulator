#pragma once

// Debug 构建下注册崩溃信号处理，将 backtrace 打印到 stderr（由 run_demo.sh tee 进日志）
void InitCrashHandler();
