#pragma once

#include <cathedral/engine/font.hpp>
#include <cathedral/engine/font_mode.hpp>
#include <cathedral/engine/nodes/bits/drawable_node.hpp>
#include <cathedral/engine/nodes/node.hpp>

namespace cathedral::engine
{
    class material;

    class text_node : public drawable_node
    {
    public:
        CATHEDRAL_SCENE_OBJECT_DECL(text_node);

        using drawable_node::drawable_node;

        void set_text(std::u32string text);
        const std::u32string& text() const;

        void set_font_name(std::optional<std::string> font_name);
        std::optional<std::string> font_name() const;

        void set_text_color(glm::vec3 text_color);
        glm::vec3 text_color() const;

        void set_horizontal_spacing(float horizontal_spacing);
        float horizontal_spacing() const;

        void set_mode(font_mode mode);
        font_mode mode() const;

        void tick_setup(scene& scene) override;

        std::unique_ptr<scene_object> copy(const std::string& name, bool copy_children) const override;

        static constexpr char typestr[] = "CE::text";

        constexpr node_type type() const override { return node_type::from_chars(typestr); }

    private:
        std::u32string _text = U"Lorem Ipsum";
        bool _needs_update_text_buffer = true;

        std::optional<std::string> _font_name;
        renderer_resource<std::shared_ptr<font>> _font;
        bool _font_needs_update = true;
        bool _color_needs_update = true;
        bool _horizontal_spacing_needs_update = true;

        glm::vec3 _text_color = glm::vec3(1.0F, 1.0F, 1.0F);
        float _horizontal_spacing = 2.0F;

        std::string _mat_name_mono;
        std::string _mat_name_var;
        font_mode _mode = font_mode::MONOSPACE;

        void render(scene& scene) override;

        void update_font(scene& scene);
        void update_text_buffer(const scene& scene);
        void init_materials(const scene& scene);
        void update_color();
        void update_horizontal_stride();
    };

    template <>
    std::unique_ptr<text_node> construct_node<text_node>(std::string name, scene_object* parent, bool enabled);
} // namespace cathedral::engine