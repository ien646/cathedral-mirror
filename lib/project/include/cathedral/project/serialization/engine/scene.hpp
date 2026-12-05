#pragma once

#include <cathedral/engine/scene_object.hpp>
#include <cathedral/engine/scene_object_id.hpp>
#include <cathedral/engine/scene_object_repository.hpp>
#include <cathedral/project/serialization/engine/nodes/camera2d_node.hpp>          // NOLINT
#include <cathedral/project/serialization/engine/nodes/camera3d_node.hpp>          // NOLINT
#include <cathedral/project/serialization/engine/nodes/directional_light_node.hpp> // NOLINT
#include <cathedral/project/serialization/engine/nodes/mesh3d_node.hpp>            // NOLINT
#include <cathedral/project/serialization/engine/nodes/node.hpp>                   // NOLINT
#include <cathedral/project/serialization/engine/nodes/point_light_node.hpp>       // NOLINT
#include <cathedral/project/serialization/engine/nodes/text_node.hpp>              // NOLINT

#include <cathedral/engine/scene.hpp>

namespace cereal
{
    template <typename Archive>
    void CEREAL_SAVE_FUNCTION_NAME(Archive& ar, const cathedral::engine::scene& scene)
    {
        // Filter out editor nodes
        std::vector<cathedral::engine::scene_object*> root_nodes =
            scene.root_nodes()
            | std::views::transform(
                [&scene](const cathedral::engine::scene_object_id id) { return scene.object_repository().find(id); })
            | std::views::filter(
                [](const cathedral::engine::scene_object* child) { return !child->name().starts_with("__"); })
            | std::ranges::to<std::vector>();
        ar(make_nvp("root_nodes", root_nodes));
    }

    template <typename Archive>
    void CEREAL_LOAD_FUNCTION_NAME(Archive& ar, cathedral::engine::scene& scene)
    {
        std::vector<std::unique_ptr<cathedral::engine::scene_object>> nodes;
        ar(nodes);

        scene.load_objects(cathedral::MOVE(nodes));
    }
} // namespace cereal
