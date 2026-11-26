// Nioro Motor Grap - Registro de mensajes (consola en PC, logcat en Android).
#pragma once

#include <string>

namespace nioro {

enum class LogLevel { Info, Warn, Error };

void logMessage(LogLevel level, const std::string& msg);

}  // namespace nioro

#define NIORO_INFO(msg) ::nioro::logMessage(::nioro::LogLevel::Info, (msg))
#define NIORO_WARN(msg) ::nioro::logMessage(::nioro::LogLevel::Warn, (msg))
#define NIORO_ERROR(msg) ::nioro::logMessage(::nioro::LogLevel::Error, (msg))
