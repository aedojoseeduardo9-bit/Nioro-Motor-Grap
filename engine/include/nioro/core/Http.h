// Nioro Motor Grap - Peticiones HTTP/HTTPS (para el asistente de IA y los juegos).
// Usa lo que trae cada sistema: WinHTTP (Windows), curl (Mac/Linux), Java (Android).
#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace nioro {

struct HttpRequest {
    std::string method = "GET";
    std::string url;
    std::vector<std::pair<std::string, std::string>> headers;
    std::string body;
    int timeoutSeconds = 120;
};

struct HttpResponse {
    int id = 0;
    int status = 0;          // 0 = no hubo respuesta (ver error)
    std::string body;
    std::string error;
};

// Peticion bloqueante con el metodo del sistema de escritorio (no Android).
HttpResponse httpRequestDesktop(const HttpRequest& req);

// Cola de peticiones en segundo plano: start() no bloquea; poll() entrega las terminadas.
class HttpQueue {
public:
    int start(const HttpRequest& req);
    std::vector<HttpResponse> poll();
    // Funcion que hace la peticion real (cada plataforma pone la suya).
    std::function<HttpResponse(const HttpRequest&)> transport;

private:
    struct Shared {
        std::mutex mutex;
        std::vector<HttpResponse> done;
    };
    std::shared_ptr<Shared> shared_ = std::make_shared<Shared>();
    int nextId_ = 1;
};

}  // namespace nioro
