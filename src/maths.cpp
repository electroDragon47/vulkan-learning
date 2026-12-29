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



    return Buffer();
}
