#include <cathedral/script/dynamic_calls.hpp>

#include "cathedral/engine/nodes/camera2d_node.hpp"
#include "cathedral/engine/nodes/directional_light_node.hpp"
#include "cathedral/engine/nodes/mesh3d_node.hpp"
#include "cathedral/engine/nodes/point_light_node.hpp"
#include "cathedral/engine/nodes/text_node.hpp"

#include <cathedral/core.hpp>
#include <cathedral/engine/scene.hpp>
#include <cathedral/engine/scene_object.hpp>

extern "C"
{
#include "lauxlib.h"
#include "lua.h"
}

#include <LuaBridge/LuaBridge.h>

namespace
{
    template <typename TObj>
    void dyn_node_call_body(TObj* obj, cathedral::script::dyncall_context* ctx)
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
            cathedral::log_error(std::format("{}: {}", *ctx->name, result.error_cstr()));
            cathedral::log_error(err);
        }
    }
} // namespace

#define IMPL_NODE_DYNCALL(T)                                                                                                \
    namespace cathedral::engine                                                                                             \
    {                                                                                                                       \
        void scene_object_dyncall(T* obj, void* context)                                                                    \
        {                                                                                                                   \
            cathedral::script::dyncall_context* ctx = static_cast<cathedral::script::dyncall_context*>(context);            \
            dyn_node_call_body<T>(obj, ctx);                                                                                \
        }                                                                                                                   \
    }

// NOLINTBEGIN
IMPL_NODE_DYNCALL(cathedral::engine::camera2d_node);
IMPL_NODE_DYNCALL(cathedral::engine::camera3d_node);
IMPL_NODE_DYNCALL(cathedral::engine::directional_light_node);
IMPL_NODE_DYNCALL(cathedral::engine::mesh3d_node);
IMPL_NODE_DYNCALL(cathedral::engine::node);
IMPL_NODE_DYNCALL(cathedral::engine::point_light_node);
IMPL_NODE_DYNCALL(cathedral::engine::text_node);
// NOLINTEND