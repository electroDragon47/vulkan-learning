#include "maths.h"

uint32_t findMemoryType(vk::PhysicalDevice gpu, uint32_t typeBits, vk::MemoryPropertyFlags wanted)
{  
    auto props = gpu.getMemoryProperties();
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i)
        if((typeBits & (1u << i)) && (props.memoryTypes[i].propertyFlags & wanted))
         return i;

        throw std::runtime_error("no suitable memory type");
}

Buffer createVertexBuffer(vk::PhysicalDevice gpu, vk::Device device, const std::vector<Vertex> &v)
{
    Buffer b;
    vk::DeviceSize size = sizeof(Vertex) * v.size();
    b.handle = device.createBuffer({ {}, size, vk::BufferUsageFlagBits::eVertexBuffer });
    auto req = device.getBufferMemoryRequirements(b.handle);
    b.memory = device.allocateMemory({ req.size, findMemoryType(gpu, req.memoryTypeBits,
        vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent) });
    device.bindBufferMemory(b.handle, b.memory, 0);
    void* data = device.mapMemory(b.memory, 0, size);
    std::memcpy(data, v.data(), size);
    device.unmapMemory(b.memory);
    return b;
}

Buffer createIndexBuffer(vk::PhysicalDevice gpu, vk::Device device, const std::vector<uint32_t> &idx)
{
    Buffer b;
    vk::DeviceSize size = sizeof(uint32_t) * idx.size();
    b.handle = device.createBuffer({ {}, size, vk::BufferUsageFlagBits::eIndexBuffer});
    auto req = device.getBufferMemoryRequirements(b.handle);
    b.memory = device.allocateMemory({req.size, findMemoryType(gpu, req.memoryTypeBits, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent)});
    device.bindBufferMemory(b.handle, b.memory, 0);
    void* data = device.mapMemory(b.memory, 0, size);
    std::memcpy(data, idx.data() , size);
    device.unmapMemory(b.memory);
    return b;
}

mat4f identity()
{
    mat4f id;
    id.values[0] = 1; id.values[1] =   0; id.values[2] =  0; id.values[3] =  0;
    id.values[4] = 0; id.values[5] =   1; id.values[6] =  0; id.values[7] =  0;
    id.values[8] = 0; id.values[9] =   0; id.values[10] = 1; id.values[11] = 0;
    id.values[12] = 0; id.values[13] = 0; id.values[14] = 0; id.values[15] = 1;
    return id;
}

// mat4f translate(float x, float y, float z)
// {
//     mat4f mat = identity();
//     mat.values[12] = x; mat.values[13] = y; mat.values[14] = z;
//     return mat;
// }

mat4f operator*(const mat4f& a, const mat4f& b)
{
    mat4f r;
    for (int col = 0; col < 4; ++col)
        for (int row = 0; row < 4; ++row)
            for (int k = 0; k < 4; ++k)
                r.values[col * 4 + row] += a.values[k * 4 + row] * b.values[col * 4 + k];
    return r;
}

mat4f translate(float x, float y, float z)
{
    mat4f m = identity();
    m.values[12] = x;  m.values[13] = y;  m.values[14] = z;
    return m;
}

mat4f rotateX(float angle)
{
    mat4f m = identity();
    float c = std::cos(angle), s = std::sin(angle);
    m.values[5] = c;  m.values[9]  = -s;
    m.values[6] = s;  m.values[10] = c;
    return m;
}

mat4f rotateY(float angle)
{
    mat4f m = identity();
    float c = std::cos(angle), s = std::sin(angle);
    m.values[0] = c;   m.values[8]  = s;
    m.values[2] = -s;  m.values[10] = c;
    return m;
}

// +Z forward, Y flipped for Vulkan, depth 0..1
mat4f perspective(float fovY, float aspect, float nearZ, float farZ)
{
    mat4f m;
    float f = 1.0f / std::tan(fovY / 2.0f);
    m.values[0]  = f / aspect;
    m.values[5]  = -f;
    m.values[10] = farZ / (farZ - nearZ);
    m.values[11] = 1.0f;   // puts z into w, which gives perspective
    m.values[14] = -nearZ * farZ / (farZ - nearZ);
    return m;
}

