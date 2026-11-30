#pragma once

#include <cathedral/bits/move.hpp>

#include <format>
#include <meta>
#include <mutex>
#include <string>
#include <vector>

namespace cathedral
{
    enum class log_level : uint8_t
    {
        DEBUG,
        INFO,
        WARNING,
        ERROR,
    };

    struct log_line
    {
        log_level level = log_level::INFO;
        std::string message;
    };

    class log_database
    {
    public:
        void log_debug(std::string msg);
        void log_info(std::string msg);
        void log_warning(std::string msg);
        void log_error(std::string msg);

        std::vector<log_line> take_log_lines();

    private:
        std::vector<log_line> _lines;
        std::mutex _mux;
    };

    log_database& get_global_log_database();

    void log_debug(std::string msg);
    void log_info(std::string msg);
    void log_warning(std::string msg);
    void log_error(std::string msg);

    template <size_t MaxLen = 16, typename T>
    std::string ptr_to_hex(const T* ptr)
    {
        char buff[MaxLen + 1]{};
        std::to_chars(buff, buff + MaxLen, reinterpret_cast<uintptr_t>(ptr), 16);
        return std::format("0x{}", buff);
    }

    template <size_t MaxLen = 16, typename T>
    std::string ptr_to_hex_ext(const T* ptr)
    {
        return std::format("[{}] {}", std::meta::identifier_of(^^T), ptr_to_hex<MaxLen>(ptr));
    }

    template <typename... TArgs>
    void log_debug(const std::string_view fmt, TArgs&&... args)
    {
        log_debug(std::format(std::dynamic_format(fmt), std::forward<TArgs>(args)...));
    }

    template <typename... TArgs>
    void log_info(const std::string_view fmt, TArgs&&... args)
    {
        log_info(std::format(std::dynamic_format(fmt), std::forward<TArgs>(args)...));
    }

    template <typename... TArgs>
    void log_warning(const std::string_view fmt, TArgs&&... args)
    {
        log_warning(std::format(std::dynamic_format(fmt), std::forward<TArgs>(args)...));
    }

    template <typename... TArgs>
    void log_error(const std::string_view fmt, TArgs&&... args)
    {
        log_error(std::format(std::dynamic_format(fmt), std::forward<TArgs>(args)...));
    }
} // namespace cathedral