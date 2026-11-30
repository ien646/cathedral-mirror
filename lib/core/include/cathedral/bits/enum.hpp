#pragma once

#include <meta>
#include <utility>

#define CATHEDRAL_ENUM_TO_CSTR(e) std::string{ cathedral::enum_name(e) }.c_str()

#define CATHEDRAL_ENUM_ENABLE_OR_OPERATOR(enum_type)                                                                        \
    inline enum_type operator|(enum_type lhs, enum_type rhs)                                                                \
    {                                                                                                                       \
        return static_cast<enum_type>(std::to_underlying(lhs) | std::to_underlying(rhs));                                   \
    }

#define CATHEDRAL_ENUM_ENABLE_AND_OPERATOR(enum_type)                                                                       \
    inline enum_type operator&(enum_type lhs, enum_type rhs)                                                                \
    {                                                                                                                       \
        return static_cast<enum_type>(std::to_underlying(lhs) & std::to_underlying(rhs));                                   \
    }

#define CATHEDRAL_ENUM_ENABLE_XOR_OPERATOR(enum_type)                                                                       \
    inline enum_type operator^(enum_type lhs, enum_type rhs)                                                                \
    {                                                                                                                       \
        return static_cast<enum_type>(std::to_underlying(lhs) ^ std::to_underlying(rhs));                                   \
    }

namespace cathedral
{
    template <typename TEnum>
    constexpr std::string_view enum_name(TEnum e)
    {
        static constexpr auto enumerators = std::define_static_array(std::meta::enumerators_of(^^TEnum));
        template for (constexpr auto item : enumerators)
        {
            if ([:item:] == e)
            {
                return std::meta::identifier_of(item);
            }
        }
        return "";
    }

    template <typename TEnum>
    constexpr std::optional<TEnum> enum_value(std::string_view name)
    {
        static constexpr auto enumerators = std::define_static_array(std::meta::enumerators_of(^^TEnum));
        template for (constexpr auto item : enumerators)
        {
            if (std::meta::identifier_of(item) == name)
            {
                return [:item:];
            }
        }
        return {};
    }

    template <typename TEnum>
    consteval std::array<std::string_view, std::meta::enumerators_of(^^TEnum).size()> enum_names()
    {
        std::array<std::string_view, std::meta::enumerators_of(^^TEnum).size()> result{};
        static constexpr auto enumerators = std::define_static_array(std::meta::enumerators_of(^^TEnum));
        size_t i = 0;
        template for (constexpr auto item : enumerators)
        {
            result[i] = std::meta::identifier_of(item);
            ++i;
        }
        return result;
    }

    template <typename TEnum>
    consteval std::array<TEnum, std::meta::enumerators_of(^^TEnum).size()> enum_values()
    {
        std::array<TEnum, std::meta::enumerators_of(^^TEnum).size()> result{};
        static constexpr auto enumerators = std::define_static_array(std::meta::enumerators_of(^^TEnum));
        size_t i = 0;
        template for (constexpr auto item : enumerators)
        {
            result[i] = [:item:];
            ++i;
        }
        return result;
    }

    template <typename TEnum>
    consteval std::array<std::pair<TEnum, std::string_view>, std::meta::enumerators_of(^^TEnum).size()> enum_entries()
    {
        std::array<std::pair<TEnum, std::string_view>, std::meta::enumerators_of(^^TEnum).size()> result{};
        static constexpr auto enumerators = std::define_static_array(std::meta::enumerators_of(^^TEnum));
        size_t i = 0;
        template for (constexpr auto item : enumerators)
        {
            result[i].first = [:item:];
            result[i].second = std::meta::identifier_of(item);
            ++i;
        }
        return result;
    }
} // namespace cathedral