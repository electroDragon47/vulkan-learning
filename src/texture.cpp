#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "texture.h"

// record some commands, submit them, and wait until the GPU is done
template <typename Record>
static void submitOnce(vk::Device device, vk::CommandPool pool, vk::Queue queue, Record record)
{
    vk::CommandBuffer cmd = device.allocateCommandBuffers({ pool, vk::CommandBufferLevel::ePrimary, 1 })[0];
    cmd.begin({ vk::CommandBufferUsageFlagBits::eOneTimeSubmit });
    record(cmd);
    cmd.end();

    vk::SubmitInfo submit;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    queue.submit(submit, nullptr);
    queue.waitIdle();
    device.freeCommandBuffers(pool, cmd);
}

// a barrier: "finish srcStage, change the layout, then let dstStage start"
static void transition(vk::CommandBuffer cmd, vk::Image image,
    vk::ImageLayout from, vk::ImageLayout to,
    vk::AccessFlags srcAccess, vk::AccessFlags dstAccess,
    vk::PipelineStageFlags srcStage, vk::PipelineStageFlags dstStage)
{
    vk::ImageMemoryBarrier barrier;
    barrier.oldLayout = from;
    barrier.newLayout = to;
    barrier.srcAccessMask = srcAccess;
    barrier.dstAccessMask = dstAccess;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange = { vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1 };
    cmd.pipelineBarrier(srcStage, dstStage, {}, nullptr, nullptr, barrier);
}

void texture::create(vk::PhysicalDevice gpu, vk::Device device, vk::CommandPool pool,
                     vk::Queue queue, const char* path)
{
    // 1. file -> CPU memory
    int w, h, channels;
    stbi_uc* pixels = stbi_load(path, &w, &h, &channels, STBI_rgb_alpha);
    if (!pixels)
        throw std::runtime_error(std::string("could not load ") + path + ": " + stbi_failure_reason());
    vk::DeviceSize size = static_cast<vk::DeviceSize>(w) * h * 4;

    // 2. CPU memory -> staging buffer
    Buffer staging = createBuffer(gpu, device, pixels, size, vk::BufferUsageFlagBits::eTransferSrc);
    stbi_image_free(pixels);

    // 3. empty image in GPU memory
    vk::Extent3D extent{ static_cast<uint32_t>(w), static_cast<uint32_t>(h), 1 };
    vk::ImageCreateInfo imageInfo;
    imageInfo.imageType = vk::ImageType::e2D;
    imageInfo.format = vk::Format::eR8G8B8A8Unorm;
    imageInfo.extent = extent;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = vk::SampleCountFlagBits::e1;
    imageInfo.tiling = vk::ImageTiling::eOptimal;
    imageInfo.usage = vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled;
    imageInfo.initialLayout = vk::ImageLayout::eUndefined;
    m_image = device.createImage(imageInfo);

    auto req = device.getImageMemoryRequirements(m_image);
    m_mem = device.allocateMemory({ req.size,
        findMemoryType(gpu, req.memoryTypeBits, vk::MemoryPropertyFlagBits::eDeviceLocal) });
    device.bindImageMemory(m_image, m_mem, 0);

    // 4. transition, copy, transition
    submitOnce(device, pool, queue, [&](vk::CommandBuffer cmd) {
        transition(cmd, m_image,
            vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal,
            {}, vk::AccessFlagBits::eTransferWrite,
            vk::PipelineStageFlagBits::eTopOfPipe, vk::PipelineStageFlagBits::eTransfer);

        vk::BufferImageCopy region;
        region.imageSubresource = { vk::ImageAspectFlagBits::eColor, 0, 0, 1 };
        region.imageExtent = extent;
        cmd.copyBufferToImage(staging.handle, m_image, vk::ImageLayout::eTransferDstOptimal, region);

        transition(cmd, m_image,
            vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal,
            vk::AccessFlagBits::eTransferWrite, vk::AccessFlagBits::eShaderRead,
            vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader);
    });

    device.destroyBuffer(staging.handle);
    device.freeMemory(staging.memory);

    // 5. view and sampler
    vk::ImageViewCreateInfo viewInfo;
    viewInfo.image = m_image;
    viewInfo.viewType = vk::ImageViewType::e2D;
    viewInfo.format = vk::Format::eR8G8B8A8Unorm;
    viewInfo.subresourceRange = { vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1 };
    m_view = device.createImageView(viewInfo);

    vk::SamplerCreateInfo samplerInfo;
    samplerInfo.magFilter = vk::Filter::eNearest;   // crisp pixel art
    samplerInfo.minFilter = vk::Filter::eNearest;
    samplerInfo.addressModeU = vk::SamplerAddressMode::eRepeat;
    samplerInfo.addressModeV = vk::SamplerAddressMode::eRepeat;
    samplerInfo.addressModeW = vk::SamplerAddressMode::eRepeat;
    m_sampler = device.createSampler(samplerInfo);
}

void texture::destroy(vk::Device device)
{
    device.destroySampler(m_sampler);
    device.destroyImageView(m_view);
    device.destroyImage(m_image);
    device.freeMemory(m_mem);
}