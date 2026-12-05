#include <cathedral/engine/scene_object_repository.hpp>

namespace cathedral::engine
{
    void scene_object_repository::insert(std::unique_ptr<scene_object> obj)
    {
        if (_objects.contains(obj->id()))
        {
            log_error("Attempt to insert a duplicate scene object");
            return;
        }
        _objects.emplace(obj->id(), std::move(obj));
    }

    void scene_object_repository::remove(const scene_object_id id)
    {
        if (!_objects.contains(id))
        {
            log_error("Attempt to remove a non registered scene object");
            return;
        }
        _objects.erase(id);
    }

    scene_object* scene_object_repository::find(const scene_object_id id) const
    {
        if (!_objects.contains(id))
        {
            return nullptr;
        }
        return _objects.at(id).get();
    }

    scene_object* scene_object_repository::find_by_name(std::string_view name) const
    {
        const auto it = std::ranges::find_if(_objects, [&](const auto& pair) { return pair.second->name() == name; });
        if (it == _objects.end())
        {
            return nullptr;
        }
        return it->second.get();
    }
} // namespace cathedral::engine