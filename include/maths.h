#pragma once

#include "config.h"

#include "vulkan/vulkan_raii.hpp"
#include "vulkan/vulkan.hpp"

#include <array>
#include <cstddef>
#include <cstring>
#include <stdexcept>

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
    vec3f Position;
    vec3f Color;
    vec2f UV;
};

struct mat4f
{
    float values[16] ={};
};

mat4f identity();
mat4f operator*(const mat4f& a, const mat4f& b);
mat4f translate(float x, float y, float z);
mat4f rotateX(float angle);
mat4f rotateY(float angle);
mat4f perspective(float fovY, float aspect, float nearZ, float farZ);

struct Buffer { vk::Buffer handle; vk::DeviceMemory memory;};
uint32_t findMemoryType(vk::PhysicalDevice gpu, uint32_t typeBits, vk::MemoryPropertyFlags wanted);
Buffer createBuffer(vk::PhysicalDevice gpu, vk::Device device, const void* data,
                    vk::DeviceSize size, vk::BufferUsageFlags usage);
Buffer createVertexBuffer(vk::PhysicalDevice gpu, vk::Device device, const std::vector<Vertex>& v);
Buffer createIndexBuffer(vk::PhysicalDevice gpu, vk::Device device, const std::vector<uint32_t>& idx);