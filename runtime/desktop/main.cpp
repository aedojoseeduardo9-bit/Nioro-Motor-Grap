// nioro-player: reproductor de escritorio de Nioro Motor Grap (Windows, macOS, Linux).
//
//   nioro-player [carpeta-del-juego] [--width 1280] [--height 720]
//                [--frames N] [--screenshot captura.png] [--title "Mi juego"] [--fullscreen]
//
// Sin carpeta, busca el juego junto al programa:
//   Windows / Linux: <carpeta del programa>/game
//   macOS (.app):    <App>.app/Contents/Resources/game
//
// Teclas: Esc = volver al menu (si el juego se abrio desde uno), F11 = pantalla completa.
// Con --frames el reproductor avanza N frames a 60 fps fijos y se cierra
// (util para pruebas automaticas y para generar capturas).
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>

#include "nioro/Engine.h"
#include "nioro/core/Log.h"
#include "nioro/render/GL.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

namespace fsys = std::filesystem;

namespace {

struct App {
    nioro::Engine* engine = nullptr;
    GLFWwindow* window = nullptr;
    bool fullscreen = false;
    int savedX = 100, savedY = 100, savedW = 1280, savedH = 720;
};

fsys::path executableDir() {
#if defined(_WIN32)
    wchar_t buf[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    return fsys::path(std::wstring(buf, n)).parent_path();
#elif defined(__APPLE__)
    char buf[4096];
    uint32_t size = sizeof(buf);
    if (_NSGetExecutablePath(buf, &size) == 0) return fsys::weakly_canonical(fsys::path(buf)).parent_path();
    return fsys::current_path();
#else
    std::error_code ec;
    auto p = fsys::read_symlink("/proc/self/exe", ec);
    return ec ? fsys::current_path() : p.parent_path();
#endif
}

// Carpeta de partidas guardadas.
std::string saveDirectory() {
    fsys::path dir;
#if defined(_WIN32)
    const char* base = std::getenv("APPDATA");
    dir = fsys::path(base ? base : ".") / "Nioro";
#elif defined(__APPLE__)
    const char* base = std::getenv("HOME");
    dir = fsys::path(base ? base : ".") / "Library" / "Application Support" / "Nioro";
#else
    const char* base = std::getenv("HOME");
    dir = fsys::path(base ? base : ".") / ".nioro";
#endif
    std::error_code ec;
    fsys::create_directories(dir, ec);
    if (ec) NIORO_WARN("No se pudo crear " + dir.string());
    return dir.string();
}

// Lee "name" de game/nioro.json (si existe) para el titulo de la ventana.
std::string gameTitle(const fsys::path& gameDir) {
    std::ifstream in(gameDir / "nioro.json");
    if (!in) return "";
    std::stringstream ss;
    ss << in.rdbuf();
    std::smatch m;
    std::string text = ss.str();
    if (std::regex_search(text, m, std::regex("\"name\"\\s*:\\s*\"([^\"]*)\""))) return m[1];
    return "";
}

const char* keyName(int key) {
    static char buf[2] = {0, 0};
    if (key >= GLFW_KEY_A && key <= GLFW_KEY_Z) { buf[0] = static_cast<char>('A' + (key - GLFW_KEY_A)); return buf; }
    if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9) { buf[0] = static_cast<char>('0' + (key - GLFW_KEY_0)); return buf; }
    switch (key) {
        case GLFW_KEY_SPACE: return "Space";
        case GLFW_KEY_ENTER: return "Enter";
        case GLFW_KEY_ESCAPE: return "Escape";
        case GLFW_KEY_LEFT: return "ArrowLeft";
        case GLFW_KEY_RIGHT: return "ArrowRight";
        case GLFW_KEY_UP: return "ArrowUp";
        case GLFW_KEY_DOWN: return "ArrowDown";
        case GLFW_KEY_LEFT_SHIFT: case GLFW_KEY_RIGHT_SHIFT: return "Shift";
        case GLFW_KEY_LEFT_CONTROL: case GLFW_KEY_RIGHT_CONTROL: return "Ctrl";
        case GLFW_KEY_TAB: return "Tab";
        case GLFW_KEY_BACKSPACE: return "Backspace";
        default: return nullptr;
    }
}

void toggleFullscreen(App& app) {
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    if (!app.fullscreen) {
        glfwGetWindowPos(app.window, &app.savedX, &app.savedY);
        glfwGetWindowSize(app.window, &app.savedW, &app.savedH);
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        glfwSetWindowMonitor(app.window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
    } else {
        glfwSetWindowMonitor(app.window, nullptr, app.savedX, app.savedY, app.savedW, app.savedH, 0);
    }
    app.fullscreen = !app.fullscreen;
}

void onKey(GLFWwindow* w, int key, int, int action, int mods) {
    App& app = *static_cast<App*>(glfwGetWindowUserPointer(w));
    if (action == GLFW_PRESS && (key == GLFW_KEY_F11 || (key == GLFW_KEY_ENTER && (mods & GLFW_MOD_ALT)))) {
        toggleFullscreen(app);
        return;
    }
    if (action == GLFW_PRESS && key == GLFW_KEY_ESCAPE && app.engine->goBack()) return;
    const char* name = keyName(key);
    if (!name || action == GLFW_REPEAT) return;
    if (action == GLFW_PRESS) app.engine->input().keysDown.insert(name);
    else app.engine->input().keysDown.erase(name);
}

// En pantallas Retina / con escala, el raton va en puntos y el dibujo en pixeles.
void toPixels(GLFWwindow* w, double& x, double& y) {
    int ww, wh, fw, fh;
    glfwGetWindowSize(w, &ww, &wh);
    glfwGetFramebufferSize(w, &fw, &fh);
    if (ww > 0 && wh > 0) {
        x *= static_cast<double>(fw) / ww;
        y *= static_cast<double>(fh) / wh;
    }
}

void onMouseButton(GLFWwindow* w, int button, int action, int) {
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    App& app = *static_cast<App*>(glfwGetWindowUserPointer(w));
    nioro::Input& in = app.engine->input();
    in.pointerDown = action == GLFW_PRESS;
    in.touches.clear();
    if (in.pointerDown) in.touches.push_back({0, in.pointerX, in.pointerY});
}

void onCursor(GLFWwindow* w, double x, double y) {
    App& app = *static_cast<App*>(glfwGetWindowUserPointer(w));
    toPixels(w, x, y);
    nioro::Input& in = app.engine->input();
    in.pointerX = static_cast<float>(x);
    in.pointerY = static_cast<float>(y);
    for (auto& t : in.touches) {
        t.x = in.pointerX;
        t.y = in.pointerY;
    }
}

void onError(int code, const char* msg) { NIORO_ERROR("GLFW (" + std::to_string(code) + "): " + msg); }

}  // namespace

int main(int argc, char** argv) {
    std::string gameDir, screenshot, title;
    int width = 1280, height = 720, frames = -1;
    bool fullscreen = false;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--width") width = std::atoi(next().c_str());
        else if (a == "--height") height = std::atoi(next().c_str());
        else if (a == "--frames") frames = std::atoi(next().c_str());
        else if (a == "--screenshot") screenshot = next();
        else if (a == "--title") title = next();
        else if (a == "--fullscreen") fullscreen = true;
        else if (a == "--help" || a == "-h") {
            std::puts("Uso: nioro-player [carpeta-del-juego] [--width W] [--height H] [--frames N] "
                      "[--screenshot archivo.png] [--title texto] [--fullscreen]");
            return 0;
        } else if (!a.empty() && a[0] != '-') gameDir = a;  // macOS puede pasar -psn_...
    }
    if (gameDir.empty()) {
        fsys::path exe = executableDir();
        for (const fsys::path& c : {exe / "game", exe / ".." / "Resources" / "game"})
            if (fsys::exists(c / "main.js")) { gameDir = c.lexically_normal().string(); break; }
    }
    if (gameDir.empty()) {
        std::fprintf(stderr, "Falta la carpeta del juego. Ejemplo: nioro-player examples/hola-cubo\n");
        return 1;
    }
    std::replace(gameDir.begin(), gameDir.end(), '\\', '/');
    if (title.empty()) title = gameTitle(gameDir);
    if (title.empty()) title = nioro::kEngineName;

    glfwSetErrorCallback(onError);
    if (!glfwInit()) return 1;
    // OpenGL 3.3 core: disponible en Windows, macOS y Linux.
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);  // necesario en macOS
    glfwWindowHint(GLFW_SAMPLES, 4);
#if defined(__APPLE__)
    glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, GLFW_TRUE);
#endif
    if (frames >= 0) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (!window) {
        NIORO_ERROR("No se pudo crear la ventana OpenGL 3.3 (actualiza el driver de la tarjeta grafica)");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!nioro::loadGL([](const char* name) { return reinterpret_cast<void*>(glfwGetProcAddress(name)); })) {
        NIORO_ERROR("Este equipo no tiene OpenGL 3.3");
        glfwTerminate();
        return 1;
    }

    int exitCode = 0;
    {
        nioro::Engine engine;
        App app;
        app.engine = &engine;
        app.window = window;
        glfwSetWindowUserPointer(window, &app);
        glfwSetKeyCallback(window, onKey);
        glfwSetMouseButtonCallback(window, onMouseButton);
        glfwSetCursorPosCallback(window, onCursor);
        if (fullscreen) toggleFullscreen(app);

        int fbw, fbh;
        glfwGetFramebufferSize(window, &fbw, &fbh);
        engine.setSaveDir(saveDirectory());
        if (!engine.init(fbw, fbh) || !engine.loadGame(gameDir)) {
            exitCode = 1;
        } else {
            double last = glfwGetTime();
            int frame = 0;
            while (!glfwWindowShouldClose(window) && !engine.quitRequested()) {
                glfwPollEvents();
                glfwGetFramebufferSize(window, &fbw, &fbh);
                if (fbw == 0 || fbh == 0) {  // ventana minimizada
                    glfwWaitEventsTimeout(0.1);
                    last = glfwGetTime();
                    continue;
                }
                engine.resize(fbw, fbh);

                double now = glfwGetTime();
                double dt = frames >= 0 ? 1.0 / 60.0 : now - last;
                last = now;
                if (dt > 0.1) dt = 0.1;

                engine.update(dt);
                engine.render();
                ++frame;

                if (frames >= 0 && frame >= frames) {
                    if (!screenshot.empty() && !engine.screenshot(screenshot)) exitCode = 1;
                    break;
                }
                glfwSwapBuffers(window);
            }
            if (frames < 0 && !screenshot.empty()) engine.screenshot(screenshot);
        }
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
