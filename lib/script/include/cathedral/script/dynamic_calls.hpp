#pragma once

#include <cathedral/engine/scene.hpp>

extern "C"
{
#include "lauxlib.h"
#include "lua.h"
}

#include <LuaBridge/LuaBridge.h>

#include <string>

namespace cathedral::script
{
    struct dyncall_context
    {
        luabridge::LuaRef* lua_func = nullptr;
        engine::scene* scene = nullptr;
        const std::string* name = nullptr;
        const double* deltatime = nullptr;
    };

    namespace internal
    {
        template <typename TObj>
        void dyn_node_call_body(TObj* obj, dyncall_context* ctx)
        {
            const char* err = nullptr;
            luabridge::TypeResult<void> result;
            if (ctx->deltatime != nullptr)
            {
                result = ctx->lua_func->callWithHandler<void>(
                    [&](lua_State* lua_state) -> int {
                        err = luaL_tolstring(lua_state, 1, nullptr);
                        luaL_traceback(lua_state, lua_state, err, 1);
                        return 1;
                    },
                    obj,
                    ctx->scene,
                    ctx->deltatime);
            }
            else
            {
                result = ctx->lua_func->callWithHandler<void>(
                    [&](lua_State* lua_state) -> int {
                        err = luaL_tolstring(lua_state, 1, nullptr);
                        luaL_traceback(lua_state, lua_state, err, 1);
                        return 1;
                    },
                    obj,
                    ctx->scene);
            }

            if (result.error())
            {
                log_error(std::format("{}: {}", *ctx->name, result.error_cstr()));
                log_error(err);
            }
        }
    } // namespace internal
} // namespace cathedral::script

#define CATHEDRAL_IMPL_NODE_DYNCALL(T)                                                                                      \
    namespace cathedral::engine                                                                                             \
    {                                                                                                                       \
        void scene_object_dyncall(T* obj, void* context)                                                                    \
        {                                                                                                                   \
            cathedral::script::internal::dyn_node_call_body<T>(                                                             \
                obj,                                                                                                        \
                static_cast<cathedral::script::dyncall_context*>(context));                                                 \
        }                                                                                                                   \
    }
