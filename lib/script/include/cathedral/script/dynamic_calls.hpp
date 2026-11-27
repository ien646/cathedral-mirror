#pragma once

#include <string>

namespace cathedral::engine
{
    class scene;
}

namespace luabridge
{
    class LuaRef;
}

namespace cathedral::script
{
    struct dyncall_context
    {
        luabridge::LuaRef* lua_func = nullptr;
        engine::scene* scene = nullptr;
        const std::string* name = nullptr;
        const double* deltatime = nullptr;
    };
} // namespace cathedral::script