#pragma once

#include <cathedral/engine/camera.hpp>
#include <cathedral/engine/node_type.hpp>
#include <cathedral/engine/nodes/bits/camera_node.hpp>
#include <cathedral/engine/nodes/node.hpp>

namespace cathedral::engine
{
    class camera3d_node : public internal::camera_node_base<perspective_camera>
    {
    public:
        CATHEDRAL_SCENE_OBJECT_DECL(camera3d_node);

        using camera_node_base::camera_node_base;

        void tick(scene& scene, double deltatime) override;

        void editor_tick(scene& scene, double deltatime) override;

        std::unique_ptr<scene_object> copy(const std::string& copy_name, bool copy_children) const override;

        static constexpr char typestr[] = "CE::cam3";
        constexpr node_type type() const override { return node_type::from_chars(typestr); }

    private:
        void update_data(scene& scene);
    };

    template <>
    std::unique_ptr<camera3d_node> construct_node<camera3d_node>(std::string name, scene_object* parent, bool enabled);
} // namespace cathedral::engine