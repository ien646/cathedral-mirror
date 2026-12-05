#include <cathedral/editor/editor_window/scene_tree.hpp>

#include "cathedral/engine/scene_object_id.hpp"

#include <cathedral/engine/nodes/camera2d_node.hpp>
#include <cathedral/engine/nodes/camera3d_node.hpp>
#include <cathedral/engine/nodes/directional_light_node.hpp>
#include <cathedral/engine/nodes/mesh3d_node.hpp>
#include <cathedral/engine/nodes/point_light_node.hpp>
#include <cathedral/engine/nodes/text_node.hpp>
#include <cathedral/engine/scene_object_repository.hpp>

#include <cathedral/engine/scene.hpp>

#include <imgui.h>

#include <ranges>

namespace cathedral::editor
{
    void scene_tree::tick(engine::scene& scene)
    {
        if (_last_scene != &scene)
        {
            _last_scene = &scene;

            _selected_objects.clear();
            _open_context_menu_flag = false;
            _rename_mode = false;
            _reparent_mode = false;
        }

        context_menu(scene);

        ImGui::Begin(WINDOW_ID);
        {
            // Keep local copy of node pointers to avoid iterator invalidation
            const auto nodes = scene.root_nodes()
                               | std::views::transform(
                                   [&](const engine::scene_object_id id) { return scene.object_repository().find(id); })
                               | std::ranges::to<std::vector<engine::scene_object*>>();

            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
            for (const auto& node : nodes)
            {
                draw_node(scene, *node);
            }
            ImGui::PopStyleVar();

            if (!_open_context_menu_flag && ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
            {
                _selected_objects.clear();
                _open_context_menu_flag = true;
            }
        }
        ImGui::End();

        if (ImGui::IsKeyPressed(ImGuiKey_F2) && _selected_objects.size() == 1)
        {
            _rename_mode = true;
            _rename_buffer = (*_selected_objects.begin())->name();
            _rename_buffer.resize(256, 0);
        }
    }

    void scene_tree::draw_node(engine::scene& scene, engine::scene_object& node)
    {
        if (_rename_mode)
        {
            if (_selected_objects.empty())
            {
                log_error("Attempt to rename node without node selection");
                _rename_mode = false;
            }
            if (_selected_objects.size() > 1)
            {
                log_error("Attempt to rename with multiple nodes selected");
                _rename_mode = false;
            }
        }

        if (_reparent_mode)
        {
            if (_selected_objects.empty())
            {
                log_error("Attempt to reparent node without node selection");
                _reparent_mode = false;
            }
        }

        const bool rename = _rename_mode && _selected_objects.size() == 1 && _selected_objects.contains(&node);

        const std::string id = (rename ? "##" + node.name() : node.name()) + "_" + std::to_string(node.id());

        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_DrawLinesFull
                                   | ImGuiTreeNodeFlags_OpenOnDoubleClick
                                   | ImGuiTreeNodeFlags_OpenOnArrow
                                   | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (node.children().empty())
        {
            flags |= ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_Leaf;
        }
        if (_selected_objects.contains(&node) && !rename)
        {
            flags |= ImGuiTreeNodeFlags_Selected;
        }

        if (_reparent_mode && _selected_objects.contains(&node))
        {
            ImGui::BeginDisabled();
        }
        if (&node == _force_expand_node)
        {
            _force_expand_node = nullptr;
            ImGui::SetNextItemOpen(true);
        }
        const bool node_open = ImGui::TreeNodeEx(id.c_str(), flags);
        if (_reparent_mode && _selected_objects.contains(&node))
        {
            ImGui::EndDisabled();
        }

        const bool node_clicked_left = ImGui::IsItemClicked(ImGuiMouseButton_Left);
        const bool node_clicked_right = ImGui::IsItemClicked(ImGuiMouseButton_Right);
        const bool ctrl_clicked = ImGui::IsKeyDown(ImGuiKey_LeftCtrl) || ImGui::IsKeyDown(ImGuiKey_RightCtrl);

        if (rename)
        {
            ImGui::SameLine();
            ImGui::SetKeyboardFocusHere();

            ImGui::PushStyleVarY(ImGuiStyleVar_FramePadding, 0);
            ImGui::InputText("##scene_tree_rename_input", _rename_buffer.data(), _rename_buffer.size());
            ImGui::PopStyleVar();

            if (ImGui::IsItemDeactivatedAfterEdit())
            {
                _rename_buffer = _rename_buffer.c_str();
                auto target_name = _rename_buffer;
                size_t attempts = 0;
                while (scene.get_object_sibling(node.id(), target_name))
                {
                    ++attempts;
                    target_name = _rename_buffer.c_str() + std::format("({})", attempts);
                }
                node.set_name(target_name);
                _rename_mode = false;

                _selected_objects.clear();
                _selected_objects.emplace(&node);
            }
            else if (ImGui::IsItemDeactivated())
            {
                _rename_mode = false;
            }
        }

        if (_reparent_mode && node_clicked_left && !_selected_objects.contains(&node))
        {
            for (auto& selected_node : _selected_objects)
            {
                scene.reparent_object(selected_node->id(), node.id());
            }
            _reparent_mode = false;
        }

        if (node_open)
        {
            for (const auto child_id : node.children())
            {
                auto* child = scene.object_repository().find(child_id);
                if (child == nullptr)
                {
                    node.remove_child(child_id);
                    return;
                }
                draw_node(scene, *child);
            }
            ImGui::TreePop();
        }

        if (node_clicked_left)
        {
            if (ctrl_clicked && _selected_objects.contains(&node))
            {
                _selected_objects.erase(&node);
            }
            else
            {
                if (!ctrl_clicked)
                {
                    _selected_objects.clear();
                }
                _selected_objects.insert(&node);
            }
        }

        if (node_clicked_right)
        {
            if (!_selected_objects.contains(&node))
            {
                if (!ctrl_clicked)
                {
                    _selected_objects.clear();
                }
                _selected_objects.insert(&node);
            }
            _open_context_menu_flag = true;
        }
    }

    void scene_tree::context_menu(engine::scene& scene)
    {
        if (_open_context_menu_flag)
        {
            _open_context_menu_flag = false;
            ImGui::OpenPopup("##scene_tree_context_menu");
            ImGui::SetNextWindowPos(ImGui::GetMousePos());
        }

        if (ImGui::BeginPopup("##scene_tree_context_menu"))
        {
            if (_selected_objects.empty())
            {
                new_root_node_menu(scene);
            }
            else if (_selected_objects.size() == 1)
            {
                new_child_node_menu();

                if (ImGui::Selectable("Rename"))
                {
                    _rename_mode = true;
                    _rename_buffer = (*_selected_objects.begin())->name();
                    _rename_buffer.resize(256, 0);
                }
                if (ImGui::Selectable("Reparent"))
                {
                    _reparent_mode = true;
                }
                if (ImGui::Selectable("Duplicate"))
                {
                    duplicate_selected_objects(scene);
                }
                if (ImGui::Selectable("Make root"))
                {
                    scene.reparent_object((*_selected_objects.begin())->id(), engine::SCENE_OBJECT_NONE_ID);
                }
                if (ImGui::Selectable("Delete"))
                {
                    delete_selected_nodes(scene);
                }
            }
            else if (_selected_objects.size() > 1)
            {
                if (ImGui::Selectable("Reparent"))
                {
                    _reparent_mode = true;
                }
                if (ImGui::Selectable("Duplicate"))
                {
                    duplicate_selected_objects(scene);
                }
                if (ImGui::Selectable("Make root"))
                {
                    for (const auto* selected_obj : _selected_objects)
                    {
                        scene.reparent_object(selected_obj->id(), engine::SCENE_OBJECT_NONE_ID);
                    }
                }
                if (ImGui::Selectable("Delete"))
                {
                    delete_selected_nodes(scene);
                }
            }
            ImGui::EndPopup();
        }
    }

    void scene_tree::delete_selected_nodes(engine::scene& scene)
    {
        for (const auto* object : _selected_objects)
        {
            if (object->has_parent())
            {
                object->parent()->remove_child(object->name());
            }
            else
            {
                scene.remove_root_object(object->name());
            }
        }
        _selected_objects.clear();
    }

    void scene_tree::new_root_node_menu(engine::scene& scene)
    {
        const auto get_available_name = [&] {
            std::string target_name = "new node";
            size_t attempts = 0;
            while (scene.find_object(target_name) != engine::SCENE_OBJECT_NONE_ID)
            {
                target_name = std::format("new node ({})", ++attempts);
            }
            return target_name;
        };

        engine::scene_object* created_node = nullptr;

        if (ImGui::BeginMenu("New root node"))
        {
            if (ImGui::MenuItem("Camera2D"))
            {
                created_node = scene.add_root_object<engine::camera2d_node>(get_available_name());
            }
            if (ImGui::MenuItem("Camera3D"))
            {
                created_node = scene.add_root_object<engine::camera3d_node>(get_available_name());
            }
            if (ImGui::MenuItem("Directional Light"))
            {
                created_node = scene.add_root_object<engine::directional_light_node>(get_available_name());
            }
            if (ImGui::MenuItem("Node"))
            {
                created_node = scene.add_root_object<engine::node>(get_available_name());
            }
            if (ImGui::MenuItem("Mesh3D"))
            {
                created_node = scene.add_root_object<engine::mesh3d_node>(get_available_name());
            }
            if (ImGui::MenuItem("Point Light"))
            {
                created_node = scene.add_root_object<engine::point_light_node>(get_available_name());
            }
            if (ImGui::MenuItem("Text"))
            {
                created_node = scene.add_root_object<engine::text_node>(get_available_name());
            }
            ImGui::EndMenu();
        }

        if (created_node != nullptr)
        {
            _selected_objects.clear();
            _selected_objects.insert(created_node);

            _rename_buffer = created_node->name();
            _rename_buffer.resize(256, 0);
            _rename_mode = true;
        }
    }

    void scene_tree::new_child_node_menu()
    {
        auto* selected_node = *_selected_objects.begin();

        const auto get_available_name = [&] {
            std::string target_name = "new node";
            size_t attempts = 0;
            while (selected_node->contains_child(target_name))
            {
                target_name = std::format("new node ({})", ++attempts);
            }
            return target_name;
        };

        engine::scene_object* created_node = nullptr;

        if (ImGui::BeginMenu("New child node"))
        {
            if (ImGui::MenuItem("Camera2D"))
            {
                created_node = selected_node->create_child_node<engine::camera2d_node>(get_available_name());
            }
            if (ImGui::MenuItem("Camera3D"))
            {
                created_node = selected_node->create_child_node<engine::camera3d_node>(get_available_name());
            }
            if (ImGui::MenuItem("Directional Light"))
            {
                created_node = selected_node->create_child_node<engine::directional_light_node>(get_available_name());
            }
            if (ImGui::MenuItem("Node"))
            {
                created_node = selected_node->create_child_node<engine::node>(get_available_name());
            }
            if (ImGui::MenuItem("Mesh3D"))
            {
                created_node = selected_node->create_child_node<engine::mesh3d_node>(get_available_name());
            }
            if (ImGui::MenuItem("Point Light"))
            {
                created_node = selected_node->create_child_node<engine::point_light_node>(get_available_name());
            }
            if (ImGui::MenuItem("Text"))
            {
                created_node = selected_node->create_child_node<engine::text_node>(get_available_name());
            }
            ImGui::EndMenu();
        }

        if (created_node != nullptr)
        {
            created_node->set_scene(_last_scene);

            _selected_objects.clear();
            _selected_objects.insert(created_node);

            _rename_buffer = created_node->name();
            _rename_buffer.resize(256, 0);
            _rename_mode = true;

            _force_expand_node = created_node->parent();
        }
    }

    void scene_tree::duplicate_selected_objects(engine::scene& scene)
    {
        const auto get_available_root_name = [&](const engine::scene_object* node) {
            std::string target_name = node->name();
            size_t attempts = 0;
            while (scene.find_object(target_name) != engine::SCENE_OBJECT_NONE_ID)
            {
                target_name = std::format("{} ({})", node->name(), ++attempts);
            }
            return target_name;
        };

        const auto get_available_child_name = [&](const engine::scene_object* node, const engine::scene_object* parent) {
            std::string target_name = node->name();
            size_t attempts = 0;
            while (parent->contains_child(target_name))
            {
                target_name = std::format("{} ({})", node->name(), ++attempts);
            }
            return target_name;
        };

        for (const auto* node : _selected_objects)
        {
            const auto name = node->has_parent() ? get_available_child_name(node, node->parent())
                                                 : get_available_root_name(node);
            const auto copy_id = node->copy(name, true);
            if (node->has_parent())
            {
                scene.reparent_object(copy_id, node->parent()->id());
            }
            else
            {
                scene.reparent_object(copy_id, engine::SCENE_OBJECT_NONE_ID);
            }
        }
    }
} // namespace cathedral::editor