#pragma once

#include <cathedral/core.hpp>
#include <cathedral/engine/node_type.hpp>
#include <cathedral/engine/scene.hpp>
#include <cathedral/engine/scene_object_id.hpp>
#include <cathedral/engine/script.hpp>

#include <memory>
#include <vector>

namespace cathedral::engine
{
    class scene;

    template <typename T>
    std::unique_ptr<T> construct_node(std::string name, scene_object_id parent, bool enabled) = delete;

    template <typename T>
    constexpr node_type get_node_type()
    {
        return T{}.type();
    }

    namespace internal
    {
        void unsafe_set_scene_object_id(scene_object& obj, scene_object_id id);
    }

    class scene_object
    {
    public:
        constexpr scene_object() = default;
        explicit scene_object(std::string name, scene_object_id parent_id = SCENE_OBJECT_NONE_ID, bool enabled = true);
        virtual ~scene_object() = default;

        scene_object(const scene_object&) = delete;
        scene_object(scene_object&&) = default;

        scene_object& operator=(const scene_object&) = delete;
        scene_object& operator=(scene_object&&) = default;

        scene_object_id id() const { return _id; }

        void set_scene(scene* scene);
        scene* get_scene() const;

        EXPORT_SCRIPT const std::string& name() const { return _name; }

        EXPORT_SCRIPT void set_name(const std::string_view name) { _name = name; }

        EXPORT_SCRIPT bool has_parent() const;

        EXPORT_SCRIPT scene_object* parent() const;

        EXPORT_SCRIPT void set_parent(scene_object_id parent);

        EXPORT_SCRIPT scene_object_id create_child_node(const std::string& name, node_type type);

        template <typename T>
        T* create_child_node(std::string name)
        {
            auto node = construct_node<T>(MOVE(name), _id, true);
            node->set_scene(_scene);
            T* result = node.get();
            unsafe_add_child_node(MOVE(node));
            return result;
        }

        std::span<const scene_object_id> children() const { return _children_ids; }

        void set_children(std::flat_set<scene_object_id>&& children) { _children_ids = MOVE(children); }

        EXPORT_SCRIPT void remove_child(scene_object_id id);
        EXPORT_SCRIPT void remove_child(const std::string& name);

        EXPORT_SCRIPT std::string get_full_name(const std::string& separator) const;
        std::vector<scene_object*> get_node_branch();
        std::vector<const scene_object*> get_node_branch() const;

        EXPORT_SCRIPT void disable();
        EXPORT_SCRIPT void enable();
        EXPORT_SCRIPT void set_enabled(bool enabled);

        EXPORT_SCRIPT bool enabled() const { return !_disabled; }

        EXPORT_SCRIPT bool contains_child(const std::string& name) const;

        void orphan_child(scene_object_id child_id);
        void orphan_child(const std::string& name);

        EXPORT_SCRIPT bool is_editor_node() const;

        EXPORT_SCRIPT void set_disabled_in_editor_mode(bool disabled);
        EXPORT_SCRIPT bool disabled_in_editor_mode() const;

        void add_script(const std::shared_ptr<script>& script);
        EXPORT_SCRIPT void add_script(std::string name);
        void remove_script(size_t index);
        EXPORT_SCRIPT void remove_script(const std::string& name);
        const std::vector<std::shared_ptr<script>>& scripts() const;
        EXPORT_SCRIPT const std::vector<std::string>& script_names() const;

        virtual void tick_setup(scene& scene) = 0;
        virtual void tick(scene& scene, double deltatime) = 0;
        virtual void editor_tick(scene& scene, double deltatime) = 0;

        // NOTE: all nodes implementing this method MUST register themselves on the scene object repository
        virtual scene_object_id copy(const std::string& copy_name, bool copy_children) const = 0;

        virtual void dynamic_call(void* context) = 0;

        EXPORT_SCRIPT constexpr virtual node_type type() const = 0;

        friend class scene;
        friend void internal::unsafe_set_scene_object_id(scene_object& obj, scene_object_id id);

    protected:
        scene* _scene = nullptr;
        scene_object_id _id = SCENE_OBJECT_NONE_ID;
        scene_object_id _parent_id = SCENE_OBJECT_NONE_ID;
        std::string _name;
        std::flat_set<scene_object_id> _children_ids;
        bool _disabled = true;
        bool _disabled_in_editor = false;
        std::vector<std::string> _script_names;
        std::vector<std::shared_ptr<script>> _scripts;
        bool _initialized = false;

        void unsafe_add_child_object_ref(scene_object_id id);
        void unsafe_add_child_node(std::unique_ptr<scene_object>&& child);
        void unsafe_set_id(scene_object_id id);
    };
} // namespace cathedral::engine

#define CATHEDRAL_SCENE_OBJECT virtual void dynamic_call(void* ctx) override;

#define CATHEDRAL_SCENE_OBJECT_IMPL(T)                                                                                      \
    extern void scene_object_dyncall(T*, void*);                                                                            \
    void T::dynamic_call(void* context)                                                                                     \
    {                                                                                                                       \
        scene_object_dyncall(this, context);                                                                                \
    }
