// Nioro Motor Grap - Motor de scripts JavaScript (QuickJS, 100% nativo).
// El JS se ejecuta dentro del propio motor en C++: no hay navegador ni WebView.
#pragma once

#include <string>

struct JSRuntime;
struct JSContext;

namespace nioro {

class Engine;

class ScriptEngine {
public:
    ScriptEngine() = default;
    ~ScriptEngine();
    ScriptEngine(const ScriptEngine&) = delete;
    ScriptEngine& operator=(const ScriptEngine&) = delete;

    bool init(Engine& engine);
    void shutdown();

    // Ejecuta codigo JS. Devuelve false si hubo un error (se muestra en el log).
    bool run(const std::string& source, const std::string& filename);

    // Llama a los callbacks registrados con nioro.onStart / nioro.onUpdate.
    void start();
    void update(double dt);

    bool hasError() const { return hasError_; }
    const std::string& lastError() const { return lastError_; }

private:
    bool callGlobal(const char* name, double arg, bool withArg);
    void reportException();

    JSRuntime* rt_ = nullptr;
    JSContext* ctx_ = nullptr;
    bool hasError_ = false;
    std::string lastError_;
};

}  // namespace nioro
