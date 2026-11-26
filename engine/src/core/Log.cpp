#include "nioro/core/Log.h"

#include <cstdio>

#if defined(__ANDROID__)
#include <android/log.h>
#endif

namespace nioro {

void logMessage(LogLevel level, const std::string& msg) {
#if defined(__ANDROID__)
    int prio = level == LogLevel::Error ? ANDROID_LOG_ERROR
             : level == LogLevel::Warn  ? ANDROID_LOG_WARN
                                        : ANDROID_LOG_INFO;
    __android_log_print(prio, "Nioro", "%s", msg.c_str());
#else
    const char* tag = level == LogLevel::Error ? "ERROR" : level == LogLevel::Warn ? "AVISO" : "INFO";
    std::FILE* out = level == LogLevel::Info ? stdout : stderr;
    std::fprintf(out, "[Nioro][%s] %s\n", tag, msg.c_str());
    std::fflush(out);
#endif
}

}  // namespace nioro
