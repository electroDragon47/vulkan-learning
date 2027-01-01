#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#pragma once
#include "vulkan/vulkan.hpp"

class texture
{
private:
    /* data */
public:
    VkImage m_image = VK_NULL_HANDLE;
    VkDeviceMemory m_mem = VK_NULL_HANDLE;
    VkImageView m_view = VK_NULL_HANDLE;
    VkSampler m_sampler = VK_NULL_HANDLE;
    texture(/* args */);
    ~texture();
};

