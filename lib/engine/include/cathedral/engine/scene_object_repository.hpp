#pragma once

#include <cathedral/core.hpp>
#include <cathedral/engine/scene_object.hpp>

#include <flat_map>

namespace cathedral::engine
{
    class scene_object_repository
    {
    public:
        void insert(std::unique_ptr<scene_object> obj);
        void remove(scene_object_id id);
        scene_object* find(scene_object_id id) const;

        template <typename T>
        T* find(const scene_object_id id) const
        {
            return dynamic_cast<T*>(find(id));
        }

        scene_object* find_by_name(std::string_view name) const;

    private:
        std::flat_map<scene_object_id, std::unique_ptr<scene_object>> _objects;
    };
} // namespace cathedral::engine