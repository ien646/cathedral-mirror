#pragma once

#include <cathedral/engine/camera.hpp>
#include <cathedral/engine/node_type.hpp>
#include <cathedral/engine/nodes/bits/camera_node.hpp>

namespace cathedral::engine
{
    class camera2d_node : public internal::camera_node_base<orthographic_camera>
    {
    public:
        CATHEDRAL_SCENE_OBJECT_DECL(camera2d_node);

        using camera_node_base::camera_node_base;

        void tick(scene& scene, double deltatime) override;

        void editor_tick(scene& scene, double deltatime) override;

        std::unique_ptr<scene_object> copy(const std::string& copy_name, bool copy_children) const override;

        static constexpr char typestr[] = "CE::cam2";
        constexpr node_type type() const override { return node_type::from_chars(typestr); }

    private:
        void update_data(scene& scene);
    };

    template <>
    std::unique_ptr<camera2d_node> construct_node<camera2d_node>(std::string name, scene_object* parent, bool enabled);
} // namespace cathedral::engine