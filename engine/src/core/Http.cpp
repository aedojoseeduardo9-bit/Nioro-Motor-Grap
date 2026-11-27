#include "nioro/core/Http.h"

#include <thread>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#elif !defined(__ANDROID__)
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace nioro {

int HttpQueue::start(const HttpRequest& req) {
    int id = nextId_++;
    auto shared = shared_;
    auto transport = this->transport ? this->transport : std::function<HttpResponse(const HttpRequest&)>(httpRequestDesktop);
    std::thread([shared, transport, req, id]() {
        HttpResponse r = transport(req);
        r.id = id;
        std::lock_guard<std::mutex> lock(shared->mutex);
        shared->done.push_back(std::move(r));
    }).detach();
    return id;
}

std::vector<HttpResponse> HttpQueue::poll() {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    std::vector<HttpResponse> out;
    out.swap(shared_->done);
    return out;
}

#if defined(_WIN32)
namespace {
std::wstring widen(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}
}  // namespace

HttpResponse httpRequestDesktop(const HttpRequest& req) {
    HttpResponse res;
    std::wstring url = widen(req.url);
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[512] = {}, path[4096] = {}, extra[4096] = {};
    uc.lpszHostName = host;
    uc.dwHostNameLength = 512;
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = 4096;
    uc.lpszExtraInfo = extra;
    uc.dwExtraInfoLength = 4096;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) {
        res.error = "URL no valida";
        return res;
    }
    HINTERNET session = WinHttpOpen(L"NioroMotorGrap/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                                    WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) { res.error = "WinHTTP no disponible"; return res; }
    int t = req.timeoutSeconds * 1000;
    WinHttpSetTimeouts(session, t, t, t, t);
    HINTERNET conn = WinHttpConnect(session, host, uc.nPort, 0);
    std::wstring fullPath = std::wstring(path) + extra;
    HINTERNET request = conn ? WinHttpOpenRequest(conn, widen(req.method).c_str(), fullPath.c_str(), nullptr,
                                                  WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                                  uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0)
                          : nullptr;
    if (request) {
        std::wstring headers;
        for (const auto& h : req.headers) headers += widen(h.first + ": " + h.second + "\r\n");
        BOOL ok = WinHttpSendRequest(request, headers.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : headers.c_str(),
                                     static_cast<DWORD>(-1L), req.body.empty() ? WINHTTP_NO_REQUEST_DATA : (LPVOID)req.body.data(),
                                     static_cast<DWORD>(req.body.size()), static_cast<DWORD>(req.body.size()), 0);
        if (ok && WinHttpReceiveResponse(request, nullptr)) {
            DWORD status = 0, size = sizeof(status);
            WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                                &status, &size, WINHTTP_NO_HEADER_INDEX);
            res.status = static_cast<int>(status);
            for (;;) {
                DWORD avail = 0;
                if (!WinHttpQueryDataAvailable(request, &avail) || avail == 0) break;
                std::string buf(avail, '\0');
                DWORD read = 0;
                if (!WinHttpReadData(request, buf.data(), avail, &read) || read == 0) break;
                res.body.append(buf.data(), read);
            }
        } else {
            res.error = "Sin conexion (codigo " + std::to_string(GetLastError()) + ")";
        }
        WinHttpCloseHandle(request);
    } else {
        res.error = "No se pudo conectar";
    }
    if (conn) WinHttpCloseHandle(conn);
    WinHttpCloseHandle(session);
    return res;
}
#elif !defined(__ANDROID__)
// Mac y Linux: usa el programa curl del sistema (sin shell: los datos van en archivos temporales).
HttpResponse httpRequestDesktop(const HttpRequest& req) {
    HttpResponse res;
    const char* tmp = std::getenv("TMPDIR");
    std::string dir = tmp && *tmp ? tmp : "/tmp";
    if (dir.back() != '/') dir += '/';
    auto makeTemp = [&](const char* tag) {
        std::string p = dir + "nioro-" + tag + "-XXXXXX";
        int fd = mkstemp(p.data());  // permisos 0600: la clave no la ve nadie mas
        if (fd >= 0) close(fd);
        return fd >= 0 ? p : std::string();
    };
    std::string hdrFile = makeTemp("h"), bodyFile = makeTemp("b"), outFile = makeTemp("o");
    if (hdrFile.empty() || bodyFile.empty() || outFile.empty()) { res.error = "No se pudo crear archivo temporal"; return res; }
    {
        std::ofstream h(hdrFile, std::ios::binary);
        for (const auto& kv : req.headers) h << kv.first << ": " << kv.second << "\n";
        std::ofstream b(bodyFile, std::ios::binary);
        b << req.body;
    }
    int pipefd[2];
    if (pipe(pipefd) != 0) { res.error = "pipe"; return res; }
    std::string timeout = std::to_string(req.timeoutSeconds);
    std::string headersArg = "@" + hdrFile, bodyArg = "@" + bodyFile;
    pid_t pid = fork();
    if (pid == 0) {
        dup2(pipefd[1], 1);
        close(pipefd[0]);
        std::vector<const char*> args = {"curl", "-sS", "-X", req.method.c_str(), "--max-time", timeout.c_str(),
                                         "-H", headersArg.c_str(), "-o", outFile.c_str(), "-w", "%{http_code}"};
        if (!req.body.empty() || req.method == "POST") { args.push_back("--data-binary"); args.push_back(bodyArg.c_str()); }
        args.push_back(req.url.c_str());
        args.push_back(nullptr);
        execvp("curl", const_cast<char* const*>(args.data()));
        _exit(127);
    }
    close(pipefd[1]);
    std::string code;
    char buf[64];
    ssize_t n;
    while ((n = read(pipefd[0], buf, sizeof(buf))) > 0) code.append(buf, n);
    close(pipefd[0]);
    int st = 0;
    waitpid(pid, &st, 0);
    std::ifstream out(outFile, std::ios::binary);
    std::stringstream ss;
    ss << out.rdbuf();
    res.body = ss.str();
    res.status = std::atoi(code.c_str());
    if (WIFEXITED(st) && WEXITSTATUS(st) == 127) res.error = "Falta el programa curl";
    else if (res.status == 0) res.error = "Sin conexion a internet";
    std::remove(hdrFile.c_str());
    std::remove(bodyFile.c_str());
    std::remove(outFile.c_str());
    return res;
}
#else
HttpResponse httpRequestDesktop(const HttpRequest&) {
    HttpResponse r;
    r.error = "HTTP no configurado";
    return r;
}
#endif

}  // namespace nioro
