#pragma once

#include <cathedral/engine/scene_object.hpp>

#include <cathedral/engine/scene.hpp>

#include <cereal/types/memory.hpp>
#include <cereal/types/vector.hpp>

namespace cereal
{
    template <typename Archive>
    void CEREAL_SAVE_FUNCTION_NAME(Archive& ar, const cathedral::engine::scene_object& object)
    {
        ar(make_nvp("id", object.id()));
        ar(make_nvp("type", std::string{ object.type().string_view() }));
        ar(make_nvp("name", object.name()));
        ar(make_nvp("enabled", object.enabled()));
        ar(make_nvp("parent", object.parent()->id()));
        ar(make_nvp("scripts", object.script_names()));
        ar(make_nvp("children", std::vector(object.children().begin(), object.children().end())));
    }

    template <typename Archive>
    void CEREAL_LOAD_FUNCTION_NAME(Archive& ar, cathedral::engine::scene_object& object)
    {
        cathedral::engine::scene_object_id id;
        ar(id);

        std::string type;
        ar(type);

        std::string name;
        ar(name);

        bool enabled;
        ar(enabled);

        cathedral::engine::scene_object_id parent_id;
        ar(parent_id);

        std::vector<std::string> script_names;
        ar(script_names);

        std::vector<cathedral::engine::scene_object_id> children_ids;
        ar(children_ids);
        std::flat_set<cathedral::engine::scene_object_id> children(children_ids.begin(), children_ids.end());

        cathedral::engine::internal::unsafe_set_scene_object_id(object, id);
        object.set_name(name);
        object.set_enabled(enabled);
        object.set_parent(parent_id);
        for (const auto& script : script_names)
        {
            object.add_script(script);
        }
        object.set_children(cathedral::MOVE(children));
    }
} // namespace cereal

CEREAL_REGISTER_TYPE(cathedral::engine::scene_object);