#pragma once

#include "config.h"

#include "vulkan/vulkan_raii.hpp"

#include "engine.h"
#include "instances.h"
#include "logging.h"
#include "device.h"
#include "swapchain.h"
#include "pipeline.h"
#include "framebuffer.h"
#include "commands.h"
#include "sync.h"
#include "maths.h"

struct vec2f
{
    float x;
    float y;
};
struct vec3f
{
    float x;
    float y;
    float z;
};

struct Vertex
{
    vec2f Position;
    vec3f Color;
};

void createVertexBuffer(std::vector<Vertex> &vertex, vk::Device &device)
{
    vk::raii::Buffer vertexBuffer = nullptr;
    vk::BufferCreateInfo bufferInfo{};
    bufferInfo.size = sizeof(vertex[0]) * vertex.size();
    bufferInfo.usage = vk::BufferUsageFlagBits::eVertexBuffer;
    bufferInfo.sharingMode = vk::SharingMode::eExclusive;

    vertexBuffer = vk::raii::Buffer(device, bufferInfo);

}

