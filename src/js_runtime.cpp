#include "js_runtime.h"

#include <fstream>
#include <sstream>
#include <iostream>

#if ENABLE_QUICKJS
#include <quickjs/quickjs.h>
#endif

bool JsRuntime::Init() {
    return true;
}

bool JsRuntime::EvalFile(const std::string& scriptPath) {
    std::ifstream in(scriptPath);
    if (!in.is_open()) {
        std::cerr << "script not found: " << scriptPath << std::endl;
        return false;
    }
    std::stringstream buffer;
    buffer << in.rdbuf();
    const std::string script = buffer.str();

#if ENABLE_QUICKJS
    JSRuntime* rt = JS_NewRuntime();
    JSContext* ctx = JS_NewContext(rt);
    JSValue ret = JS_Eval(ctx, script.c_str(), script.size(), scriptPath.c_str(), JS_EVAL_TYPE_GLOBAL);
    bool ok = !JS_IsException(ret);
    std::cout << "[quickjs] eval " << (ok ? "ok" : "failed") << ": " << scriptPath << std::endl;
    JS_FreeValue(ctx, ret);
    JS_FreeContext(ctx);
    JS_FreeRuntime(rt);
    return ok;
#else
    std::cout << "[stub-js] loaded script:\n" << script << std::endl;
    return true;
#endif
}

void JsRuntime::Shutdown() {
}
