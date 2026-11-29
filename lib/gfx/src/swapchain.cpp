#include <cathedral/gfx/swapchain.hpp>

#include <cathedral/gfx/check.hpp>
#include <cathedral/gfx/vulkan_context.hpp>

#include <vulkan/vulkan.hpp>

namespace cathedral::gfx
{
    swapchain::swapchain(vulkan_context& vkctx, const vk::PresentModeKHR initial_present_mode)
        : _vkctx(vkctx)
        , _present_mode(initial_present_mode)
    {
        _image_ready_semaphore = vkctx.create_default_semaphore();
        recreate();
    }

    swapchain::~swapchain()
    {
        vkb::destroy_swapchain(_swapchain);
    }

    void swapchain::init_swapchain()
    {
        const auto surfsize = _vkctx.get_surface_size();
        vkb::SwapchainBuilder swapchain_builder(
            _vkctx.physdev(),
            _vkctx.device(),
            _vkctx.surface(),
            _vkctx.graphics_queue_family_index());
        swapchain_builder = swapchain_builder.use_default_format_selection()
                                .set_desired_present_mode(static_cast<VkPresentModeKHR>(_present_mode))
                                .set_desired_extent(surfsize.x, surfsize.y)
                                // VK_IMAGE_USAGE_TRANSFER_SRC_BIT is required to blit images to capture screenshots
                                .set_image_usage_flags(VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);

        bool destroy_old_swapchain = false;
        if (_swapchain != nullptr)
        {
            swapchain_builder = swapchain_builder.set_old_swapchain(_swapchain);
            destroy_old_swapchain = true;
        }

        auto swapchain_result = swapchain_builder.build();
        CRITICAL_CHECK(swapchain_result.has_value(), "Swapchain creation failure");

        if (destroy_old_swapchain)
        {
            vkb::destroy_swapchain(_swapchain);
        }
        _swapchain = swapchain_result.value();

        log_debug(
            std::format(
                "Swapchain '{}' recreated with image size: {}x{}",
                ptr_to_hex_ext(_swapchain.swapchain),
                surfsize.x,
                surfsize.y));
    }

    void swapchain::init_swapchain_images()
    {
        _swapchain_images.clear();

        auto images = _swapchain.get_images();
        CRITICAL_CHECK(images.has_value(), "Invalid swapchain images");
        std::ranges::copy(images.value(), std::back_inserter(_swapchain_images));

        log_debug(std::format("Initialized swapchain images (count: {}):", _swapchain_images.size()));
        for (const auto& image : _swapchain_images)
        {
            log_debug(std::format(" >> {}", ptr_to_hex_ext(static_cast<VkImage>(image))));
        }
    }

    void swapchain::init_swapchain_imageviews()
    {
        _swapchain_imageviews.clear();

        auto imageviews = _swapchain.get_image_views();
        CRITICAL_CHECK(imageviews.has_value(), "Invalid swapchain imageviews");
        std::ranges::copy(imageviews.value(), std::back_inserter(_swapchain_imageviews));

        log_debug(std::format("Initialized swapchain imageviews (count: {}):", _swapchain_imageviews.size()));
        for (const auto& imageview : _swapchain_imageviews)
        {
            log_debug(std::format(" >> {}", ptr_to_hex_ext(static_cast<VkImageView>(imageview))));
        }
    }

    void swapchain::recreate()
    {
        log_debug("Recreating swapchain");
        CATHEDRAL_VK_RESULT_CHECKED(_vkctx.device().waitIdle());
        init_swapchain();
        init_swapchain_images();
        init_swapchain_imageviews();
    }

    uint32_t swapchain::acquire_next_image(const std::function<void()>& swapchain_recreate_callback)
    {
        if (_needs_recreate)
        {
            recreate();
            swapchain_recreate_callback();
            _needs_recreate = false;
        }

        while (true)
        {
            const vk::ResultValue<uint32_t> acquire_result =
                _vkctx.device().acquireNextImageKHR(_swapchain.swapchain, 1000000000, *_image_ready_semaphore);

            if ((acquire_result.result == vk::Result::eErrorOutOfDateKHR)
                || (acquire_result.result == vk::Result::eSuboptimalKHR))
            {
                recreate();
                _image_ready_semaphore = _vkctx.create_default_semaphore();
                swapchain_recreate_callback();
            }
            else if (acquire_result.result == vk::Result::eSuccess)
            {
                return acquire_result.value;
            }
            else
            {
                CRITICAL_ERROR("Unhandled result from acquireNextImageKHR");
            }
        }
    }

    vk::Image swapchain::image(const uint32_t index) const
    {
        CRITICAL_CHECK(index < _swapchain_images.size(), "Invalid swapchain image index");
        return _swapchain_images[index];
    }

    vk::ImageView swapchain::imageview(const uint32_t index) const
    {
        CRITICAL_CHECK(index < _swapchain_imageviews.size(), "Invalid swapchain imageview index");
        return _swapchain_imageviews[index];
    }

    void swapchain::transition_undefined_color(const uint32_t index, const vk::CommandBuffer cmdbuff) const
    {
        vk::ImageMemoryBarrier barrier;
        barrier.image = _swapchain_images[index];
        barrier.oldLayout = vk::ImageLayout::eUndefined;
        barrier.newLayout = vk::ImageLayout::eColorAttachmentOptimal;
        barrier.srcAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
        barrier.srcQueueFamilyIndex = _vkctx.graphics_queue_family_index();
        barrier.dstAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
        barrier.dstQueueFamilyIndex = _vkctx.graphics_queue_family_index();
        barrier.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.layerCount = 1;
        barrier.subresourceRange.levelCount = 1;

        cmdbuff.pipelineBarrier(
            vk::PipelineStageFlagBits::eAllCommands,
            vk::PipelineStageFlagBits::eAllCommands,
            static_cast<vk::DependencyFlags>(0),
            {},
            {},
            { barrier });
    }

    void swapchain::transition_color_present(const uint32_t index, const vk::CommandBuffer cmdbuff) const
    {
        vk::ImageMemoryBarrier barrier;
        barrier.image = _swapchain_images[index];
        barrier.oldLayout = vk::ImageLayout::eColorAttachmentOptimal;
        barrier.newLayout = vk::ImageLayout::ePresentSrcKHR;
        barrier.srcAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
        barrier.srcQueueFamilyIndex = _vkctx.graphics_queue_family_index();
        barrier.dstAccessMask = vk::AccessFlagBits::eMemoryRead | vk::AccessFlagBits::eMemoryWrite;
        barrier.dstQueueFamilyIndex = _vkctx.graphics_queue_family_index();
        barrier.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.layerCount = 1;
        barrier.subresourceRange.levelCount = 1;

        cmdbuff.pipelineBarrier(
            vk::PipelineStageFlagBits::eAllCommands,
            vk::PipelineStageFlagBits::eAllCommands,
            static_cast<vk::DependencyFlags>(0),
            {},
            {},
            { barrier });
    }

    void swapchain::set_present_mode(const vk::PresentModeKHR mode)
    {
        _present_mode = mode;
        _needs_recreate = true;
        log_debug(std::format("Present mode set to: {}", magic_enum::enum_name(_present_mode)));
    }
} // namespace cathedral::gfx