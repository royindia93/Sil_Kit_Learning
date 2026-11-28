// STAND-IN for FE_SiL_Core's Core_Log.h (rebuilt from the notes, for compile checks only).
#pragma once
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <string>

class cCore_Log {
public:
    explicit cCore_Log(std::string comp_name) : m_name(std::move(comp_name)), m_level(LogLevel::warn) {}
    virtual ~cCore_Log() = default;

    void log_info(const char* format, ...)  { va_list a; va_start(a, format); auto s = fmt(format, a); va_end(a);
                                              if (m_level == LogLevel::info) emit(s, 'i'); }
    void log_warn(const char* format, ...)  { va_list a; va_start(a, format); auto s = fmt(format, a); va_end(a);
                                              if (m_level != LogLevel::error) emit(s, 'w'); }
    void log_error(const char* format, ...) { va_list a; va_start(a, format); auto s = fmt(format, a); va_end(a);
                                              emit(s, 'e'); }
    void enableFileLogging(const std::string& path) { m_file.open(path, std::ios::app); }

protected:
    enum class LogLevel { info, warn, error };
    void setLogLevel(LogLevel l) { m_level = l; }

private:
    virtual void log_fw_error(std::string msg) = 0;
    virtual void log_fw_warn(std::string msg) = 0;
    virtual void log_fw_info(std::string msg) = 0;
    virtual void log_fw_debug(std::string msg) = 0;

    std::string fmt(const char* f, va_list a) { char buf[2048]; vsnprintf(buf, sizeof(buf), f, a);
                                                return "[" + m_name + "] " + buf; }
    void emit(const std::string& s, char k) {
        if (k == 'e') log_fw_error(s); else if (k == 'w') log_fw_warn(s); else log_fw_info(s);
        if (m_file.is_open()) m_file << s << '\n';
    }
    std::string m_name;
    LogLevel m_level;
    std::ofstream m_file;
};
