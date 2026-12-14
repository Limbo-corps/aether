
#pragma once

#include <Aether/Platform/Window.hpp>
#include <imgui.h>

#include <Aether/Renderer/Vulkan/VulkanBuffer.hpp>
#include <Aether/Renderer/Vulkan/VulkanCommandBuffers.hpp>
#include <Aether/Renderer/Vulkan/VulkanCommandPool.hpp>
#include <Aether/Renderer/Vulkan/VulkanDescriptorPool.hpp>
#include <Aether/Renderer/Vulkan/VulkanDescriptorSetLayout.hpp>
#include <Aether/Renderer/Vulkan/VulkanDevice.hpp>
#include <Aether/Renderer/Vulkan/VulkanGraphicsPipeline.hpp>
#include <Aether/Renderer/Vulkan/VulkanImage.hpp>
#include <Aether/Renderer/Vulkan/VulkanImageViews.hpp>
#include <Aether/Renderer/Vulkan/VulkanInstance.hpp>
#include <Aether/Renderer/Vulkan/VulkanMesh.hpp>
#include <Aether/Renderer/Vulkan/VulkanPhysicalDevice.hpp>
#include <Aether/Renderer/Vulkan/VulkanPipelineLayout.hpp>
#include <Aether/Renderer/Vulkan/VulkanQueueFamilies.hpp>
#include <Aether/Renderer/Vulkan/VulkanShader.hpp>
#include <Aether/Renderer/Vulkan/VulkanSurface.hpp>
#include <Aether/Renderer/Vulkan/VulkanSwapchain.hpp>
#include <Aether/Renderer/Vulkan/VulkanSyncObjects.hpp>
#include <Aether/Scene/Camera.hpp>
#include <Aether/Scene/Components/IDComponent.hpp>
#include <Aether/Scene/Components/MeshComponent.hpp>
#include <Aether/Scene/Components/TransformComponent.hpp>
#include <Aether/Scene/Scene.hpp>

#include <unordered_map>

#include <Aether/Scene/Scene.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>
#include <vulkan/vulkan_core.h>

struct ImDrawData;

namespace Aether {

class EditorRenderer {
public:
  EditorRenderer() = default;
  ~EditorRenderer() = default;

  EditorRenderer(const EditorRenderer &) = delete;
  EditorRenderer &operator=(const EditorRenderer &) = delete;

  // Initializes the Vulkan rendering infrastructure for the editor.
  bool Initialize(Window &window);

  // Prepares the ImGui Vulkan backend for a new frame.
  bool BeginFrame(Window &window);

  // Recreates swapchain resources after a window resize.
  bool RecreateSwapchain(Window &window);

  // Records and submits scene and editor rendering commands.
  void DrawFrame(ImDrawData *drawData);

  // Waits for pending GPU work and releases renderer resources.
  void Shutdown();

  // Returns the ImGui descriptor used to display the scene image.
  ImTextureID GetSceneTexture() const { return (ImTextureID)m_SceneTexture; }

  // Sets the scene whose entities will be rendered.
  void SetScene(Scene *scene) { m_Scene = scene; }

  void SetSceneViewportSize(uint32_t width, uint32_t height) {
    if (width == 0 || height == 0) {
      return;
    }

    m_RequestedSceneExtent = {width, height};
  }

  void SetCamera(Camera *camera) { m_Camera = camera; }

private:
  // Creates the Vulkan instance, surface, device, and queues.
  bool InitializeVulkan(Window &window);

  // Creates swapchain-dependent rendering resources.
  bool CreateSwapchainResources(uint32_t width, uint32_t height);

  // Destroys swapchain-dependent resources.
  void DestroySwapchainResources();

  // Initializes the Dear ImGui Vulkan backend.
  bool InitializeImGuiVulkan();

  // Creates and destroys the offscreen resources used by Scene View.
  bool CreateSceneRenderTarget(uint32_t width, uint32_t height);
  void DestroySceneRenderTarget();

  void UpdateMeshCache();
  bool ResizeSceneRenderTarget();
  void DrawSceneGeometry(VkCommandBuffer commandBuffer);
  void DrawSceneGrid(VkCommandBuffer commandBuffer);

private:
  // ----------------------------------------------------------
  // VULKAN CORE
  // ----------------------------------------------------------

  VulkanInstance m_Instance;
  VulkanSurface m_Surface;
  VulkanPhysicalDevice m_PhysicalDevice;
  VulkanQueueFamilies m_QueueFamilies;
  VulkanDevice m_Device;

  // ----------------------------------------------------------
  // SWAPCHAIN AND PRESENTATION
  // ----------------------------------------------------------

  VulkanSwapchain m_Swapchain;
  VulkanImageViews m_ImageViews;

  // ----------------------------------------------------------
  // COMMAND SUBMISSION AND SYNCHRONIZATION
  // ----------------------------------------------------------

  VulkanCommandPool m_CommandPool;
  VulkanCommandBuffers m_CommandBuffers;
  VulkanSyncObjects m_SyncObjects;

  // Tracks which fence currently owns each swapchain image.
  std::vector<VkFence> m_ImagesInFlight;

  // Current frame slot.
  uint32_t m_CurrentFrame = 0;

  // GPU meshes uploaded for entities in the active scene.
  // The entity's stable ID is used as the cache key.
  std::unordered_map<uint64_t, VulkanMesh> m_MeshCache;
  std::unordered_map<uint64_t, VulkanBuffer> m_UniformBufferCache;
  std::unordered_map<uint64_t, VkDescriptorSet> m_DescriptorSetCache;

  static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

  // ----------------------------------------------------------
  // SCENE VIEW RENDER TARGET
  // ----------------------------------------------------------

  // Offscreen color and depth images used to render the scene.
  VulkanImage m_SceneColorImage;
  VulkanImage m_SceneDepthImage;

  // Current layouts of the scene images.
  // These are updated whenever an image layout transition is recorded.
  VkImageLayout m_SceneColorLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  VkImageLayout m_SceneDepthLayout = VK_IMAGE_LAYOUT_UNDEFINED;

  // ImGui descriptor used to sample the scene color image.
  VkDescriptorSet m_SceneTexture = VK_NULL_HANDLE;

  // Dimensions of the offscreen scene render target.
  VkExtent2D m_SceneExtent{1280, 720};
  VkExtent2D m_RequestedSceneExtent{1280, 720};

  // Fence associated with the most recent submission that used
  // the shared scene render target.
  VkFence m_SceneImageInFlight = VK_NULL_HANDLE;
  // Scene currently being rendered.
  Scene *m_Scene = nullptr;
  Camera *m_Camera = nullptr;

  // ----------------------------------------------------------
  // RENDERER STATE
  // ----------------------------------------------------------

  bool m_SwapchainRecreationPending = false;
  bool m_Initialized = false;

  // ----------------------------------------------------------
  // SCENE GRAPHICS PIPELINE
  // ----------------------------------------------------------

  VulkanShader m_SceneVertexShader;
  VulkanShader m_SceneFragmentShader;

  VulkanPipelineLayout m_ScenePipelineLayout;
  VulkanGraphicsPipeline m_ScenePipeline;

  VulkanDescriptorSetLayout m_SceneDescriptorSetLayout;
  VulkanDescriptorPool m_SceneDescriptorPool;

  // ----------------------------------------------------------
  // SCENE GRID
  // ----------------------------------------------------------

  VulkanShader m_GridVertexShader;
  VulkanShader m_GridFragmentShader;

  VulkanPipelineLayout m_GridPipelineLayout;
  VulkanGraphicsPipeline m_GridPipeline;

  VulkanDescriptorSetLayout m_GridDescriptorSetLayout;
  VulkanDescriptorPool m_GridDescriptorPool;

  VulkanBuffer m_GridUniformBuffer;
  VkDescriptorSet m_GridDescriptorSet = VK_NULL_HANDLE;
};

} // namespace Aether
