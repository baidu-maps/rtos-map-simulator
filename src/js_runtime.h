#pragma once

#include <string>

class JsRuntime {
public:
    bool Init();
    bool EvalFile(const std::string& scriptPath);
    void Shutdown();
};
