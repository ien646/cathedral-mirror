#pragma once

#include <cathedral/core.hpp>
#include <cathedral/engine/shader_variable.hpp>
#include <cathedral/project/serialization/enums.hpp>

#include <cereal/cereal.hpp>
#include <cereal/types/optional.hpp>
#include <cereal/types/string.hpp>

namespace cereal
{
    template <typename Archive>
    void CEREAL_SAVE_FUNCTION_NAME(Archive& ar, const cathedral::engine::shader_variable& var)
    {
        ar(make_nvp("name", var.name),
           make_nvp("type", std::string{ cathedral::enum_name(var.type) }),
           make_nvp("count", var.count));
    }

    template <typename Archive>
    void CEREAL_LOAD_FUNCTION_NAME(Archive& ar, cathedral::engine::shader_variable& var)
    {
        std::string type_str;
        ar(var.name, type_str, var.count);
        const auto type_opt = enum_value<cathedral::gfx::shader_data_type>(type_str);
        CRITICAL_CHECK(type_opt.has_value(), "Invalid enum value");
        var.type = *type_opt;
    }
} // namespace cereal