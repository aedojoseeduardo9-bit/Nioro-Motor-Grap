// Nioro Motor Grap - Reproductor Android 100% nativo.
// NativeActivity + EGL + OpenGL ES 3.0. El juego (main.js y recursos) va
// dentro del APK en assets/game/ y se ejecuta con el motor de JS embebido.
#include <EGL/egl.h>
#include <android/asset_manager.h>
#include <android/input.h>
#include <android/keycodes.h>
#include <android_native_app_glue.h>

#include <chrono>
#include <cstdio>
#include <sys/stat.h>
#include <memory>
#include <optional>
#include <string>

#include "nioro/Engine.h"
#include "nioro/core/FileSystem.h"
#include "nioro/core/Log.h"

namespace {

struct App {
    android_app* app = nullptr;
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLConfig config = nullptr;
    EGLContext context = EGL_NO_CONTEXT;
    EGLSurface surface = EGL_NO_SURFACE;
    std::unique_ptr<nioro::Engine> engine;
    bool failed = false;
    std::chrono::steady_clock::time_point last;
};

bool chooseConfig(App& a) {
    for (int samples : {4, 0}) {
        const EGLint attribs[] = {EGL_RENDERABLE_TYPE, 0x40 /* EGL_OPENGL_ES3_BIT */,
                                  EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
                                  EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
                                  EGL_DEPTH_SIZE, 24,
                                  EGL_SAMPLE_BUFFERS, samples > 0 ? 1 : 0,
                                  EGL_SAMPLES, samples,
                                  EGL_NONE};
        EGLint count = 0;
        if (eglChooseConfig(a.display, attribs, &a.config, 1, &count) && count > 0) return true;
    }
    return false;
}

bool initDisplay(App& a) {
    if (a.display == EGL_NO_DISPLAY) {
        a.display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (!eglInitialize(a.display, nullptr, nullptr) || !chooseConfig(a)) {
            NIORO_ERROR("EGL: no hay configuracion OpenGL ES 3 disponible");
            return false;
        }
        const EGLint ctxAttribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
        a.context = eglCreateContext(a.display, a.config, EGL_NO_CONTEXT, ctxAttribs);
        if (a.context == EGL_NO_CONTEXT) {
            NIORO_ERROR("EGL: no se pudo crear el contexto OpenGL ES 3");
            return false;
        }
    }
    a.surface = eglCreateWindowSurface(a.display, a.config, a.app->window, nullptr);
    if (a.surface == EGL_NO_SURFACE || !eglMakeCurrent(a.display, a.surface, a.surface, a.context)) {
        NIORO_ERROR("EGL: no se pudo crear la superficie");
        return false;
    }
    return true;
}

void destroySurface(App& a) {
    if (a.display == EGL_NO_DISPLAY) return;
    eglMakeCurrent(a.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    if (a.surface != EGL_NO_SURFACE) eglDestroySurface(a.display, a.surface);
    a.surface = EGL_NO_SURFACE;
}

void shutdownAll(App& a) {
    if (a.engine && a.display != EGL_NO_DISPLAY && a.surface != EGL_NO_SURFACE) {
        eglMakeCurrent(a.display, a.surface, a.surface, a.context);
    }
    a.engine.reset();
    destroySurface(a);
    if (a.display != EGL_NO_DISPLAY) {
        if (a.context != EGL_NO_CONTEXT) eglDestroyContext(a.display, a.context);
        eglTerminate(a.display);
    }
    a.display = EGL_NO_DISPLAY;
    a.context = EGL_NO_CONTEXT;
}

void surfaceSize(App& a, int& w, int& h) {
    EGLint ew = 0, eh = 0;
    eglQuerySurface(a.display, a.surface, EGL_WIDTH, &ew);
    eglQuerySurface(a.display, a.surface, EGL_HEIGHT, &eh);
    w = ew;
    h = eh;
}

void installAssetReader(android_app* app) {
    AAssetManager* mgr = app->activity->assetManager;
    nioro::fs::setReader([mgr](const std::string& path) -> std::optional<std::string> {
        // Rutas completas (proyectos del editor): del disco. Rutas relativas: del APK.
        if (!path.empty() && path[0] == '/') {
            FILE* f = std::fopen(path.c_str(), "rb");
            if (!f) return std::nullopt;
            std::string out;
            char buf[65536];
            size_t n;
            while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
            std::fclose(f);
            return out;
        }
        AAsset* asset = AAssetManager_open(mgr, path.c_str(), AASSET_MODE_BUFFER);
        if (!asset) return std::nullopt;
        const void* data = AAsset_getBuffer(asset);
        off_t len = AAsset_getLength(asset);
        std::string out(static_cast<const char*>(data), static_cast<size_t>(len));
        AAsset_close(asset);
        return out;
    });
}

void onAppCmd(android_app* app, int32_t cmd) {
    App& a = *static_cast<App*>(app->userData);
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            if (!app->window || a.failed) break;
            if (!initDisplay(a)) {
                a.failed = true;
                break;
            }
            if (!a.engine) {
                int w, h;
                surfaceSize(a, w, h);
                a.engine = std::make_unique<nioro::Engine>();
                if (app->activity->internalDataPath) {
                    std::string base = app->activity->internalDataPath;
                    a.engine->setSaveDir(base);
                    a.engine->projectsDir = base + "/proyectos";
                    mkdir(a.engine->projectsDir.c_str(), 0700);
                }
                if (!a.engine->init(w, h) || !a.engine->loadGame("game")) {
                    NIORO_ERROR("No se pudo iniciar el juego");
                }
            }
            a.last = std::chrono::steady_clock::now();
            break;
        case APP_CMD_TERM_WINDOW:
            destroySurface(a);
            break;
        case APP_CMD_LOST_FOCUS:
            if (a.engine) {
                a.engine->input().pointerDown = false;
                a.engine->input().touches.clear();
                a.engine->input().keysDown.clear();
                a.engine->audio().setMuted(true);  // silencio en segundo plano
            }
            break;
        case APP_CMD_GAINED_FOCUS:
            if (a.engine) a.engine->audio().setMuted(false);
            break;
        default:
            break;
    }
}

const char* keyName(int32_t code) {
    static char buf[2] = {0, 0};
    if (code >= AKEYCODE_A && code <= AKEYCODE_Z) { buf[0] = static_cast<char>('A' + (code - AKEYCODE_A)); return buf; }
    if (code >= AKEYCODE_0 && code <= AKEYCODE_9) { buf[0] = static_cast<char>('0' + (code - AKEYCODE_0)); return buf; }
    switch (code) {
        case AKEYCODE_DPAD_LEFT: return "ArrowLeft";
        case AKEYCODE_DPAD_RIGHT: return "ArrowRight";
        case AKEYCODE_DPAD_UP: return "ArrowUp";
        case AKEYCODE_DPAD_DOWN: return "ArrowDown";
        case AKEYCODE_SPACE: case AKEYCODE_BUTTON_A: return "Space";
        case AKEYCODE_ENTER: case AKEYCODE_DPAD_CENTER: return "Enter";
        case AKEYCODE_ESCAPE: return "Escape";
        case AKEYCODE_DEL: return "Backspace";
        case AKEYCODE_FORWARD_DEL: return "Delete";
        case AKEYCODE_TAB: return "Tab";
        case AKEYCODE_MOVE_HOME: return "Home";
        case AKEYCODE_MOVE_END: return "End";
        default: return nullptr;
    }
}

int32_t onInput(android_app* app, AInputEvent* event) {
    App& a = *static_cast<App*>(app->userData);
    if (!a.engine) return 0;
    nioro::Input& in = a.engine->input();

    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION) {
        int32_t raw = AMotionEvent_getAction(event);
        int32_t action = raw & AMOTION_EVENT_ACTION_MASK;
        size_t liftedIndex = (raw & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
        in.pointerX = AMotionEvent_getX(event, 0);
        in.pointerY = AMotionEvent_getY(event, 0);
        // Todos los dedos que siguen en pantalla.
        in.touches.clear();
        if (action != AMOTION_EVENT_ACTION_UP && action != AMOTION_EVENT_ACTION_CANCEL) {
            size_t count = AMotionEvent_getPointerCount(event);
            for (size_t i = 0; i < count; ++i) {
                if (action == AMOTION_EVENT_ACTION_POINTER_UP && i == liftedIndex) continue;
                in.touches.push_back({AMotionEvent_getPointerId(event, i), AMotionEvent_getX(event, i),
                                      AMotionEvent_getY(event, i)});
            }
        }
        in.pointerDown = !in.touches.empty();
        if (!in.touches.empty()) {
            in.pointerX = in.touches[0].x;
            in.pointerY = in.touches[0].y;
        }
        return 1;
    }
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY) {
        int32_t code = AKeyEvent_getKeyCode(event);
        if (code == AKEYCODE_BACK) {
            // Si el juego se abrio desde el menu, Atras vuelve al menu; si no, Android cierra la app.
            if (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_UP && a.engine->canGoBack()) a.engine->goBack();
            return a.engine->canGoBack() ? 1 : 0;
        }
        const char* name = keyName(code);
        if (!name) return 0;
        if (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_DOWN) {
            in.keysDown.insert(name);
            in.keyEvents.push_back(name);
        }
        else if (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_UP) in.keysDown.erase(name);
        return 1;
    }
    return 0;
}

}  // namespace

void android_main(android_app* app) {
    App a;
    a.app = app;
    app->userData = &a;
    app->onAppCmd = onAppCmd;
    app->onInputEvent = onInput;
    installAssetReader(app);

    while (true) {
        int events = 0;
        android_poll_source* source = nullptr;
        // Sin superficie esperamos eventos; con superficie dibujamos sin parar.
        int timeout = a.surface != EGL_NO_SURFACE ? 0 : -1;
        while (ALooper_pollOnce(timeout, nullptr, &events, reinterpret_cast<void**>(&source)) >= 0) {
            if (source) source->process(app, source);
            if (app->destroyRequested) {
                shutdownAll(a);
                return;
            }
            timeout = a.surface != EGL_NO_SURFACE ? 0 : -1;
        }

        if (a.surface == EGL_NO_SURFACE || !a.engine) continue;

        auto now = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double>(now - a.last).count();
        a.last = now;
        if (dt > 0.1) dt = 0.1;

        int w, h;
        surfaceSize(a, w, h);
        a.engine->resize(w, h);
        a.engine->update(dt);
        a.engine->render();
        eglSwapBuffers(a.display, a.surface);

        if (a.engine->quitRequested()) {
            ANativeActivity_finish(app->activity);
            a.engine->input().keysDown.clear();
        }
    }
}
