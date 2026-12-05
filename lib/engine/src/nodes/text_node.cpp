#include <cathedral/engine/nodes/text_node.hpp>

#include <cathedral/engine/scene_object_repository.hpp>
#include <cathedral/engine/primitives/quad.hpp>
#include <cathedral/engine/scene.hpp>

#include <ranges>

#include <battery/embed.hpp>

namespace
{
    struct text_node_buffer_char
    {
        CATHEDRAL_ALIGNED_UNIFORM(glm::vec2, offset);
        CATHEDRAL_ALIGNED_UNIFORM(glm::vec2, size);
        CATHEDRAL_ALIGNED_UNIFORM(float, horizontal_advance);
        CATHEDRAL_ALIGNED_UNIFORM(float, left_bearing);
        CATHEDRAL_ALIGNED_UNIFORM(float, kerning);
        CATHEDRAL_ALIGNED_UNIFORM(uint32_t, charcode);
    };
} // namespace

namespace cathedral::engine
{
    CATHEDRAL_SCENE_OBJECT_IMPL(text_node);

    void text_node::set_text(std::u32string text)
    {
        _text = MOVE(text);
        _instance_count = static_cast<uint32_t>(_text.size());
        _needs_update_text_buffer = true;
    }

    const std::u32string& text_node::text() const
    {
        return _text;
    }

    void text_node::set_font_name(std::optional<std::string> font_name)
    {
        _font_name = MOVE(font_name);
        _font_needs_update = true;
        _needs_update_text_buffer = true;
    }

    std::optional<std::string> text_node::font_name() const
    {
        return _font_name;
    }

    void text_node::set_text_color(const glm::vec3 text_color)
    {
        _text_color = text_color;
        _color_needs_update = true;
    }

    glm::vec3 text_node::text_color() const
    {
        return _text_color;
    }

    void text_node::set_horizontal_spacing(const float horizontal_spacing)
    {
        _horizontal_spacing = horizontal_spacing;
        _horizontal_spacing_needs_update = true;
    }

    float text_node::horizontal_spacing() const
    {
        return _horizontal_spacing;
    }

    void text_node::set_mode(const font_mode mode)
    {
        _mode = mode;
        switch (mode)
        {
        case font_mode::MONOSPACE:
            set_material(_mat_name_mono);
            break;
        case font_mode::VARSPACE:
            set_material(_mat_name_var);
            break;
        default:
            CRITICAL_ERROR("Invalid font mode");
            break;
        }

        _needs_update_material = true;
        _needs_update_text_buffer = true;
        _font_needs_update = true;
        _color_needs_update = true;
        _horizontal_spacing_needs_update = true;
    }

    font_mode text_node::mode() const
    {
        return _mode;
    }

    void text_node::tick_setup(scene& scene)
    {
        drawable_node::tick_setup(scene);

        // Manually set the mesh to the default quad
        if (_mesh == nullptr)
        {
            _mesh = std::make_shared<mesh>(primitives::quad_mesh());
            _mesh_buffers =
                renderer_resource(scene.get_mesh_buffers("__cathedral_default_quad_mesh", *_mesh), &scene.get_renderer());
            _needs_update_mesh = false;
        }

        if (_material.expired())
        {
            init_materials(scene);
        }

        if (_font_needs_update)
        {
            update_font(scene);
        }

        if (_needs_update_text_buffer)
        {
            update_text_buffer(scene);
        }

        if (_color_needs_update)
        {
            update_color();
        }

        if (_horizontal_spacing_needs_update)
        {
            update_horizontal_stride();
        }

        _instance_count = static_cast<uint32_t>(_text.size());
    }

    scene_object_id text_node::copy(const std::string& name, const bool copy_children) const
    {
        auto result = copy_drawable<text_node>(name, copy_children);

        result->_text = _text;
        result->_font_name = _font_name;
        result->_text_color = _text_color;
        result->_horizontal_spacing = _horizontal_spacing;
        result->_mode = _mode;

        const auto id = result->id();
        _scene->object_repository().insert(MOVE(result));
        return id;
    }

    void text_node::render(scene& scene)
    {
        if (_disabled || (_disabled_in_editor && scene.in_editor_mode()))
        {
            return;
        }

        if (_material.expired())
        {
            if (_material_name.has_value())
            {
                _material = scene.load_material(*_material_name);
                _material_uid = _material.expired() ? std::numeric_limits<uint32_t>::max() : _material.lock()->uid();
                _needs_update_material = true;
            }
            else
            {
                _material = {};
                _material_uid = std::numeric_limits<uint32_t>::max();
                _needs_update_material = true;
            }
            // Avoid rendering the current frame, since modified material resources have to be
            // recreated (i.e. descriptors), and doing it mid frame is a no-no
            return;
        }

        if (!_font_name.has_value() || _font == nullptr)
        {
            return;
        }

        const auto material = _material.lock();

        update_bindings();

        if (_uniform_needs_update && !_uniform_data.empty())
        {
            scene.get_renderer().get_upload_queue().update_buffer(*_node_uniform_buffer, 0, _uniform_data);
            _uniform_needs_update = false;
        }

        auto& [vxbuff, ixbuff] = **_mesh_buffers;

        const auto cmdbuff_type = [&] {
            switch (material->domain())
            {
            case material_domain::OPAQUE:
                return render_domain::OPAQUE;
            case material_domain::TRANSPARENT:
                return render_domain::TRANSPARENT;
            case material_domain::OVERLAY:
                return render_domain::OVERLAY;
            default:
                CRITICAL_ERROR("Unhandled material definition domain");
            }
        }();

        const vk::CommandBuffer cmdbuff = scene.get_renderer().render_cmdbuff(cmdbuff_type);
        cmdbuff.bindPipeline(vk::PipelineBindPoint::eGraphics, material->pipeline().get());
        cmdbuff.bindDescriptorSets(
            vk::PipelineBindPoint::eGraphics,
            material->pipeline().pipeline_layout(),
            0,
            { scene.descriptor_set(), material->descriptor_set(), **_descriptor_set },
            {});
        cmdbuff.bindVertexBuffers(0, vxbuff.buffer(), { 0 });
        cmdbuff.bindIndexBuffer(ixbuff.buffer(), 0, vk::IndexType::eUint32);
        cmdbuff.drawIndexed(ixbuff.index_count(), _instance_count, 0, 0, 0);
    }

    void text_node::update_font(scene& scene)
    {
        if (!_font_name.has_value())
        {
            return;
        }

        _font = renderer_resource(scene.load_font(*_font_name), &scene.get_renderer());

        if (_material.expired())
        {
            return;
        }

        const auto& material = _material.lock();

        // -- Update font atlas --
        {
            const auto it = std::ranges::find_if(material->node_texture_bindings(), [](const auto& b) {
                return b.second == shader_node_texture_binding::TEXT_NODE_FONT_ATLAS;
            });

            if (it == material->node_texture_bindings().end())
            {
                log_warning(
                    "text_node font was set, but the currently assigned material has no binding for text node atlas "
                    "texture");
                return;
            }

            const auto& texture_name = it->first;
            const auto slot = material->get_node_texture_slot(texture_name);
            if (!slot.has_value())
            {
                log_error(
                    std::format(
                        "Unable to find texture slot index for text node atlas texture with name '{}'",
                        texture_name));
                return;
            }
            bind_node_texture_slot(scene.get_renderer(), (*_font)->atlas_texture(), *slot);
        }

        // -- Update atlas size --
        set_node_uniform_variable_value(
            "atlas_size",
            glm::uvec2{ (*_font)->atlas_texture()->image().width(), (*_font)->atlas_texture()->image().height() });

        // -- Update glyph size --
        set_node_uniform_variable_value("glyph_size", (*_font)->glyph_bbox_size());

        _font_needs_update = false;

        // Necessary to check for available nulled charcodes previously unavailable, or to null now non-existent ones
        _needs_update_text_buffer = true;
    }

    void text_node::update_text_buffer(const scene& scene)
    {
        if (_material.expired() || _font == nullptr)
        {
            return;
        }

        const auto& material = _material.lock();
        const auto it = std::ranges::find_if(material->node_buffer_bindings(), [](const auto& b) {
            return b.second == shader_node_buffer_binding::TEXT_NODE_BUFFER;
        });

        if (it == material->node_buffer_bindings().end())
        {
            log_warning("text_node text was set, but the currently assigned material has no binding for text node buffer");
            return;
        }

        const auto& binding_name = it->first;
        const auto binding_index = material->get_node_buffer_index(binding_name);

        if (!binding_index.has_value())
        {
            log_error("Unable to find binding index for text node buffer with name '{}'", binding_name);
            return;
        }

        std::vector<std::byte> buffer_data;
        buffer_data.reserve(_text.size() * sizeof(text_node_buffer_char));

        const auto& font = *_font;

        const size_t max_char_index = font->glyph_infos().size();

        for (size_t i = 0; i < _text.size(); ++i)
        {
            const char32_t ch = _text[i] >= max_char_index ? 0 : _text[i];

            text_node_buffer_char bch{};
            bch.charcode = static_cast<uint32_t>(ch);
            bch.offset = glm::vec2{ font->glyph_infos()[ch].offset } / glm::vec2{ font->glyph_bbox_size() };
            bch.size = glm::vec2{ font->glyph_infos()[ch].size } / glm::vec2{ font->glyph_bbox_size() };
            bch.horizontal_advance = font->glyph_infos()[ch].horizontal_advance / font->glyph_bbox_size().x;
            bch.left_bearing = font->glyph_infos()[ch].left_bearing / font->glyph_bbox_size().x;
            bch.kerning = i == 0 ? 0.0F : (font->get_char_kerning(_text[i - 1], ch)) / font->glyph_bbox_size().x;

            const auto view = std::as_bytes(std::span{ &bch, 1 });
            for (const auto& b : view)
            {
                buffer_data.push_back(b);
            }
        }

        set_storage_buffer_data(*binding_index, MOVE(buffer_data));
        update_storage_buffer(scene, *binding_index + STORAGE_BUFFER_FIRST_BINDING_INDEX);

        _needs_update_text_buffer = false;
    }

    void text_node::init_materials(const scene& scene)
    {
        _mat_name_mono = std::format("__cathedral_text_node_material:{}-{}", this->name(), "mono");
        _mat_name_var = std::format("__cathedral_text_node_material:{}-{}", this->name(), "var");

        if (scene.get_renderer().materials().contains(_mat_name_mono)
            && scene.get_renderer().materials().contains(_mat_name_var))
        {
            switch (_mode)
            {
            case font_mode::MONOSPACE:
                set_material(_mat_name_mono);
                break;
            case font_mode::VARSPACE:
                set_material(_mat_name_var);
                break;
            default:
                CRITICAL_ERROR("Unhandled text node font mode")
            }
            return;
        }

        const auto vx_shader_source_mono = b::embed<"engine/shaders/text_node/vertex_monospace.glsl">().str();
        const auto vx_shader_source_var = b::embed<"engine/shaders/text_node/vertex_varspace.glsl">().str();
        const auto fg_shader_source = b::embed<"engine/shaders/text_node/fragment.glsl">().str();

        material_args args_mono;
        args_mono.cull_backfaces = false;
        args_mono.domain = material_domain::TRANSPARENT;
        args_mono.flip_front_faces = false;
        args_mono.fragment_shader_source = fg_shader_source;
        args_mono.material_buffer_bindings = {};
        args_mono.material_texture_bindings = {};
        args_mono.material_uniform_bindings = {};
        args_mono.node_buffer_bindings = { { "text_buffer", shader_node_buffer_binding::TEXT_NODE_BUFFER } };
        args_mono.node_texture_bindings = { { "font_atlas", shader_node_texture_binding::TEXT_NODE_FONT_ATLAS } };
        args_mono.node_uniform_bindings = { { "node_model_matrix", shader_node_uniform_binding::NODE_MODEL_MATRIX } };
        args_mono.name = _mat_name_mono;
        args_mono.vertex_shader_source = vx_shader_source_mono;
        args_mono.wireframe = false;

        material_args args_var = args_mono;
        args_var.name = _mat_name_var;
        args_var.vertex_shader_source = vx_shader_source_var;

        std::ignore = scene.get_renderer().create_material(MOVE(args_mono));
        std::ignore = scene.get_renderer().create_material(MOVE(args_var));

        switch (_mode)
        {
        case font_mode::MONOSPACE:
            set_material(_mat_name_mono);
            break;
        case font_mode::VARSPACE:
            set_material(_mat_name_var);
            break;
        default:
            CRITICAL_ERROR("Unhandled text node font mode")
        }

        _needs_update_text_buffer = true;
        _font_needs_update = true;
        _color_needs_update = true;
        _horizontal_spacing_needs_update = true;
    }

    void text_node::update_color()
    {
        if (_material.expired())
        {
            return;
        }

        set_node_uniform_variable_value("text_color", _text_color);
        _color_needs_update = false;
    }

    void text_node::update_horizontal_stride()
    {
        if (_material.expired())
        {
            return;
        }

        set_node_uniform_variable_value("horizontal_stride", _horizontal_spacing);
        _horizontal_spacing_needs_update = false;
    }

    template <>
    std::unique_ptr<text_node> construct_node<text_node>(std::string name, scene_object_id parent_id, bool enabled)
    {
        return std::make_unique<text_node>(MOVE(name), parent_id, enabled);
    }
} // namespace cathedral::engine