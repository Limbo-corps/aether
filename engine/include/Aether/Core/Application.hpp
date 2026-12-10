
#pragma once

#include "Aether/Renderer/Vulkan/VulkanGraphicsPipeline.hpp"
#include <optional>

#include <Aether/Platform/Window.hpp>

#include <Aether/Renderer/Vulkan/VulkanBuffer.hpp>
#include <Aether/Renderer/Vulkan/VulkanCommandBuffers.hpp>
#include <Aether/Renderer/Vulkan/VulkanCommandPool.hpp>
#include <Aether/Renderer/Vulkan/VulkanDescriptorPool.hpp>
#include <Aether/Renderer/Vulkan/VulkanDescriptorSetLayout.hpp>
#include <Aether/Renderer/Vulkan/VulkanDevice.hpp>
#include <Aether/Renderer/Vulkan/VulkanImage.hpp>
#include <Aether/Renderer/Vulkan/VulkanImageViews.hpp>
#include <Aether/Renderer/Vulkan/VulkanInstance.hpp>
#include <Aether/Renderer/Vulkan/VulkanPhysicalDevice.hpp>
#include <Aether/Renderer/Vulkan/VulkanPipelineLayout.hpp>
#include <Aether/Renderer/Vulkan/VulkanQueueFamilies.hpp>
#include <Aether/Renderer/Vulkan/VulkanShader.hpp>
#include <Aether/Renderer/Vulkan/VulkanSurface.hpp>
#include <Aether/Renderer/Vulkan/VulkanSwapchain.hpp>
#include <Aether/Renderer/Vulkan/VulkanSyncObjects.hpp>

#include <Aether/Renderer/UniformBufferObject.hpp>
#include <Aether/Scene/Camera.hpp>
#include <Aether/Scene/CameraController.hpp>
#include <vector>

namespace Aether {

class Application {
public:
  Application();
  ~Application();

  Application(const Application &) = delete;
  Application &operator=(const Application &) = delete;

  void Run();

private:
  // Recreates resources that depend on the window's swapchain.
  bool RecreateSwapchain();

  // Releases all application and Vulkan resources safely.
  void Shutdown();

  bool DrawFrame();

  bool m_Running = false;
  // Identifies the frame-in-flight synchronization slot currently being used.
  // This is NOT the index of the swapchain image acquired from Vulkan.
  uint32_t m_CurrentFrame = 0;

  // Tracks the fence associated with each swapchain image.
  // VK_NULL_HANDLE means that the image has not yet been submitted.
  std::vector<VkFence> m_ImagesInFlight;

  // --------------------------------------------------------
  // RUNTIME RESOURCE OWNERSHIP
  // --------------------------------------------------------

  // optional is used because Window requires constructor arguments.
  std::optional<Window> m_Window;

  // Maintains the camera state throughout the application's lifetime.
  Camera m_Camera;
  // Handles camera navigation independently of the application loop.
  CameraController m_CameraController;

  VulkanInstance m_VulkanInstance;
  VulkanSurface m_Surface;
  VulkanPhysicalDevice m_PhysicalDevice;
  VulkanQueueFamilies m_QueueFamilies;

  VulkanDevice m_Device;

  // Stores vertex data in GPU-accessible memory.
  // Must be declared after m_Device so it is destroyed before the device.
  VulkanBuffer m_VertexBuffer;

  // Stores indices used to reuse vertices during indexed drawing.
  VulkanBuffer m_IndexBuffer;

  // Stores model, view, and projection matrices for the shaders.
  // Uses CPU-visible memory so we can update camera/object transforms.
  VulkanBuffer m_UniformBuffer;

  // Keeps the CPU-side transformation data used to update the GPU uniform
  // buffer.
  UniformBufferObject m_UniformBufferData{};

  // Defines the resources accessible to our shaders.
  // Must outlive the pipeline layout that references it.
  VulkanDescriptorSetLayout m_DescriptorSetLayout;

  // References the descriptor set layouts used by the graphics pipeline.
  // Declared after m_DescriptorSetLayout so it is destroyed first.
  VulkanPipelineLayout m_PipelineLayout;

  // Allocates and owns descriptor sets used by the renderer.
  VulkanDescriptorPool m_DescriptorPool;

  // Represents the descriptor set allocated from our pool.
  // The pool owns its lifetime; this is only a non-owning handle.
  VkDescriptorSet m_DescriptorSet = VK_NULL_HANDLE;

  // Shader modules must be destroyed before the logical device.
  // Declaring them after m_Device ensures reverse destruction order.
  VulkanShader m_VertexShader;
  VulkanShader m_FragmentShader;

  VulkanGraphicsPipeline m_GraphicsPipeline;
  VulkanSwapchain m_Swapchain;

  VulkanImageViews m_ImageViews;
  // Owns the depth image, its GPU memory, and its image view.
  VulkanImage m_DepthImage;
  VulkanCommandPool m_CommandPool;
  VulkanCommandBuffers m_CommandBuffers;
  VulkanSyncObjects m_SyncObjects;
};

} // namespace Aether
