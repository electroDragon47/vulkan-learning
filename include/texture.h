#pragma once 
#include "config.h"
#include "maths.h"

class texture
{
    public:
        vk::Image m_image;
        vk::DeviceMemory m_mem;
        vk::ImageView m_view;
        vk::Sampler m_sampler;

        void create(vk::PhysicalDevice gpu, vk::Device device, vk::CommandPool pool, vk::Queue queue, const char* path);
        void destroy(vk::Device device);
};