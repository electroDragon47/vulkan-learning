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
#include <cmath>


Engine::Engine(int width, int height, GLFWwindow* window, bool debug) {

	this->width = width;
	this->height = height;
	this->window = window;
	debugMode = debug;

	if (debugMode) {
		std::cout << "Making a graphics engine\n";
	}

	make_instance();

	make_device();

	make_pipeline();

	finalize_setup();
}

void Engine::make_instance() {

	instance = vkInit::make_instance(debugMode, "ID Tech 12");
	dldi = vk::detail::DispatchLoaderDynamic(instance, vkGetInstanceProcAddr);
	if (debugMode) {
		debugMessenger = vkInit::make_debug_messenger(instance, dldi);
	}
	VkSurfaceKHR c_style_surface;
	if (glfwCreateWindowSurface(instance, window, nullptr, &c_style_surface) != VK_SUCCESS) {
		if (debugMode) {
			std::cout << "Failed to abstract glfw surface for Vulkan\n";
		}
	}
	else if (debugMode) {
		std::cout << "Successfully abstracted glfw surface for Vulkan\n";
	}
	//copy constructor converts to hpp convention
	surface = c_style_surface;
}

void Engine::make_device() {

	physicalDevice = vkInit::choose_physical_device(instance, debugMode);
	device = vkInit::create_logical_device(physicalDevice, surface, debugMode);
	std::array<vk::Queue,2> queues = vkInit::get_queues(physicalDevice, device, surface, debugMode);
	graphicsQueue = queues[0];
	presentQueue = queues[1];
	vkInit::SwapChainBundle bundle = vkInit::create_swapchain(device, physicalDevice, surface, width, height, debugMode);
	swapchain = bundle.swapchain;
	swapchainFrames = bundle.frames;
	swapchainFormat = bundle.format;
	swapchainExtent = bundle.extent;
}

void Engine::make_pipeline() {

	vkInit::GraphicsPipelineInBundle specification = {};
	specification.device = device;
	specification.vertexFilepath = "shaders/vertex.spv";
	specification.fragmentFilepath = "shaders/fragment.spv";
	specification.swapchainExtent = swapchainExtent;
	specification.swapchainImageFormat = swapchainFormat;

	vkInit::GraphicsPipelineOutBundle output = vkInit::create_graphics_pipeline(
		specification, debugMode
	);

	pipelineLayout = output.layout;
	renderpass = output.renderpass;
	pipeline = output.pipeline;

}

void Engine::finalize_setup() {

	model = translate(0.2f,0.2f,0.0f);

	const std::vector<Vertex> vertices = {
    // Back face
    {{-0.5f, -0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}}, // 0 Red
    {{ 0.5f, -0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}}, // 1 Green
    {{ 0.5f,  0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}}, // 2 Blue
    {{-0.5f,  0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}}, // 3 Yellow

    // Front face
    {{-0.5f, -0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}}, // 4 Magenta
    {{ 0.5f, -0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}}, // 5 Cyan
    {{ 0.5f,  0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}}, // 6 White
    {{-0.5f,  0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}}  // 7 Orange
};

	const std::vector<uint32_t> indices = { // Front face
    4, 5, 6,
    6, 7, 4,

    // Back face
    1, 0, 3,
    3, 2, 1,

    // Left face
    0, 4, 7,
    7, 3, 0,

    // Right face
    5, 1, 2,
    2, 6, 5,

    // Top face
    3, 7, 6,
    6, 2, 3,

    // Bottom face
    0, 1, 5,
    5, 4, 0
};

indexBuffer = createIndexBuffer(physicalDevice, device, indices);
vertexBuffer = createVertexBuffer(physicalDevice, device, vertices);

	vkInit::framebufferInput frameBufferInput;
	frameBufferInput.device = device;
	frameBufferInput.renderpass = renderpass;
	frameBufferInput.swapchainExtent = swapchainExtent;
	vkInit::make_framebuffers(frameBufferInput, swapchainFrames, debugMode);

	commandPool = vkInit::make_command_pool(device, physicalDevice, surface, debugMode);

	vkInit::commandBufferInputChunk commandBufferInput = { device, commandPool, swapchainFrames };
	mainCommandBuffer = vkInit::make_command_buffers(commandBufferInput, debugMode);

	inFlightFence = vkInit::make_fence(device, debugMode);
	imageAvailable = vkInit::make_semaphore(device, debugMode);
	renderFinished = vkInit::make_semaphore(device, debugMode);

}

void Engine::record_draw_commands(vk::CommandBuffer commandBuffer, uint32_t imageIndex) {

	vk::CommandBufferBeginInfo beginInfo = {};

	try {
		commandBuffer.begin(beginInfo);
	}
	catch (vk::SystemError err) {
		if (debugMode) {
			std::cout << "Failed to begin recording command buffer!" << std::endl;
		}
	}

	vk::RenderPassBeginInfo renderPassInfo = {};
	renderPassInfo.renderPass = renderpass;
	renderPassInfo.framebuffer = swapchainFrames[imageIndex].framebuffer;
	renderPassInfo.renderArea.offset.x = 0;
	renderPassInfo.renderArea.offset.y = 0;
	renderPassInfo.renderArea.extent = swapchainExtent;

	// double time = glfwGetTime();
	// std::cout << time << "\n";
	// float redValue = sinf(time) * 0.5f + 0.5f;

	vk::ClearValue clearColor = { std::array<float, 4>{0.1, 0.1f, 0.1f ,1.0f} };
	renderPassInfo.clearValueCount = 1;
	renderPassInfo.pClearValues = &clearColor;

	commandBuffer.beginRenderPass(&renderPassInfo, vk::SubpassContents::eInline);

	commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline);

		float ct = glfwGetTime();
	float dt = ct - et;
	
	if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) y -= 0.5f * dt;	
	if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) y += 0.5f * dt;	
	if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) x -= 0.5f * dt;	
	if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) x += 0.5f * dt;
	
	// float t = static_cast<float>(glfwGetTime());
	float aspect = swapchainExtent.width / static_cast<float>(swapchainExtent.height);


	mat4f view  = translate(x, y, 3.0);   // camera sits at z = -3
	mat4f model = rotateX(ct * 0.7f) * rotateY(ct);
	mat4f proj  = perspective(1.0472f, aspect, 0.1f, 100.0f);  // 60° FOV
	mat4f mvp   = proj * view * model;

commandBuffer.pushConstants(pipelineLayout, vk::ShaderStageFlagBits::eVertex, 0, sizeof(mvp), &mvp);
	vk::DeviceSize offset = 0;
	commandBuffer.bindVertexBuffers(0,1,&vertexBuffer.handle, &offset);
	commandBuffer.bindIndexBuffer(indexBuffer.handle, 0, vk::IndexType::eUint32);
	commandBuffer.drawIndexed(36,1,0,0,0);

	commandBuffer.endRenderPass();

	try {
		commandBuffer.end();
	}
	catch (vk::SystemError err) {
		
		if (debugMode) {
			std::cout << "failed to record command buffer!" << std::endl;
		}
	}
		et = ct;
}

void Engine::render() {

	device.waitForFences(1, &inFlightFence, VK_TRUE, UINT64_MAX); // it closes the dor until queue get space aka inflight ends
	device.resetFences(1, &inFlightFence);

	//acquireNextImageKHR(vk::SwapChainKHR, timeout, semaphore_to_signal, fence)
	uint32_t imageIndex{ device.acquireNextImageKHR(swapchain, UINT64_MAX, imageAvailable, nullptr).value };

	vk::CommandBuffer commandBuffer = swapchainFrames[imageIndex].commandBuffer;

	// it resets the command buffer on how vertices will draw
	commandBuffer.reset();


	// it records the draw calls in command buffer
	record_draw_commands(commandBuffer, imageIndex);

	// here we submit info to the queue
	vk::SubmitInfo submitInfo = {};

	// i really dont know what is a semphore 
	vk::Semaphore waitSemaphores[] = { imageAvailable };

	// some flags settings ig
	vk::PipelineStageFlags waitStages[] = { vk::PipelineStageFlagBits::eColorAttachmentOutput };

	// submitting info 
	submitInfo.waitSemaphoreCount = 1;
	submitInfo.pWaitSemaphores = waitSemaphores;
	submitInfo.pWaitDstStageMask = waitStages;

	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &commandBuffer;

	vk::Semaphore signalSemaphores[] = { renderFinished };
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores = signalSemaphores;


	// some kind of error checking i guess
	try {
		graphicsQueue.submit(submitInfo, inFlightFence);
	}
	catch (vk::SystemError err) {
		
		if (debugMode) {
			std::cout << "failed to submit draw command buffer!" << std::endl;
		}
	}


	// presenting on screen
	vk::PresentInfoKHR presentInfo = {};
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = signalSemaphores;

	// swapping buffers 
	vk::SwapchainKHR swapChains[] = { swapchain };
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = swapChains;
	presentInfo.pImageIndices = &imageIndex;
	presentQueue.presentKHR(presentInfo);

}

Engine::~Engine() {

	device.waitIdle();

	if (debugMode) {
		std::cout << "Goodbye see you!\n";
	}

	device.destroyFence(inFlightFence);
	device.destroySemaphore(imageAvailable);
	device.destroySemaphore(renderFinished);

	device.destroyCommandPool(commandPool);

	device.destroyPipeline(pipeline);
	device.destroyPipelineLayout(pipelineLayout);
	device.destroyRenderPass(renderpass);

	for (vkUtil::SwapChainFrame frame : swapchainFrames) {
		device.destroyImageView(frame.imageView);
		device.destroyFramebuffer(frame.framebuffer);
	}

	device.destroySwapchainKHR(swapchain);
	device.destroyBuffer(vertexBuffer.handle);
	device.freeMemory(vertexBuffer.memory);
	device.destroyBuffer(indexBuffer.handle);
	device.freeMemory(indexBuffer.memory);
	device.destroy();

	instance.destroySurfaceKHR(surface);
	if (debugMode) {
		instance.destroyDebugUtilsMessengerEXT(debugMessenger, nullptr, dldi);
	}
	/*
	* from vulkan_funcs.hpp:
	* 
	* void Instance::destroy( Optional<const VULKAN_HPP_NAMESPACE::AllocationCallbacks> allocator = nullptr,
                                            Dispatch const & d = ::vk::getDispatchLoaderStatic())
	*/
	instance.destroy();

	//terminate glfw
	glfwTerminate();
}