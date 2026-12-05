#include <cathedral/engine/scene_object.hpp>

#include "cathedral/engine/scene.hpp"
#include "cathedral/engine/scene_object_repository.hpp"

#include <cathedral/engine/node_factory.hpp>
#include <cathedral/engine/node_type.hpp>
#include <cathedral/engine/nodes/text_node.hpp>

#include <ien/algorithm.hpp>

#include <algorithm>
#include <atomic>

namespace cathedral::engine
{
    namespace
    {
        std::atomic_uint32_t uid_counter = 0;
    }

    void internal::unsafe_set_scene_object_id(scene_object& obj, const scene_object_id id)
    {
        obj.unsafe_set_id(id);
    }

    scene_object::scene_object(std::string name, const scene_object_id parent_id, const bool enabled)
        : _id(uid_counter++)
        , _parent_id(parent_id)
        , _name(MOVE(name))
        , _disabled(!enabled)
    {
    }

    std::string scene_object::get_full_name(const std::string& separator) const
    {
        std::string result;
        const std::vector<const scene_object*> branch = get_node_branch();
        for (size_t i = 0; i < branch.size(); ++i)
        {
            result += branch[i]->name();
            if (i < branch.size() - 1)
            {
                result += separator;
            }
        }
        return result;
    }

    std::vector<scene_object*> scene_object::get_node_branch()
    {
        std::vector<scene_object*> result;
        result.push_back(this);

        auto* current_node = this;
        while (current_node->has_parent())
        {
            current_node = current_node->parent();
            result.push_back(current_node);
        }

        std::ranges::reverse(result);
        return result;
    }

    std::vector<const scene_object*> scene_object::get_node_branch() const
    {
        std::vector<const scene_object*> result;
        result.push_back(this);

        const auto* current_node = this;
        while (current_node->has_parent())
        {
            current_node = current_node->parent();
            result.push_back(current_node);
        }

        std::ranges::reverse(result);
        return result;
    }

    void scene_object::set_scene(scene* scene)
    {
        _scene = scene;
    }

    scene* scene_object::get_scene() const
    {
        return _scene;
    }

    bool scene_object::has_parent() const
    {
        return _parent_id != SCENE_OBJECT_NONE_ID;
    }

    scene_object* scene_object::parent() const
    {
        if (_parent_id == SCENE_OBJECT_NONE_ID)
        {
            return nullptr;
        }
        return _scene->object_repository().find(_parent_id);
    }

    void scene_object::set_parent(const scene_object_id parent)
    {
        if (_parent_id != SCENE_OBJECT_NONE_ID)
        {
            // Erase child id from parent directly
            const auto it = std::ranges::find(this->parent()->_children_ids, _id);
            if (it != this->parent()->_children_ids.end())
            {
                this->parent()->_children_ids.erase(it);
            }
        }
        _parent_id = parent;
    }

    scene_object_id scene_object::create_child_node(const std::string& name, const node_type type)
    {
        auto snode = construct_node(type);
        snode->set_scene(_scene);
        snode->set_name(name);

        const scene_object_id result = snode->id();
        _scene->object_repository().insert(MOVE(snode));
        _children_ids.emplace(result);
        return result;
    }

    void scene_object::remove_child(const scene_object_id id)
    {
        const auto it = std::ranges::find(_children_ids, id);
        if (it == _children_ids.end())
        {
            log_warning("Attempt to remove child with id '{}', but it is not a child of '{}'", id, _id);
            return;
        }
        _scene->object_repository().remove(*it);
        _children_ids.erase(it);
    }

    void scene_object::remove_child(const std::string& name)
    {
        const auto it = std::ranges::find_if(_children_ids, [this, &name](const scene_object_id node_id) {
            return _scene->object_repository().find(node_id)->name() == name;
        });

        _scene->object_repository().remove(*it);
        CRITICAL_CHECK(it != _children_ids.end(), "Child node not found");
        _children_ids.erase(*it);
    }

    void scene_object::disable()
    {
        _disabled = true;
    }

    void scene_object::enable()
    {
        _disabled = false;
    }

    void scene_object::set_enabled(const bool enabled)
    {
        _disabled = !enabled;
    }

    bool scene_object::contains_child(const std::string& name) const
    {
        return std::ranges::find_if(
                   _children_ids,
                   [this, &name](const auto child_id) {
                       auto* obj = _scene->object_repository().find(child_id);
                       return obj->name() == name;
                   })
               != _children_ids.end();
    }

    void scene_object::orphan_child(scene_object_id child_id)
    {
        if (!_children_ids.contains(child_id))
        {
            log_error("Attempt to orphan non existent child '{}'", child_id);
            return;
        }

        auto* child = _scene->object_repository().find(child_id);
        child->_parent_id = SCENE_OBJECT_NONE_ID;
        _children_ids.erase(child_id);
    }

    void scene_object::orphan_child(const std::string& name)
    {
        const auto it = std::ranges::find_if(_children_ids, [this, &name](const scene_object_id child_id) {
            return _scene->object_repository().find(child_id)->name() == name;
        });
        if (it == _children_ids.end())
        {
            log_error("Attempt to orphan non existent child '{}'", name);
            return;
        }
        scene_object* obj = _scene->object_repository().find(*it);
        obj->_parent_id = SCENE_OBJECT_NONE_ID;
        _children_ids.erase(it);
    }

    bool scene_object::is_editor_node() const
    {
        return _name.starts_with("__");
    }

    void scene_object::set_disabled_in_editor_mode(const bool disabled)
    {
        _disabled_in_editor = disabled;
    }

    bool scene_object::disabled_in_editor_mode() const
    {
        return _disabled_in_editor;
    }

    void scene_object::add_script(const std::shared_ptr<script>& script)
    {
        _script_names.push_back(script->name());
        _scripts.push_back(script);
    }

    void scene_object::add_script(std::string name)
    {
        _script_names.push_back(MOVE(name));
        _scripts.push_back(nullptr);
    }

    void scene_object::remove_script(const size_t index)
    {
        CRITICAL_CHECK(_scripts.size() > index, "Script index out of range");
        _scripts.erase(_scripts.begin() + static_cast<uint32_t>(index));
        _script_names.erase(_script_names.begin() + static_cast<uint32_t>(index));
    }

    void scene_object::remove_script(const std::string& name)
    {
        const auto it = std::ranges::find(_script_names, name);
        if (it != _script_names.end())
        {
            const auto index = std::distance(_script_names.begin(), it);
            _script_names.erase(it);
            _scripts.erase(_scripts.begin() + index);
        }
    }

    const std::vector<std::shared_ptr<script>>& scene_object::scripts() const
    {
        return _scripts;
    }

    const std::vector<std::string>& scene_object::script_names() const
    {
        return _script_names;
    }

    void scene_object::unsafe_add_child_object_ref(const scene_object_id id)
    {
        _children_ids.emplace(id);
    }

    void scene_object::unsafe_add_child_node(std::unique_ptr<scene_object>&& child)
    {
        _children_ids.emplace(child->id());
        _scene->object_repository().insert(MOVE(child));
    }

    void scene_object::unsafe_set_id(const scene_object_id id)
    {
        _id = id;
    }
} // namespace cathedral::engine