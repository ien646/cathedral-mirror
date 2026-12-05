#pragma once

#include <cathedral/engine/nodes/node.hpp>
#include <cathedral/project/serialization/engine/transform.hpp>
#include <cereal/access.hpp>
#include <cereal/types/polymorphic.hpp>

namespace cereal
{
    template <typename Archive>
    void CEREAL_SAVE_FUNCTION_NAME(Archive& ar, const cathedral::engine::node& node)
    {
        ar(make_nvp("scene_object", cereal::base_class<cathedral::engine::scene_object>(&node)));
        ar(make_nvp("transform", node.local_transform()));
    }

    template <typename Archive>
    void CEREAL_LOAD_FUNCTION_NAME(Archive& ar, cathedral::engine::node& node)
    {
        cathedral::engine::transform transform;

        ar(cereal::base_class<cathedral::engine::scene_object>(&node));
        ar(transform);

        node.set_local_transform(transform);
    }
} // namespace cereal

CEREAL_REGISTER_TYPE(cathedral::engine::node);
CEREAL_REGISTER_POLYMORPHIC_RELATION(cathedral::engine::scene_object, cathedral::engine::node);