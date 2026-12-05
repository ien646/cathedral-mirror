#include "cathedral/gfx/check.hpp"

#include <cathedral/engine/nodes/bits/drawable_node.hpp>

#include <cathedral/engine/scene.hpp>

namespace cathedral::engine
{
    void drawable_node::set_mesh(std::optional<std::string> name)
    {
        if ((_mesh_name.has_value() != name.has_value()) || (name.has_value() && (_mesh_name.value() != name.value())))
        {
            _mesh_name = MOVE(name);
            _needs_update_mesh = true;
        }
    }

    void drawable_node::set_mesh(std::shared_ptr<mesh_buffer> mesh_buffer, renderer* renderer)
    {
        _mesh_buffers = renderer_resource(MOVE(mesh_buffer), renderer);
        _mesh_name = std::nullopt;
        _needs_update_mesh = false;
    }

    void drawable_node::set_material(std::optional<std::string> name)
    {
        if (!name.has_value())
        {
            _material_name = std::nullopt;
            return;
        }

        _texture_slots.clear();
        _texture_names.clear();
        _material_name = MOVE(name);
        _needs_update_material = true;
    }

    void drawable_node::bind_node_texture_slot(const std::string& texture_name, uint32_t slot)
    {
        if (slot >= _texture_names.size())
        {
            _texture_names.resize(slot + 1, DEFAULT_TEXTURE_NAME);
        }
        _texture_names[slot] = texture_name;
        _needs_update_textures = true;
    }

    void drawable_node::bind_node_texture_slot(const renderer& rend, const std::shared_ptr<texture>& tex, const uint32_t slot)
    {
        if (_material.expired())
        {
            _queued_texture_updates.emplace(slot, tex->name());
            return;
        }

        vk::DescriptorImageInfo info;
        info.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
        info.imageView = tex->imageview();
        info.sampler = tex->sampler().get_sampler();

        vk::WriteDescriptorSet write;
        write.pImageInfo = &info;
        write.descriptorCount = 1;
        write.descriptorType = vk::DescriptorType::eCombinedImageSampler;
        write.dstArrayElement = slot;
        write.dstBinding = 1;
        write.dstSet = **_descriptor_set;
        write.pTexelBufferView = nullptr;

        rend.vkctx().device().updateDescriptorSets(write, {});

        if (slot >= _texture_slots.size())
        {
            _texture_slots.resize(slot + 1);
        }
        _texture_slots[slot] = tex;

        if (slot >= _texture_names.size())
        {
            _texture_names.resize(slot + 1, DEFAULT_TEXTURE_NAME);
        }
        _texture_names[slot] = tex->name();
    }

    void drawable_node::tick_setup(scene& scene)
    {
        node::tick_setup(scene);

        if (_needs_update_material || (!_material.expired() && (_material.lock()->uid() != _material_uid)))
        {
            update_material(scene);
        }

        if (_needs_update_textures)
        {
            update_textures(scene);
        }

        for (uint32_t i = 0; i < _needs_update_buffers.size(); ++i)
        {
            if (_needs_update_buffers[i])
            {
                update_storage_buffer(scene, STORAGE_BUFFER_FIRST_BINDING_INDEX + i);
                _needs_update_buffers[i] = false;
            }
        }
    }

    void drawable_node::tick(scene& scene, const double deltatime)
    {
        node::tick(scene, deltatime);

        for (const auto& [name, value] : _queued_uniform_updates)
        {
            std::visit([&](auto&& visited_value) { set_node_uniform_variable_value(name, visited_value); }, value);
        }

        for (const auto& [slot, name] : _queued_texture_updates)
        {
            bind_node_texture_slot(name, slot);
        }

        render(scene);
    }

    void drawable_node::editor_tick(scene& scene, const double deltatime)
    {
        node::editor_tick(scene, deltatime);
        render(scene);
    }

    void drawable_node::update_uniform(const std::function<void(std::span<std::byte>&)>& func)
    {
        if (_uniform_data.empty())
        {
            return;
        }

        const auto previous_data = _uniform_data;
        auto span = std::span{ _uniform_data.data(), _uniform_data.size() };
        func(span);
        if (previous_data != _uniform_data)
        {
            _uniform_needs_update = true;
        }
    }

    void drawable_node::set_storage_buffer_data(const uint32_t binding_index, std::vector<std::byte> data)
    {
        CRITICAL_CHECK(binding_index < _node_storage_buffers.size(), "Node storage buffer binding index out of range");

        _node_storage_buffers_data[binding_index] = MOVE(data);
        _needs_update_buffers[binding_index] = true;
    }

    gfx::shader_data_value drawable_node::get_node_uniform_variable_value(
        const std::string& name,
        const gfx::shader_data_type type) const
    {
        switch (type)
        {
        case gfx::shader_data_type::BOOL:
            return get_node_uniform_variable_value<bool>(name);
        case gfx::shader_data_type::INT:
            return get_node_uniform_variable_value<int32_t>(name);
        case gfx::shader_data_type::UINT:
            return get_node_uniform_variable_value<uint32_t>(name);
        case gfx::shader_data_type::FLOAT:
            return get_node_uniform_variable_value<float>(name);
        case gfx::shader_data_type::DOUBLE:
            return get_node_uniform_variable_value<double>(name);
        case gfx::shader_data_type::BVEC2:
            return get_node_uniform_variable_value<glm::bvec2>(name);
        case gfx::shader_data_type::BVEC3:
            return get_node_uniform_variable_value<glm::bvec3>(name);
        case gfx::shader_data_type::BVEC4:
            return get_node_uniform_variable_value<glm::bvec4>(name);
        case gfx::shader_data_type::IVEC2:
            return get_node_uniform_variable_value<glm::ivec2>(name);
        case gfx::shader_data_type::IVEC3:
            return get_node_uniform_variable_value<glm::ivec3>(name);
        case gfx::shader_data_type::IVEC4:
            return get_node_uniform_variable_value<glm::ivec4>(name);
        case gfx::shader_data_type::VEC2:
            return get_node_uniform_variable_value<glm::vec2>(name);
        case gfx::shader_data_type::VEC3:
            return get_node_uniform_variable_value<glm::vec3>(name);
        case gfx::shader_data_type::VEC4:
            return get_node_uniform_variable_value<glm::vec4>(name);
        case gfx::shader_data_type::UVEC2:
            return get_node_uniform_variable_value<glm::uvec2>(name);
        case gfx::shader_data_type::UVEC3:
            return get_node_uniform_variable_value<glm::uvec3>(name);
        case gfx::shader_data_type::UVEC4:
            return get_node_uniform_variable_value<glm::uvec4>(name);
        case gfx::shader_data_type::DVEC2:
            return get_node_uniform_variable_value<glm::dvec2>(name);
        case gfx::shader_data_type::DVEC3:
            return get_node_uniform_variable_value<glm::dvec3>(name);
        case gfx::shader_data_type::DVEC4:
            return get_node_uniform_variable_value<glm::dvec4>(name);
        case gfx::shader_data_type::MAT2X2:
            return get_node_uniform_variable_value<glm::mat2x2>(name);
        case gfx::shader_data_type::MAT2X3:
            return get_node_uniform_variable_value<glm::mat2x3>(name);
        case gfx::shader_data_type::MAT2X4:
            return get_node_uniform_variable_value<glm::mat2x4>(name);
        case gfx::shader_data_type::MAT3X2:
            return get_node_uniform_variable_value<glm::mat3x2>(name);
        case gfx::shader_data_type::MAT3X3:
            return get_node_uniform_variable_value<glm::mat3x3>(name);
        case gfx::shader_data_type::MAT3X4:
            return get_node_uniform_variable_value<glm::mat3x4>(name);
        case gfx::shader_data_type::MAT4X2:
            return get_node_uniform_variable_value<glm::mat4x2>(name);
        case gfx::shader_data_type::MAT4X3:
            return get_node_uniform_variable_value<glm::mat4x3>(name);
        case gfx::shader_data_type::MAT4X4:
            return get_node_uniform_variable_value<glm::mat4x4>(name);
        default:
            CRITICAL_ERROR("Unhandled shader data type");
        }
    }

    void drawable_node::set_node_uniform_variable_value(const std::string& name, gfx::shader_data_value value)
    {
        std::visit([&](const auto& v) { set_node_uniform_variable_value(name, v); }, value);
    }

    void drawable_node::set_instance_count(const uint32_t count)
    {
        _instance_count = count;
    }

    uint32_t drawable_node::instance_count() const
    {
        return _instance_count;
    }

    void drawable_node::init_default_textures(const renderer& rend)
    {
        const auto& [set_index, definition] = _material.lock()->node_descriptor_set_definition();
        if (definition.entries.size() > 1)
        {
            for (uint32_t i = 0; i < definition.entries[SAMPLER_BINDING_INDEX].count; ++i)
            {
                if (i < _texture_names.size() && _texture_names[i] != DEFAULT_TEXTURE_NAME)
                {
                    bind_node_texture_slot(_texture_names[i], i);
                }
                else
                {
                    bind_node_texture_slot(rend, rend.default_texture(), i);
                }
            }
            _texture_names.resize(definition.entries[1].count, DEFAULT_TEXTURE_NAME);
        }
    }

    void drawable_node::update_storage_buffer(const scene& scene, const uint32_t binding_index)
    {
        CRITICAL_CHECK(binding_index >= STORAGE_BUFFER_FIRST_BINDING_INDEX, "Invalid storage buffer binding index");

        const uint32_t buffer_index = binding_index - STORAGE_BUFFER_FIRST_BINDING_INDEX;

        auto& renderer = scene.get_renderer();
        const auto& data = _node_storage_buffers_data[buffer_index];

        if (data.empty())
        {
            _node_storage_buffers[buffer_index] = {};
        }
        else if (_node_storage_buffers[buffer_index] == nullptr || _node_storage_buffers[buffer_index]->size() != data.size())
        {
            gfx::storage_buffer_args args;
            args.size = data.size();
            args.vkctx = &renderer.vkctx();

            _node_storage_buffers[buffer_index] = renderer_resource(gfx::storage_buffer(MOVE(args)), &renderer);
        }

        renderer.get_upload_queue().update_buffer(*_node_storage_buffers[buffer_index], 0, data);

        vk::DescriptorBufferInfo buffer_info;
        buffer_info.buffer = data.empty() ? renderer.default_storage_buffer()->buffer()
                                          : _node_storage_buffers[buffer_index]->buffer();
        buffer_info.offset = 0;
        buffer_info.range = data.empty() ? renderer.default_storage_buffer()->size()
                                         : _node_storage_buffers[buffer_index]->size();

        vk::WriteDescriptorSet write;
        write.descriptorCount = 1;
        write.dstBinding = binding_index;
        write.dstSet = **_descriptor_set;
        write.pBufferInfo = &buffer_info;
        write.descriptorType = vk::DescriptorType::eStorageBuffer;
        write.dstArrayElement = 0;
        write.pImageInfo = nullptr;
        write.pTexelBufferView = nullptr;

        renderer.vkctx().device().updateDescriptorSets(write, {});
    }

    void drawable_node::update_material(scene& scene)
    {
        if (!_material_name.has_value())
        {
            _needs_update_material = false;
            return;
        }

        if (scene.get_renderer().materials().contains(*_material_name))
        {
            _material = scene.get_renderer().materials().at(*_material_name);
            _material_uid = _material.expired() ? std::numeric_limits<uint32_t>::max() : _material.lock()->uid();
        }
        else
        {
            _material = scene.load_material(*_material_name);
            _material_uid = _material.expired() ? std::numeric_limits<uint32_t>::max() : _material.lock()->uid();
        }

        if (!_material.expired())
        {
            const auto& material = _material.lock();
            auto& renderer = material->get_renderer();

            const auto initialize_uniform_buffer = [this, &material, &renderer] {
                gfx::uniform_buffer_args buff_args;
                buff_args.size = material->node_uniform_block_size();
                buff_args.vkctx = &renderer.vkctx();

                _node_uniform_buffer = renderer_resource(gfx::uniform_buffer(buff_args), &renderer);
            };

            // If the node uniform block size has changed, resize the uniform data block
            // and regenerate the corresponding uniform buffer
            if (const auto node_uniform_size = material->node_uniform_block_size();
                (node_uniform_size != 0U) && _uniform_data.size() != node_uniform_size)
            {
                _uniform_data.resize(node_uniform_size);
                _uniform_needs_update = true;
                _node_uniform_buffer = {};

                initialize_uniform_buffer();
            }
            else if (_node_uniform_buffer == nullptr) // Special case for when the uniform data is initialized before the
                                                      // buffer (i.e. deserialization)
            {
                initialize_uniform_buffer();
            }

            const auto layout = material->node_descriptor_set_layout();
            vk::DescriptorSetAllocateInfo alloc_info;
            alloc_info.descriptorPool = renderer.vkctx().descriptor_pool();
            alloc_info.descriptorSetCount = 1;
            alloc_info.pSetLayouts = &layout;
            _descriptor_set = renderer_resource(
                MOVE(CATHEDRAL_VK_RESULT_VALUE_CHECKED(
                    renderer.vkctx().device().allocateDescriptorSetsUnique(alloc_info))[0]),
                &renderer);

            const auto& buffer = _node_uniform_buffer ? *_node_uniform_buffer : *renderer.empty_uniform_buffer();

            vk::DescriptorBufferInfo buffer_info;
            buffer_info.buffer = buffer.buffer();
            buffer_info.offset = 0;
            buffer_info.range = buffer.size();

            vk::WriteDescriptorSet write_uniform;
            write_uniform.descriptorCount = 1;
            write_uniform.descriptorType = vk::DescriptorType::eUniformBuffer;
            write_uniform.pBufferInfo = &buffer_info;
            write_uniform.dstArrayElement = 0;
            write_uniform.dstBinding = 0;
            write_uniform.dstSet = **_descriptor_set;

            // Initialize storage buffers with empty defaults
            _node_storage_buffers.clear();
            _node_storage_buffers_data.clear();
            _needs_update_buffers.clear();

            for (uint32_t i = 0; i < _material.lock()->node_buffer_names().size(); ++i)
            {
                _node_storage_buffers.emplace_back();

                std::vector buffer_data(4, static_cast<std::byte>(0));
                _node_storage_buffers_data.push_back(MOVE(buffer_data));

                _needs_update_buffers.push_back(true);
            }

            renderer.vkctx().device().updateDescriptorSets(write_uniform, {});

            init_default_textures(renderer);
        }
        _needs_update_material = false;
    }

    void drawable_node::update_textures(scene& scene)
    {
        for (uint32_t i = 0; i < _texture_names.size(); ++i)
        {
            const auto& tex_name = _texture_names[i];
            if (tex_name == DEFAULT_TEXTURE_NAME)
            {
                continue;
            }

            auto texture = scene.load_texture(tex_name);
            if (texture == nullptr)
            {
                log_error(
                    std::format(
                        "Node '{}' has node texture '{}' in slot '{}', which cannot found in project assets. "
                        "It will be replaced with the default texture.",
                        get_full_name(" > "),
                        tex_name,
                        i));
                _texture_names[i] = DEFAULT_TEXTURE_NAME;
                auto tex = scene.get_renderer().default_texture();
                bind_node_texture_slot(scene.get_renderer(), MOVE(tex), i);
            }
            else
            {
                bind_node_texture_slot(scene.get_renderer(), MOVE(texture), i);
            }
        }
        _needs_update_textures = false;
    }

    void drawable_node::update_bindings()
    {
        if (_material.expired())
        {
            return;
        }

        const auto material = _material.lock();

        for (const auto& [var_name, binding] : material->node_uniform_bindings())
        {
            if (binding == shader_node_uniform_binding::NODE_MODEL_MATRIX)
            {
                const auto offset = material->get_node_uniform_var_offset(var_name);
                if (offset.has_value())
                {
                    const auto& model = world_model_matrix();
                    CRITICAL_CHECK(
                        _uniform_data.size() >= *offset + sizeof(model),
                        "Attempt to write beyond bounds of uniform data");
                    if (auto* ptr = reinterpret_cast<glm::mat4*>(_uniform_data.data() + *offset); *ptr != model)
                    {
                        *ptr = model;
                        _uniform_needs_update = true;
                    }
                }
            }
            else if (binding == shader_node_uniform_binding::NODE_ID)
            {
                const auto offset = material->get_node_uniform_var_offset(var_name);

                if (offset.has_value())
                {
                    CRITICAL_CHECK(
                        _uniform_data.size() >= *offset + sizeof(_id),
                        "Attempt to write beyond bounds of uniform data");
                    if (auto* ptr = reinterpret_cast<std::remove_const_t<decltype(_id)>*>(_uniform_data.data() + *offset);
                        *ptr != _id)
                    {
                        *ptr = _id;
                        _uniform_needs_update = true;
                    }
                }
            }
        }
    }
} // namespace cathedral::engine