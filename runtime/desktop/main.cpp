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
#include "nioro/core/Zip.h"
#include "nioro/render/GL.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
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

fsys::path executablePath() {
#if defined(_WIN32)
    wchar_t buf[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    return fsys::path(std::wstring(buf, n));
#elif defined(__APPLE__)
    char buf[4096];
    uint32_t size = sizeof(buf);
    if (_NSGetExecutablePath(buf, &size) == 0) return fsys::weakly_canonical(fsys::path(buf));
    return fsys::current_path() / "nioro-player";
#else
    std::error_code ec;
    auto p = fsys::read_symlink("/proc/self/exe", ec);
    return ec ? fsys::current_path() / "nioro-player" : p;
#endif
}

fsys::path executableDir() { return executablePath().parent_path(); }

fsys::path u8p(const std::string& s) { return fsys::path(reinterpret_cast<const char8_t*>(s.c_str())); }
std::string u8s(const fsys::path& p) {
    auto u = p.u8string();
    return std::string(u.begin(), u.end());
}

// Carpeta "Documentos/Nioro Motor Grap" del usuario.
fsys::path userFolder() {
#if defined(_WIN32)
    const char* home = std::getenv("USERPROFILE");
#else
    const char* home = std::getenv("HOME");
#endif
    fsys::path base = fsys::path(home ? home : ".");
    std::error_code ec;
    if (fsys::is_directory(base / "Documents", ec)) base /= "Documents";
    else if (fsys::is_directory(base / "Documentos", ec)) base /= "Documentos";
    return base / "Nioro Motor Grap";
}

std::string cleanName(std::string n) {
    std::string out;
    for (char c : n)
        if (std::string("<>:\"/\\|?*").find(c) == std::string::npos && static_cast<unsigned char>(c) >= 32) out += c;
    while (!out.empty() && (out.back() == ' ' || out.back() == '.')) out.pop_back();
    return out.empty() ? "Mi juego" : out;
}

// Exporta un proyecto para este sistema: Windows/Linux .zip con el programa; Mac .app en .zip.
std::string exportProject(const std::string& projectDir, const std::string& rawName) {
    std::error_code ec;
    fsys::path proj = u8p(projectDir);
    if (!fsys::exists(proj / "main.js", ec)) return "ERROR: el proyecto no tiene main.js";
    std::string name = cleanName(rawName);
    fsys::path out = userFolder() / "Exportados";
    fsys::create_directories(out, ec);
#if defined(__APPLE__)
    fsys::path app = executableDir().parent_path().parent_path();
    if (app.extension() == ".app") {
        fsys::path dst = out / (name + ".app");
        fsys::remove_all(dst, ec);
        fsys::copy(app, dst, fsys::copy_options::recursive | fsys::copy_options::copy_symlinks, ec);
        if (ec) return "ERROR: no se pudo copiar la app (" + ec.message() + ")";
        fsys::path game = dst / "Contents" / "Resources" / "game";
        fsys::remove_all(game, ec);
        fsys::copy(proj, game, fsys::copy_options::recursive, ec);
        // Nombre visible de la app.
        fsys::path plist = dst / "Contents" / "Info.plist";
        std::ifstream pin(plist);
        std::stringstream ps;
        ps << pin.rdbuf();
        pin.close();
        std::string text = std::regex_replace(ps.str(), std::regex("(<key>CFBundle(Display)?Name</key><string>)[^<]*"),
                                              "$1" + name);
        std::ofstream(plist) << text;
        std::string q = "\"" + u8s(dst) + "\"";
        if (std::system(("codesign --force --deep --sign - " + q + " >/dev/null 2>&1").c_str()) != 0)
            NIORO_WARN("No se pudo firmar la app exportada");
        fsys::path zip = out / (name + "-mac.zip");
        fsys::remove(zip, ec);
        if (std::system(("ditto -c -k --keepParent " + q + " \"" + u8s(zip) + "\"").c_str()) != 0)
            return u8s(dst);
        return u8s(zip);
    }
#endif
    nioro::ZipWriter zip;
#if defined(_WIN32)
    std::string exeName = name + ".exe", suffix = "-windows.zip";
#elif defined(__APPLE__)
    std::string exeName = name, suffix = "-mac.zip";
#else
    std::string exeName = name, suffix = "-linux.zip";
#endif
    std::ifstream in(executablePath(), std::ios::binary);
    std::vector<uint8_t> exe((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (exe.empty()) return "ERROR: no se pudo leer el programa";
    zip.addDirectory(name);
    zip.add(name + "/" + exeName, exe, 0755);
    if (!zip.addFolder(projectDir, name + "/game")) return "ERROR: no se pudo leer el proyecto";
    fsys::path dest = out / (name + suffix);
    if (!zip.save(u8s(dest))) return "ERROR: no se pudo guardar " + u8s(dest);
    return u8s(dest);
}

void openPath(const std::string& path) {
#if defined(_WIN32)
    ShellExecuteW(nullptr, L"open", u8p(path).wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#elif defined(__APPLE__)
    std::string cmd = "open \"" + path + "\"";
    if (std::system(cmd.c_str()) != 0) NIORO_WARN("No se pudo abrir " + path);
#else
    std::string cmd = "xdg-open \"" + path + "\" >/dev/null 2>&1 &";
    if (std::system(cmd.c_str()) != 0) NIORO_WARN("No se pudo abrir " + path);
#endif
}

void appendUtf8(std::string& s, unsigned int cp) {
    if (cp < 0x80) s += static_cast<char>(cp);
    else if (cp < 0x800) { s += static_cast<char>(0xC0 | (cp >> 6)); s += static_cast<char>(0x80 | (cp & 0x3F)); }
    else if (cp < 0x10000) {
        s += static_cast<char>(0xE0 | (cp >> 12)); s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        s += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        s += static_cast<char>(0xF0 | (cp >> 18)); s += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F)); s += static_cast<char>(0x80 | (cp & 0x3F));
    }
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
        case GLFW_KEY_DELETE: return "Delete";
        case GLFW_KEY_HOME: return "Home";
        case GLFW_KEY_END: return "End";
        case GLFW_KEY_PAGE_UP: return "PageUp";
        case GLFW_KEY_PAGE_DOWN: return "PageDown";
        case GLFW_KEY_F5: return "F5";
        case GLFW_KEY_LEFT_SUPER: case GLFW_KEY_RIGHT_SUPER: return "Ctrl";  // Cmd en Mac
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
    if (!name) return;
    if (action == GLFW_PRESS || action == GLFW_REPEAT) app.engine->input().keyEvents.push_back(name);
    if (action == GLFW_REPEAT) return;
    if (action == GLFW_PRESS) app.engine->input().keysDown.insert(name);
    else app.engine->input().keysDown.erase(name);
}

void onChar(GLFWwindow* w, unsigned int codepoint) {
    App& app = *static_cast<App*>(glfwGetWindowUserPointer(w));
    appendUtf8(app.engine->input().typed, codepoint);
}

void onScroll(GLFWwindow* w, double, double dy) {
    App& app = *static_cast<App*>(glfwGetWindowUserPointer(w));
    app.engine->input().wheel += static_cast<float>(dy);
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
        glfwSetCharCallback(window, onChar);
        glfwSetScrollCallback(window, onScroll);
        if (fullscreen) toggleFullscreen(app);

        // Funciones del sistema para el editor.
        engine.hooks.getClipboard = [window]() {
            const char* t = glfwGetClipboardString(window);
            return std::string(t ? t : "");
        };
        engine.hooks.setClipboard = [window](const std::string& t) { glfwSetClipboardString(window, t.c_str()); };
        engine.hooks.exportProject = exportProject;
        engine.hooks.openPath = openPath;
        {
            std::error_code ec;
            fsys::path projects = userFolder() / "Proyectos";
            fsys::create_directories(projects, ec);
            engine.projectsDir = u8s(projects);
        }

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
