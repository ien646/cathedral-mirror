#pragma once

#include <cathedral/core.hpp>
#include <cathedral/editor/settings.hpp>

FORWARD_CLASS(cathedral::engine, scene);
FORWARD_CLASS(cathedral::engine, scene_object);

namespace cathedral::editor
{
    class scene_tree
    {
    public:
        void tick(engine::scene& scene);

        const unordered_set<engine::scene_object*>& selected_nodes() const { return _selected_objects; }

        static constexpr auto WINDOW_ID = "Scene tree";

    private:
        engine::scene* _last_scene = nullptr;
        unordered_set<engine::scene_object*> _selected_objects;
        bool _open_context_menu_flag = false;

        bool _rename_mode = false;
        std::string _rename_buffer;

        bool _reparent_mode = false;

        engine::scene_object* _force_expand_node = nullptr;

        void draw_node(engine::scene& scene, engine::scene_object&);
        void context_menu(engine::scene& scene);

        void delete_selected_nodes(engine::scene& scene);

        void new_root_node_menu(engine::scene& scene);
        void new_child_node_menu();

        void duplicate_selected_objects(engine::scene& scene);
    };
} // namespace cathedral::editor