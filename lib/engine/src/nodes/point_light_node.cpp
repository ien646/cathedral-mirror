#include <cathedral/engine/nodes/point_light_node.hpp>

#include <cathedral/engine/nodes/camera3d_node.hpp>
#include <cathedral/engine/scene_object_repository.hpp>

#include <cathedral/engine/scene.hpp>
#include <cathedral/geometry/sphere.hpp>

namespace cathedral::engine
{
    CATHEDRAL_SCENE_OBJECT_IMPL(point_light_node);

    glm::vec3 point_light_node::position() const
    {
        return _data.position;
    }

    glm::vec3 point_light_node::color() const
    {
        return _data.color;
    }

    float point_light_node::intensity() const
    {
        return _data.intensity;
    }

    float point_light_node::range() const
    {
        return _data.range;
    }

    float point_light_node::falloff_coefficient() const
    {
        return _data.falloff_coefficient;
    }

    void point_light_node::set_position(const glm::vec3 pos)
    {
        set_local_position(pos);
        _data.position = world_position();
    }

    void point_light_node::set_color(const glm::vec3 color)
    {
        _data.color = color;
    }

    void point_light_node::set_intensity(const float intensity)
    {
        _data.intensity = intensity;
    }

    void point_light_node::set_range(const float range)
    {
        _data.range = range;
    }

    void point_light_node::set_falloff_coefficient(const float coefficient)
    {
        _data.falloff_coefficient = coefficient;
    }

    void point_light_node::tick(scene& scene, const double deltatime)
    {
        node::tick(scene, deltatime);
        if (_disabled)
        {
            return;
        }
        update_data(scene);
    }

    void point_light_node::editor_tick(scene& scene, const double deltatime)
    {
        node::editor_tick(scene, deltatime);
        if (_disabled || _disabled_in_editor)
        {
            return;
        }
        update_data(scene);
    }

    const point_light_data& point_light_node::data() const
    {
        return _data;
    }

    scene_object_id point_light_node::copy(const std::string& copy_name, const bool copy_children) const
    {
        auto node = std::make_unique<point_light_node>(copy_name, _parent_id, !_disabled);
        node::copy_properties_into(*node, copy_children);

        node->_data = _data;

        const auto id = node->id();

        _scene->object_repository().insert(MOVE(node));
        return id;
    }

    void point_light_node::update_data(scene& scene)
    {
        const scene_object_id main_camera_3d_id = scene.main_camera_3d();
        if (main_camera_3d_id == SCENE_OBJECT_NONE_ID)
        {
            return;
        }

        scene_object* obj = _scene->object_repository().find(main_camera_3d_id);
        if (obj == nullptr)
        {
            log_warning(
                "Scene has a main 3D camera id '{}' assigned but the corresponding object is missing from the scene",
                main_camera_3d_id);
            scene.set_main_camera_3d(SCENE_OBJECT_NONE_ID);
            return;
        }

        const auto* cam3d = dynamic_cast<camera3d_node*>(obj);
        if (cam3d == nullptr)
        {
            log_error("Scene main 3D camera with id '{}' has an invalid type", main_camera_3d_id);
            return;
        }

        const sphere s{ _data.position, _data.range };
        const frustum_planes& frustum = cam3d->camera().get_frustum_planes();
        if (is_sphere_inside_frustum(s, frustum))
        {
            _data.position = world_position();
            scene.set_frame_point_light(_data);
        }
    }

    template <>
    std::unique_ptr<point_light_node> construct_node<point_light_node>(std::string name, scene_object_id parent, bool enabled)
    {
        return std::make_unique<point_light_node>(MOVE(name), parent, enabled);
    }
} // namespace cathedral::engine