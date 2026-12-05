#include <cathedral/engine/nodes/camera2d_node.hpp>

#include "cathedral/engine/scene_object_repository.hpp"

#include <cathedral/engine/scene.hpp>

namespace cathedral::engine
{
    CATHEDRAL_SCENE_OBJECT_IMPL(camera2d_node);

    void camera2d_node::tick(scene& scene, const double deltatime)
    {
        node::tick(scene, deltatime);
        if (_disabled)
        {
            return;
        }
        update_data(scene);
    }

    void camera2d_node::editor_tick(scene& scene, double deltatime)
    {
        node::editor_tick(scene, deltatime);
        if (_disabled || _disabled_in_editor)
        {
            return;
        }
        update_data(scene);
    }

    scene_object_id camera2d_node::copy(const std::string& copy_name, const bool copy_children) const
    {
        auto node = copy_camera_node<camera2d_node>(copy_name, copy_children);
        const auto id = node->id();
        _scene->object_repository().insert(MOVE(node));
        return id;
    }

    void camera2d_node::update_data(scene& scene)
    {
        const auto position = world_position();
        const auto rotation = world_rotation();

        if (position != _camera.position())
        {
            _camera.set_world_position(position);
        }
        if (rotation != _camera.rotation())
        {
            _camera.set_world_rotation(rotation);
        }

        const auto surf_size = scene.get_renderer().vkctx().get_surface_size();
        _camera.set_viewport_size({ surf_size.x, surf_size.y });

        if (_is_main_camera)
        {
            scene.update_uniform([&](scene_uniform_data& data) {
                data.projection2d = _camera.get_projection_matrix();
                data.view2d = _camera.get_view_matrix();
            });
        }
    }

    template <>
    std::unique_ptr<camera2d_node> construct_node<camera2d_node>(std::string name, scene_object_id parent, bool enabled)
    {
        return std::make_unique<camera2d_node>(MOVE(name), parent, enabled);
    }
} // namespace cathedral::engine