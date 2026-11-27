// nioro-player: reproductor de escritorio de Nioro Motor Grap.
//
//   nioro-player <carpeta-del-juego> [--width 1280] [--height 720]
//                [--frames N] [--screenshot captura.png] [--title "Mi juego"]
//
// Con --frames el reproductor avanza N frames a 60 fps fijos y se cierra
// (util para pruebas automaticas y para generar capturas).
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "nioro/Engine.h"
#include "nioro/core/Log.h"

namespace {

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

void onKey(GLFWwindow* w, int key, int, int action, int) {
    auto* engine = static_cast<nioro::Engine*>(glfwGetWindowUserPointer(w));
    const char* name = keyName(key);
    if (!name || action == GLFW_REPEAT) return;
    if (action == GLFW_PRESS) engine->input().keysDown.insert(name);
    else engine->input().keysDown.erase(name);
}

void onMouseButton(GLFWwindow* w, int button, int action, int) {
    auto* engine = static_cast<nioro::Engine*>(glfwGetWindowUserPointer(w));
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    nioro::Input& in = engine->input();
    in.pointerDown = action == GLFW_PRESS;
    in.touches.clear();
    if (in.pointerDown) in.touches.push_back({0, in.pointerX, in.pointerY});
}

void onCursor(GLFWwindow* w, double x, double y) {
    auto* engine = static_cast<nioro::Engine*>(glfwGetWindowUserPointer(w));
    engine->input().pointerX = static_cast<float>(x);
    engine->input().pointerY = static_cast<float>(y);
    for (auto& t : engine->input().touches) {
        t.x = static_cast<float>(x);
        t.y = static_cast<float>(y);
    }
}

// Carpeta de partidas guardadas: ~/.nioro (o %APPDATA%\\Nioro en Windows).
std::string saveDirectory() {
#if defined(_WIN32)
    const char* base = std::getenv("APPDATA");
    std::string dir = std::string(base ? base : ".") + "\\Nioro";
    std::string cmd = "mkdir \"" + dir + "\" 2>nul";
#else
    const char* base = std::getenv("HOME");
    std::string dir = std::string(base ? base : ".") + "/.nioro";
    std::string cmd = "mkdir -p '" + dir + "'";
#endif
    if (std::system(cmd.c_str()) != 0) NIORO_WARN("No se pudo crear " + dir);
    return dir;
}

void onError(int code, const char* msg) {
    NIORO_ERROR("GLFW (" + std::to_string(code) + "): " + msg);
}

}  // namespace

int main(int argc, char** argv) {
    std::string gameDir, screenshot, title = nioro::kEngineName;
    int width = 1280, height = 720, frames = -1;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--width") width = std::atoi(next().c_str());
        else if (a == "--height") height = std::atoi(next().c_str());
        else if (a == "--frames") frames = std::atoi(next().c_str());
        else if (a == "--screenshot") screenshot = next();
        else if (a == "--title") title = next();
        else if (a == "--help" || a == "-h") {
            std::puts("Uso: nioro-player <carpeta-del-juego> [--width W] [--height H] [--frames N] "
                      "[--screenshot archivo.png] [--title texto]");
            return 0;
        } else gameDir = a;
    }
    if (gameDir.empty()) {
        std::fprintf(stderr, "Falta la carpeta del juego. Ejemplo: nioro-player examples/hola-cubo\n");
        return 1;
    }

    glfwSetErrorCallback(onError);
    if (!glfwInit()) return 1;
    // Mismo API grafico que en Android: OpenGL ES 3.0 (a traves de EGL).
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
    glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_EGL_CONTEXT_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_SAMPLES, 4);
    if (frames >= 0) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (!window) {
        NIORO_ERROR("No se pudo crear la ventana OpenGL ES 3.0");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    int exitCode = 0;
    {
        nioro::Engine engine;
        glfwSetWindowUserPointer(window, &engine);
        glfwSetKeyCallback(window, onKey);
        glfwSetMouseButtonCallback(window, onMouseButton);
        glfwSetCursorPosCallback(window, onCursor);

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
