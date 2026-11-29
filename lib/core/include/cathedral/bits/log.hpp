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

    inline void log_debug(std::string msg)
    {
        get_global_log_database().log_debug(MOVE(msg));
    }

    inline void log_info(std::string msg)
    {
        get_global_log_database().log_info(MOVE(msg));
    }

    inline void log_warning(std::string msg)
    {
        get_global_log_database().log_warning(MOVE(msg));
    }

    inline void log_error(std::string msg)
    {
        get_global_log_database().log_error(MOVE(msg));
    }

    template <typename T, size_t MaxLen = 16>
    std::string ptr_to_hex(const T* ptr)
    {
        char buff[MaxLen + 1]{};
        std::to_chars(buff, buff + MaxLen, reinterpret_cast<uintptr_t>(ptr), 16);
        return std::format("0x{}", buff);
    }

    template <typename T, size_t MaxLen = 16>
    std::string ptr_to_hex_ext(const T* ptr)
    {
        constexpr auto name = std::meta::identifier_of(^^T);
        return std::format("[{}] {}", name, ptr_to_hex(ptr));
    }
} // namespace cathedral