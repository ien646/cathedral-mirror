#pragma once

#include <cathedral/engine/material.hpp>
#include <cathedral/engine/nodes/bits/drawable_node.hpp>
#include <cathedral/engine/nodes/node.hpp>

namespace cathedral::engine
{
    class material;

    constexpr auto MESH3D_NODE_TYPESTR = "mesh3d_node";

    class mesh3d_node final : public drawable_node
    {
    public:
        CATHEDRAL_SCENE_OBJECT_DECL(mesh3d_node);

        using drawable_node::drawable_node;
        using drawable_node::set_material;
        using drawable_node::set_mesh;

        std::unique_ptr<scene_object> copy(const std::string& name, bool copy_children) const override;

        static constexpr char typestr[] = "CE::msh3";
        constexpr node_type type() const override { return node_type::from_chars(typestr); }

    protected:
        void render(scene& scene) override;
    };

    template <>
    std::unique_ptr<mesh3d_node> construct_node<mesh3d_node>(std::string name, scene_object* parent, bool enabled);
} // namespace cathedral::engine