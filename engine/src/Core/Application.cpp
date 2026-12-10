
#include <Aether/Core/Application.hpp>
#include <Aether/Core/Time.hpp>
#include <Aether/Renderer/Vertex.hpp>

#include <Aether/Math/Transform.hpp>
#include <Aether/Scene/Camera.hpp>

#include <SDL3/SDL_timer.h>

#include <cstdint>
#include <iostream>
#include <vulkan/vulkan_core.h>

namespace Aether {

// ============================================================
// CONSTRUCTOR AND DESTRUCTOR
// ============================================================

Application::Application() { std::cout << "[Aether] Application created.\n"; }

Application::~Application() {
  Shutdown();

  std::cout << "[Aether] Application destroyed.\n";
}

void Application::Shutdown() {
  std::cout << "[Aether] Shutting down application...\n";

  // GPU operations are asynchronous. Before destroying resources,
  // wait until all submitted work on this logical device has finished.
  //
  // This protects fences, semaphores, command buffers, swapchain
  // images, and other resources that may still be in use by the GPU.
  VkDevice device = m_Device.GetHandle();

  if (device != VK_NULL_HANDLE) {
    VkResult result = vkDeviceWaitIdle(device);

    if (result != VK_SUCCESS) {
      std::cerr << "[Aether] Failed to wait for Vulkan device idle. "
                << "VkResult: " << result << '\n';
    }
  }

  std::cout << "[Aether] GPU is idle. Safe to destroy resources.\n";
}

// ============================================================
// APPLICATION INITIALIZATION AND MAIN LOOP
// ============================================================

void Application::Run() {
  // ============================================================
  // 1. CREATE THE APPLICATION WINDOW
  // ============================================================

  m_Window.emplace("Aether Engine", 1280, 720);

  if (!m_Window->GetNativeWindow()) {
    std::cerr << "[Aether] Window creation failed.\n";
    return;
  }

  // ============================================================
  // 2. CREATE THE VULKAN INSTANCE
  // ============================================================

  if (!m_VulkanInstance.Initialize()) {
    std::cerr << "[Aether] Vulkan initialization failed.\n";
    return;
  }

  // ============================================================
  // 3. CREATE THE VULKAN WINDOW SURFACE
  // ============================================================

  if (!m_Surface.Initialize(m_Window->GetNativeWindow(),
                            m_VulkanInstance.GetHandle())) {
    std::cerr << "[Aether] Vulkan surface initialization failed.\n";
    return;
  }

  // ============================================================
  // 4. SELECT THE PHYSICAL DEVICE
  // ============================================================

  if (!m_PhysicalDevice.Select(m_VulkanInstance.GetHandle())) {
    std::cerr << "[Aether] GPU selection failed.\n";
    return;
  }

  // ============================================================
  // 5. DISCOVER QUEUE FAMILIES
  // ============================================================

  if (!m_QueueFamilies.Find(m_PhysicalDevice.GetHandle(),
                            m_Surface.GetHandle())) {
    std::cerr << "[Aether] Queue family discovery failed.\n";
    return;
  }

  // ============================================================
  // 6. QUERY SWAPCHAIN SUPPORT
  // ============================================================

  if (!m_Swapchain.QuerySupport(m_PhysicalDevice.GetHandle(),
                                m_Surface.GetHandle())) {
    std::cerr << "[Aether] Swapchain support query failed.\n";
    return;
  }

  // ============================================================
  // 7. CREATE THE LOGICAL DEVICE
  // ============================================================

  if (!m_Device.Initialize(m_PhysicalDevice.GetHandle(), m_QueueFamilies)) {
    std::cerr << "[Aether] Logical device initialization failed.\n";
    return;
  }

  // ============================================================
  // CREATE AND POPULATE THE VERTEX BUFFER
  // ============================================================

  // Define the three vertices that form our triangle.
  // Each vertex contains two floating-point position coordinates.
  const Vertex vertices[] = {// Position (x, y, z)       // Color (r, g, b)
                             {-0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f},
                             {0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f},
                             {0.5f, 0.5f, 0.0f, 0.0f, 0.0f, 1.0f},
                             {-0.5f, 0.5f, 0.0f, 1.0f, 1.0f, 0.0f}};

  // Each index references a vertex in the vertex buffer.
  // Two triangles form the quad.
  const uint32_t indices[] = {0, 1, 2, 2, 3, 0};

  // Calculate the total size of the vertex array in bytes.
  const VkDeviceSize vertexBufferSize = sizeof(vertices);

  // Create a buffer intended to store vertex data.
  // Host-visible and host-coherent memory allows us to upload
  // data directly from the CPU.
  if (!m_VertexBuffer.Create(m_PhysicalDevice.GetHandle(), m_Device.GetHandle(),
                             vertexBufferSize,
                             VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                             VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                 VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
    std::cerr << "[Aether] Failed to create vertex buffer.\n";
    return;
  }

  // Copy the CPU vertex data into the allocated Vulkan memory.
  if (!m_VertexBuffer.CopyData(vertices, vertexBufferSize)) {
    std::cerr << "[Aether] Failed to upload vertex data.";
    return;
  }

  std::cout << "[Aether] Vertex buffer initialized successfully.\n";

  // Calculate the total size of the index array in bytes.
  const VkDeviceSize indexBufferSize = sizeof(indices);

  // Create a buffer specifically for storing mesh indices.
  if (!m_IndexBuffer.Create(m_PhysicalDevice.GetHandle(), m_Device.GetHandle(),
                            indexBufferSize, VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
    std::cerr << "[Aether] Failed to create index buffer.\n";
    return;
  }

  // Upload the index data into the buffer.
  if (!m_IndexBuffer.CopyData(indices, indexBufferSize)) {
    std::cerr << "[Aether] Failed to upload index data.\n";
    return;
  }

  std::cout << "[Aether] Index buffer initialized successfully.\n";

  // ============================================================
  // CREATE UNIFORM BUFFER
  // ============================================================

  // The uniform buffer stores three 4x4 transformation matrices:
  //   Model      - transforms an object into world space.
  //   View       - transforms world space into camera space.
  //   Projection - transforms camera space into clip space.
  //
  // UniformBufferObject is defined in:
  // Aether/Renderer/UniformBufferObject.hpp

  const VkDeviceSize uniformBufferSize = sizeof(UniformBufferObject);

  // Create a CPU-writable uniform buffer.
  //
  // HOST_VISIBLE:
  //   Allows the CPU to map and write the memory.
  //
  // HOST_COHERENT:
  //   Makes CPU writes visible to the GPU without manual flushing.

  if (!m_UniformBuffer.Create(m_PhysicalDevice.GetHandle(),
                              m_Device.GetHandle(), uniformBufferSize,
                              VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                              VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                  VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {

    std::cerr << "[Aether] Failed to create uniform buffer.\n";
    return;
  }

  // ============================================================
  // CREATE DESCRIPTOR SET LAYOUT
  // ============================================================

  // Describe the uniform buffer binding that our vertex shader
  // will use to access transformation matrices.
  //
  // Binding 0:
  //   - Resource: Uniform Buffer
  //   - Count:    1
  //   - Stage:    Vertex Shader

  VkDescriptorSetLayoutBinding uniformBufferBinding{};

  uniformBufferBinding.binding = 0;
  uniformBufferBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  uniformBufferBinding.descriptorCount = 1;
  uniformBufferBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
  uniformBufferBinding.pImmutableSamplers = nullptr;

  // Collect all descriptor bindings belonging to this layout.
  const std::vector<VkDescriptorSetLayoutBinding> descriptorBindings = {
      uniformBufferBinding};

  // Create the descriptor set layout.
  if (!m_DescriptorSetLayout.Create(m_Device.GetHandle(), descriptorBindings)) {
    std::cerr << "[Aether] Failed to create descriptor set layout.\n";
    return;
  }

  // ============================================================
  // CREATE GRAPHICS PIPELINE LAYOUT
  // ============================================================

  // The pipeline layout references our descriptor set layout.
  // The graphics pipeline will use this layout when binding
  // descriptor sets during rendering.

  const std::vector<VkDescriptorSetLayout> setLayouts = {
      m_DescriptorSetLayout.GetHandle()};

  if (!m_PipelineLayout.Create(m_Device.GetHandle(), setLayouts)) {
    std::cerr << "[Aether] Failed to create pipeline layout.\n";
    return;
  }

  // ============================================================
  // CREATE DESCRIPTOR POOL
  // ============================================================

  // We currently need:
  //   - 1 descriptor set
  //   - 1 uniform-buffer descriptor
  //
  // maxSets = 1:
  //   The pool can allocate one descriptor set.
  //
  // uniformBufferCount = 1:
  //   The pool can provide one uniform-buffer descriptor.

  if (!m_DescriptorPool.Create(m_Device.GetHandle(), 1, 1)) {

    std::cerr << "[Aether] Failed to create descriptor pool.\n";
    return;
  }

  // ============================================================
  // ALLOCATE DESCRIPTOR SET
  // ============================================================

  // Allocate a descriptor set using the layout we created earlier.
  //
  // The layout defines the expected resources:
  //   Set 0, Binding 0 -> Uniform Buffer

  if (!m_DescriptorPool.Allocate(m_DescriptorSetLayout.GetHandle(),
                                 m_DescriptorSet)) {

    std::cerr << "[Aether] Failed to allocate descriptor set.\n";
    return;
  }

  // ============================================================
  // CONNECT THE UNIFORM BUFFER TO THE DESCRIPTOR SET
  // ============================================================

  // Describe the region of the uniform buffer that the descriptor
  // will expose to the shader.
  VkDescriptorBufferInfo bufferInfo{};

  bufferInfo.buffer = m_UniformBuffer.GetHandle();
  bufferInfo.offset = 0;
  bufferInfo.range = sizeof(UniformBufferObject);

  // Describe the descriptor update.
  VkWriteDescriptorSet descriptorWrite{};

  descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;

  // Identify the descriptor set and binding to update.
  descriptorWrite.dstSet = m_DescriptorSet;
  descriptorWrite.dstBinding = 0;
  descriptorWrite.dstArrayElement = 0;

  // We are writing one uniform-buffer descriptor.
  descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  descriptorWrite.descriptorCount = 1;

  // Connect the descriptor to our buffer.
  descriptorWrite.pBufferInfo = &bufferInfo;

  // Apply the update.
  // This updates descriptor metadata; it does not copy the buffer contents.
  vkUpdateDescriptorSets(m_Device.GetHandle(), 1, &descriptorWrite, 0, nullptr);

  // ============================================================
  // 8. LOAD SHADER MODULES
  // ============================================================

  // Load the compiled vertex shader.
  // GLSL source -> SPIR-V bytecode -> Vulkan shader module.
  if (!m_VertexShader.Load(m_Device.GetHandle(),
                           "assets/shaders/triangle.vert.spv")) {
    std::cerr << "[Aether] Failed to load vertex shader.\n";
    return;
  }

  // Load the compiled fragment shader.
  if (!m_FragmentShader.Load(m_Device.GetHandle(),
                             "assets/shaders/triangle.frag.spv")) {
    std::cerr << "[Aether] Failed to load fragment shader.\n";
    return;
  }

  // ============================================================
  // 9. CREATE THE COMMAND POOL
  // ============================================================

  if (!m_CommandPool.Initialize(m_Device.GetHandle(),
                                m_QueueFamilies.GetGraphicsFamily().value())) {
    std::cerr << "[Aether] Failed to create Vulkan command pool.\n";
    return;
  }

  // ============================================================
  // 10. RETRIEVE THE WINDOW DIMENSIONS
  // ============================================================

  int width = 0;
  int height = 0;

  if (!m_Window->GetSizeInPixels(width, height)) {
    std::cerr << "[Aether] Failed to retrieve window dimensions.\n";
    return;
  }

  if (width <= 0 || height <= 0) {
    std::cerr << "[Aether] Invalid window dimensions.\n";
    return;
  }

  const uint32_t swapchainWidth = static_cast<uint32_t>(width);
  const uint32_t swapchainHeight = static_cast<uint32_t>(height);

  // ============================================================
  // 11. CREATE THE VULKAN SWAPCHAIN
  // ============================================================

  if (!m_Swapchain.Create(m_PhysicalDevice.GetHandle(), m_Device.GetHandle(),
                          m_Surface.GetHandle(), m_QueueFamilies,
                          swapchainWidth, swapchainHeight)) {
    std::cerr << "[Aether] Vulkan swapchain creation failed.\n";
    return;
  }

  // ============================================================
  // INITIALIZE UNIFORM BUFFER DATA
  // ============================================================

  // Create the object's world transform.
  Transform transform;

  // Derive the camera aspect ratio from the actual swapchain dimensions.
  const VkExtent2D swapchainExtent = m_Swapchain.GetExtent();

  m_Camera.aspectRatio = static_cast<float>(swapchainExtent.width) /
                         static_cast<float>(swapchainExtent.height);

  // Calculate the initial transformation matrices.
  m_UniformBufferData.model = transform.GetModelMatrix();
  m_UniformBufferData.view = m_Camera.GetViewMatrix();
  m_UniformBufferData.projection = m_Camera.GetProjectionMatrix();

  if (!m_UniformBuffer.CopyData(&m_UniformBufferData,
                                sizeof(m_UniformBufferData))) {
    std::cerr << "[Aether] Failed to upload uniform buffer data.\n";
    return;
  }

  std::cout << "[Aether] Uniform buffer initialized successfully.\n";

  // ============================================================
  // 12. CREATE SWAPCHAIN IMAGE VIEWS
  // ============================================================

  if (!m_ImageViews.Initialize(m_Device.GetHandle(), m_Swapchain.GetImages(),
                               m_Swapchain.GetImageFormat())) {
    std::cerr << "[Aether] Failed to create Vulkan image views.\n";
    return;
  }

  // Create the depth image using the current swapchain dimensions.
  const VkExtent2D depthExtent = m_Swapchain.GetExtent();

  // Use a commonly supported depth format for the depth attachment.
  const VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;

  VkFormatProperties depthFormatProperties{};

  vkGetPhysicalDeviceFormatProperties(m_PhysicalDevice.GetHandle(),
                                      VK_FORMAT_D32_SFLOAT,
                                      &depthFormatProperties);

  if (!(depthFormatProperties.optimalTilingFeatures &
        VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)) {
    std::cerr << "[Aether] VK_FORMAT_D32_SFLOAT is not supported "
                 "for depth attachments.\n";
    return;
  }

  std::cout << "[Aether] VK_FORMAT_D32_SFLOAT is supported.\n";

  if (!m_DepthImage.Create(m_PhysicalDevice.GetHandle(), m_Device.GetHandle(),
                           depthExtent, depthFormat, VK_IMAGE_TILING_OPTIMAL,
                           VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                           VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                           VK_IMAGE_ASPECT_DEPTH_BIT)) {
    std::cerr << "[Aether] Failed to create depth image.\n";
    return;
  }

  std::cout << "[Aether] Depth image initialized successfully.\n";

  // ---------------------------------------------------------
  // Create graphics pipeline
  // ---------------------------------------------------------

  if (!m_GraphicsPipeline.Create(
          m_Device.GetHandle(), m_PipelineLayout.GetHandle(),
          m_VertexShader.GetHandle(), m_FragmentShader.GetHandle(),
          m_Swapchain.GetImageFormat(), VK_FORMAT_D32_SFLOAT)) {
    std::cerr << "[Aether] Failed to create graphics pipeline.\n";
    ;
    return;
  }

  // ============================================================
  // 13. ALLOCATE COMMAND BUFFERS
  // ============================================================

  // Allocate one command buffer per swapchain image.
  //
  // This lets us associate a command buffer with the image
  // returned by vkAcquireNextImageKHR.
  const uint32_t imageCount =
      static_cast<uint32_t>(m_Swapchain.GetImages().size());

  if (imageCount == 0) {
    std::cerr << "[Aether] Swapchain contains no images.\n";
    return;
  }

  if (!m_CommandBuffers.Initialize(m_Device.GetHandle(),
                                   m_CommandPool.GetHandle(), imageCount)) {
    std::cerr << "[Aether] Failed to allocate Vulkan command buffers.\n";
    return;
  }

  // ============================================================
  // 14. CREATE SYNCHRONIZATION OBJECTS
  // ============================================================

  // We allow the CPU to prepare up to two frames while the GPU
  // processes previously submitted frames.
  constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 1;

  if (!m_SyncObjects.Initialize(m_Device.GetHandle(), MAX_FRAMES_IN_FLIGHT,
                                imageCount)) {
    std::cerr
        << "[Aether] Failed to initialize Vulkan synchronization objects.\n";
    return;
  }

  // Track the fence associated with each swapchain image.
  //
  // VK_NULL_HANDLE means that the image has not yet been
  // submitted for rendering.
  m_ImagesInFlight.assign(imageCount, VK_NULL_HANDLE);

  // ============================================================
  // 15. VALIDATE AND REPORT SWAPCHAIN CONFIGURATION
  // ============================================================

  // Report the actual swapchain dimensions selected by Vulkan.
  const VkExtent2D extent = m_Swapchain.GetExtent();

  std::cout << "[Aether] Vulkan initialization completed successfully.\n";
  std::cout << "[Aether] Swapchain image count: " << imageCount << '\n';
  std::cout << "[Aether] Swapchain extent: " << extent.width << " x "
            << extent.height << '\n';

  // Do not enter rendering with an invalid extent.
  if (extent.width == 0 || extent.height == 0) {
    std::cerr << "[Aether] Swapchain extent is zero. "
              << "Check VulkanSwapchain::Create().\n";
    return;
  }

  // ============================================================
  // 16. APPLICATION MAIN LOOP
  // ============================================================

  m_Running = true;

  // Performance counter provides high-resolution frame timing.
  uint64_t previousFrameTime = SDL_GetPerformanceCounter();

  while (m_Running && !m_Window->ShouldClose()) {
    const uint64_t currentFrameTime = SDL_GetPerformanceCounter();

    const float deltaTime = Time::Update();
    // --------------------------------------------------------
    // PROCESS WINDOW EVENTS
    // --------------------------------------------------------

    // Process SDL events, including window resize events.
    m_Window->PollEvents();

    // --------------------------------------------------------
    // CAMERA MOVEMENT
    // --------------------------------------------------------

    // Update camera navigation using the current input state.
    m_CameraController.Update(m_Camera, *m_Window, deltaTime);

    // --------------------------------------------------------
    // HANDLE FRAMEBUFFER RESIZE
    // --------------------------------------------------------

    // Recreate swapchain-dependent resources when the framebuffer
    // dimensions change.
    if (m_Window->ConsumeFramebufferResized()) {
      int width = 0;
      int height = 0;

      m_Window->GetSizeInPixels(width, height);

      const VkExtent2D currentExtent = m_Swapchain.GetExtent();

      if (width != static_cast<int>(currentExtent.width) ||
          height != static_cast<int>(currentExtent.height)) {
        std::cout << "[Aether] Framebuffer dimensions changed. "
                  << "Recreating swapchain.\n";

        if (!RecreateSwapchain()) {
          std::cerr << "[Aether] Swapchain recreation failed.\n";
          m_Running = false;
        }
      } else {
        std::cout << "[Aether] Ignoring redundant resize notification. "
                  << "Framebuffer dimensions are unchanged.\n";
      }
    }

    // --------------------------------------------------------
    // RENDER AND PRESENT
    // --------------------------------------------------------

    if (m_Running && !DrawFrame()) {
      std::cerr << "[Aether] Frame rendering failed. "
                << "Stopping application.\n";

      m_Running = false;
    }
  }

  m_Running = false;
}

// ============================================================
// FRAME RENDERING AND PRESENTATION
// ============================================================

bool Application::DrawFrame() {
  // Wait until the GPU has finished processing the previous
  // submission associated with the current frame slot.
  if (!m_SyncObjects.WaitForFrame(m_CurrentFrame)) {
    std::cerr << "[Aether] Failed to wait for the frame fence.\n";
    return false;
  }

  // Refresh camera matrices before recording this frame's draw commands.
  m_UniformBufferData.view = m_Camera.GetViewMatrix();
  m_UniformBufferData.projection = m_Camera.GetProjectionMatrix();

  if (!m_UniformBuffer.CopyData(&m_UniformBufferData,
                                sizeof(m_UniformBufferData))) {
    std::cerr << "[Aether] Failed to update camera uniform buffer.\n";
    return false;
  }

  // Acquire an available image from the swapchain.
  //
  // m_CurrentFrame identifies synchronization resources.
  // imageIndex identifies the actual swapchain image.
  // These indices are not interchangeable.

  uint32_t imageIndex = 0;

  const VkSemaphore imageAvailableSemaphore =
      m_SyncObjects.GetImageAvailableSemaphore(m_CurrentFrame);

  const VkResult acquireResult = vkAcquireNextImageKHR(
      m_Device.GetHandle(), m_Swapchain.GetHandle(), UINT64_MAX,
      imageAvailableSemaphore, VK_NULL_HANDLE, &imageIndex);

  if (acquireResult == VK_ERROR_OUT_OF_DATE_KHR) {
    std::cout
        << "[Aether] Swapchain is out of date during image acquisition.\n";
    return RecreateSwapchain();
  }

  if (acquireResult != VK_SUCCESS && acquireResult != VK_SUBOPTIMAL_KHR) {
    std::cerr << "[Aether] Failed to acquire a swapchain image. "
              << "VkResult: " << acquireResult << '\n';
    return false;
  }

  const bool swapchainSuboptimal = acquireResult == VK_SUBOPTIMAL_KHR;

  // Validate the acquired image index before accessing
  // resources associated with that swapchain image.

  if (imageIndex >= m_ImagesInFlight.size() ||
      imageIndex >= m_CommandBuffers.GetBuffers().size() ||
      imageIndex >= m_ImageViews.GetViews().size() ||
      imageIndex >= m_SyncObjects.GetSwapchainImageCount()) {
    std::cerr << "[Aether] Acquired image index is out of range.\n";
    return false;
  }

  // Wait for any previous submission that used this particular
  // swapchain image to finish before reusing its resources.

  const VkFence imageFence = m_ImagesInFlight[imageIndex];

  if (imageFence != VK_NULL_HANDLE) {
    const VkResult waitResult = vkWaitForFences(
        m_Device.GetHandle(), 1, &imageFence, VK_TRUE, UINT64_MAX);

    if (waitResult != VK_SUCCESS) {
      std::cerr << "[Aether] Failed to wait for the acquired image fence. "
                << "VkResult: " << waitResult << '\n';
      return false;
    }
  }

  // Retrieve the command buffer associated with the acquired image.

  const VkCommandBuffer commandBuffer =
      m_CommandBuffers.GetBuffers()[imageIndex];

  // Reset and begin recording commands into this command buffer.

  if (!m_CommandBuffers.Reset(imageIndex)) {
    std::cerr << "[Aether] Failed to reset command buffer.\n";
    return false;
  }

  if (!m_CommandBuffers.BeginRecording(imageIndex)) {
    std::cerr << "[Aether] Failed to begin command buffer recording.\n";
    return false;
  }

  // Transition the swapchain image into a layout suitable
  // for color attachment rendering.
  //
  // We do not preserve previous frame contents because
  // the attachment will be cleared before drawing.

  if (!m_CommandBuffers.TransitionImageLayout(
          imageIndex, m_Swapchain.GetImages()[imageIndex],
          VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
          VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
          VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0,
          VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_IMAGE_ASPECT_COLOR_BIT)) {
    std::cerr << "[Aether] Failed to record image layout transition.\n";
    return false;
  }

  // Transition the depth image before Dynamic Rendering uses it.
  if (!m_CommandBuffers.TransitionImageLayout(
          imageIndex, m_DepthImage.GetImage(), VK_IMAGE_LAYOUT_UNDEFINED,
          VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
          VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
          VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT, 0,
          VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
              VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
          VK_IMAGE_ASPECT_DEPTH_BIT)) {
    std::cerr << "[Aether] Failed to transition depth image layout.\n";
    return false;
  }

  // Configure the color attachment used by Dynamic Rendering.

  const VkImageView imageView = m_ImageViews.GetViews()[imageIndex];

  VkClearValue clearColor{};
  clearColor.color.float32[0] = 0.08f;
  clearColor.color.float32[1] = 0.04f;
  clearColor.color.float32[2] = 0.16f;
  clearColor.color.float32[3] = 1.0f;

  VkRenderingAttachmentInfo colorAttachment{};
  colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;

  colorAttachment.imageView = imageView;
  colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

  colorAttachment.resolveMode = VK_RESOLVE_MODE_NONE;
  colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  colorAttachment.clearValue = clearColor;

  // Configure the depth attachment used by depth testing.
  VkRenderingAttachmentInfo depthAttachment{};

  depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;

  // Use the image view owned by our VulkanImage.
  depthAttachment.imageView = m_DepthImage.GetImageView();

  // The image was transitioned to this layout before rendering.
  depthAttachment.imageLayout =
      VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

  // Clear depth to 1.0 before drawing.
  // With VK_COMPARE_OP_LESS, fragments closer to the camera pass.
  depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;

  // We don't need to preserve depth values after rendering.
  depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;

  depthAttachment.clearValue.depthStencil.depth = 1.0f;
  depthAttachment.clearValue.depthStencil.stencil = 0;

  // Configure the rendering area using the actual swapchain extent.

  const VkExtent2D extent = m_Swapchain.GetExtent();

  if (extent.width == 0 || extent.height == 0) {
    std::cerr << "[Aether] Cannot render: swapchain extent is zero.\n";
    return false;
  }

  VkRenderingInfo renderingInfo{};
  renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;

  renderingInfo.renderArea.offset = {0, 0};
  renderingInfo.renderArea.extent = extent;
  renderingInfo.layerCount = 1;

  renderingInfo.colorAttachmentCount = 1;
  renderingInfo.pColorAttachments = &colorAttachment;
  renderingInfo.pDepthAttachment = &depthAttachment;

  // Begin Dynamic Rendering.
  //
  // The configured attachment will be cleared to clearColor.
  // Subsequent draw commands will render into this attachment.

  vkCmdBeginRendering(commandBuffer, &renderingInfo);

  // Bind the graphics pipeline.
  //
  // This provides the shaders and fixed-function state
  // required to execute our draw commands.

  vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                    m_GraphicsPipeline.GetHandle());

  // Bind the descriptor set containing our uniform buffer.
  //
  // Set 0, Binding 0:
  // UniformBufferObject containing model, view and projection matrices.

  vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                          m_PipelineLayout.GetHandle(), 0, 1, &m_DescriptorSet,
                          0, nullptr);

  // Bind the vertex buffer containing triangle vertex data.
  //
  // Binding 0 corresponds to the vertex input binding
  // configured when creating the graphics pipeline.

  const VkBuffer vertexBuffer = m_VertexBuffer.GetHandle();
  const VkDeviceSize vertexOffset = 0;

  vkCmdBindVertexBuffers(commandBuffer, 0, 1, &vertexBuffer, &vertexOffset);

  // Bind the index buffer used to retrieve vertices during indexed drawing.
  vkCmdBindIndexBuffer(commandBuffer, m_IndexBuffer.GetHandle(), 0,
                       VK_INDEX_TYPE_UINT32);

  // Configure the viewport.
  //
  // The viewport maps normalized device coordinates
  // produced by the vertex shader to framebuffer coordinates.

  VkViewport viewport{};

  viewport.x = 0.0f;
  viewport.y = 0.0f;
  viewport.width = static_cast<float>(extent.width);
  viewport.height = static_cast<float>(extent.height);

  viewport.minDepth = 0.0f;
  viewport.maxDepth = 1.0f;

  vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

  // Configure the scissor rectangle.
  //
  // Pixels outside this rectangle will not be affected
  // by rasterization.

  VkRect2D scissor{};

  scissor.offset = {0, 0};
  scissor.extent = extent;

  vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

  // Issue the draw call.
  //
  // vertexCount   = 3 : Read three vertices.
  // instanceCount = 1 : Draw one instance.
  // firstVertex   = 0 : Start at the first vertex.
  // firstInstance = 0 : Start at the first instance.

  // Draw the quad using the indices stored in the index buffer.
  vkCmdDrawIndexed(commandBuffer,
                   6, // Number of indices to consume.
                   1, // Number of instances.
                   0, // First index.
                   0, // Vertex offset.
                   0  // First instance.
  );

  // Finish Dynamic Rendering.

  vkCmdEndRendering(commandBuffer);

  // Transition the rendered image into the layout required
  // by the presentation engine.

  if (!m_CommandBuffers.TransitionImageLayout(
          imageIndex, m_Swapchain.GetImages()[imageIndex],
          VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
          VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
          VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
          VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
          VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0, VK_IMAGE_ASPECT_COLOR_BIT)) {
    std::cerr << "[Aether] Failed to transition image to PRESENT_SRC_KHR.\n";
    return false;
  }

  // Finish recording the command buffer.

  if (!m_CommandBuffers.EndRecording(imageIndex)) {
    std::cerr << "[Aether] Failed to end command buffer recording.\n";
    return false;
  }

  // Prepare queue submission synchronization.
  //
  // The graphics queue waits for the acquired image to become
  // available before executing the rendering commands.

  const VkSemaphore waitSemaphore =
      m_SyncObjects.GetImageAvailableSemaphore(m_CurrentFrame);

  const VkPipelineStageFlags waitStage =
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

  // The presentation operation will wait for this semaphore.
  // It is associated with the acquired swapchain image.

  const VkSemaphore signalSemaphore =
      m_SyncObjects.GetRenderFinishedSemaphore(imageIndex);

  const VkFence inFlightFence = m_SyncObjects.GetInFlightFence(m_CurrentFrame);

  // Associate the acquired image with the fence for this submission.

  m_ImagesInFlight[imageIndex] = inFlightFence;

  VkSubmitInfo submitInfo{};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

  submitInfo.waitSemaphoreCount = 1;
  submitInfo.pWaitSemaphores = &waitSemaphore;
  submitInfo.pWaitDstStageMask = &waitStage;

  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &commandBuffer;

  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = &signalSemaphore;

  // Reset the fence immediately before submission.
  //
  // It will become signaled again after the GPU finishes
  // executing this command buffer.

  if (!m_SyncObjects.ResetFrameFence(m_CurrentFrame)) {
    std::cerr << "[Aether] Failed to reset frame fence.\n";
    return false;
  }

  const VkResult submitResult =
      vkQueueSubmit(m_Device.GetGraphicsQueue(), 1, &submitInfo, inFlightFence);

  if (submitResult != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to submit command buffer. "
              << "VkResult: " << submitResult << '\n';
    return false;
  }

  // Present the rendered swapchain image.
  //
  // The presentation queue waits for the rendering submission
  // to signal signalSemaphore.

  VkPresentInfoKHR presentInfo{};
  presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

  presentInfo.waitSemaphoreCount = 1;
  presentInfo.pWaitSemaphores = &signalSemaphore;

  const VkSwapchainKHR swapchain = m_Swapchain.GetHandle();

  presentInfo.swapchainCount = 1;
  presentInfo.pSwapchains = &swapchain;
  presentInfo.pImageIndices = &imageIndex;

  const VkResult presentResult =
      vkQueuePresentKHR(m_Device.GetPresentQueue(), &presentInfo);

  // Advance to the next synchronization frame slot.

  m_CurrentFrame = (m_CurrentFrame + 1) % m_SyncObjects.GetFramesInFlight();

  // Handle swapchain recreation requests.

  const bool presentOutOfDate = presentResult == VK_ERROR_OUT_OF_DATE_KHR;

  const bool presentSuboptimal = presentResult == VK_SUBOPTIMAL_KHR;

  const bool framebufferResized = m_Window->ConsumeFramebufferResized();

  if (presentResult != VK_SUCCESS && presentResult != VK_SUBOPTIMAL_KHR &&
      presentResult != VK_ERROR_OUT_OF_DATE_KHR) {
    std::cerr << "[Aether] Failed to present swapchain image. "
              << "VkResult: " << presentResult << '\n';
    return false;
  }

  if (presentOutOfDate || presentSuboptimal || swapchainSuboptimal ||
      framebufferResized) {
    std::cout << "[Aether] Swapchain recreation requested.\n";

    if (presentOutOfDate)
      std::cout << "  - Presentation returned VK_ERROR_OUT_OF_DATE_KHR\n";

    if (presentSuboptimal)
      std::cout << "  - Presentation returned VK_SUBOPTIMAL_KHR\n";

    if (swapchainSuboptimal)
      std::cout << "  - Image acquisition returned VK_SUBOPTIMAL_KHR\n";

    if (framebufferResized)
      std::cout << "  - Framebuffer resize event detected\n";

    if (!RecreateSwapchain()) {
      std::cerr << "[Aether] Failed to recreate swapchain.\n";
      return false;
    }
  }

  return true;
}

// ============================================================
// SWAPCHAIN RECREATION
// ============================================================

bool Application::RecreateSwapchain() {
  std::cout << "[Aether] Recreating swapchain...\n";

  // ============================================================
  // 1. WAIT FOR GPU OPERATIONS TO FINISH
  // ============================================================

  // The GPU or presentation queue may still be using resources
  // belonging to the current swapchain.
  //
  // Wait until all device operations finish before destroying
  // swapchain-dependent resources.
  if (!m_Device.WaitIdle()) {
    std::cerr << "[Aether] Failed to wait for device idle.\n";
    return false;
  }

  // ============================================================
  // 2. DESTROY OLD SWAPCHAIN-DEPENDENT RESOURCES
  // ============================================================

  // Destroy synchronization objects associated with the old
  // swapchain image count.
  m_SyncObjects.Destroy();

  // Command buffers contain recorded commands referencing old
  // swapchain images. Destroy them before destroying the images.
  m_CommandBuffers.Destroy();

  // Image views reference images owned by the old swapchain.
  m_ImageViews.Destroy();

  m_DepthImage.Destroy();

  // Destroy the old swapchain after its image views are gone.
  m_Swapchain.Destroy();

  // ============================================================
  // 3. WAIT FOR A VALID FRAMEBUFFER SIZE
  // ============================================================

  int width = 0;
  int height = 0;

  // A minimized window may temporarily have zero drawable pixels.
  // Vulkan cannot create a useful swapchain with a zero extent.
  //
  // Continue processing events until the window is restored.
  while (true) {
    if (m_Window->ShouldClose()) {
      return false;
    }

    if (!m_Window->GetSizeInPixels(width, height)) {
      std::cerr << "[Aether] Failed to retrieve window dimensions.\n";
      return false;
    }

    if (width > 0 && height > 0) {
      break;
    }

    m_Window->PollEvents();
    SDL_Delay(16);
  }

  const uint32_t swapchainWidth = static_cast<uint32_t>(width);
  const uint32_t swapchainHeight = static_cast<uint32_t>(height);

  // ============================================================
  // 4. REFRESH SWAPCHAIN SUPPORT
  // ============================================================

  // Surface capabilities, formats, and present modes may have
  // changed after a window or display configuration change.
  //
  // Query them again before creating the replacement swapchain.
  if (!m_Swapchain.QuerySupport(m_PhysicalDevice.GetHandle(),
                                m_Surface.GetHandle())) {
    std::cerr << "[Aether] Failed to refresh swapchain support.\n";
    return false;
  }

  // ============================================================
  // 5. CREATE THE REPLACEMENT SWAPCHAIN
  // ============================================================

  if (!m_Swapchain.Create(m_PhysicalDevice.GetHandle(), m_Device.GetHandle(),
                          m_Surface.GetHandle(), m_QueueFamilies,
                          swapchainWidth, swapchainHeight)) {
    std::cerr << "[Aether] Failed to recreate swapchain.\n";
    return false;
  }
  // Recreate the depth image using the new swapchain dimensions.
  const VkExtent2D depthExtent = m_Swapchain.GetExtent();

  if (!m_DepthImage.Create(
          m_PhysicalDevice.GetHandle(), m_Device.GetHandle(), depthExtent,
          VK_FORMAT_D32_SFLOAT, VK_IMAGE_TILING_OPTIMAL,
          VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
          VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VK_IMAGE_ASPECT_DEPTH_BIT)) {
    std::cerr << "[Aether] Failed to recreate depth image.\n";
    return false;
  }

  std::cout << "[Aether] Depth image recreated successfully.\n";

  // Validate the extent returned by the swapchain implementation.
  const VkExtent2D extent = m_Swapchain.GetExtent();

  std::cout << "[Aether] New swapchain extent: " << extent.width << " x "
            << extent.height << '\n';

  if (extent.width == 0 || extent.height == 0) {
    std::cerr << "[Aether] Recreated swapchain has a zero extent.\n";
    return false;
  }

  // ============================================================
  // 6. RECREATE SWAPCHAIN IMAGE VIEWS
  // ============================================================

  if (!m_ImageViews.Initialize(m_Device.GetHandle(), m_Swapchain.GetImages(),
                               m_Swapchain.GetImageFormat())) {
    std::cerr << "[Aether] Failed to recreate image views.\n";
    return false;
  }

  // ============================================================
  // 7. REALLOCATE COMMAND BUFFERS
  // ============================================================

  // The replacement swapchain may contain a different number
  // of images. Allocate one command buffer for each new image.
  const uint32_t imageCount =
      static_cast<uint32_t>(m_Swapchain.GetImages().size());

  if (imageCount == 0) {
    std::cerr << "[Aether] Recreated swapchain contains no images.\n";
    return false;
  }

  if (!m_CommandBuffers.Initialize(m_Device.GetHandle(),
                                   m_CommandPool.GetHandle(), imageCount)) {
    std::cerr << "[Aether] Failed to reallocate command buffers.\n";
    return false;
  }

  // ============================================================
  // 8. RECREATE SYNCHRONIZATION OBJECTS
  // ============================================================

  // Keep the same number of frames in flight.
  //
  // The render-finished semaphore collection is recreated using
  // the new swapchain image count.
  constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 1;

  if (!m_SyncObjects.Initialize(m_Device.GetHandle(), MAX_FRAMES_IN_FLIGHT,
                                imageCount)) {
    std::cerr << "[Aether] Failed to recreate synchronization objects.\n";
    return false;
  }

  // Reset image-fence tracking.
  // None of the replacement swapchain images have been submitted yet.
  m_ImagesInFlight.assign(imageCount, VK_NULL_HANDLE);

  // There are deliberately NO initial image transitions here.
  //
  // An image must be acquired from the swapchain before we record
  // and submit commands that transition or render into it.
  //
  // DrawFrame() handles the image transition after acquisition.

  std::cout << "[Aether] Swapchain recreated successfully.\n";
  std::cout << "[Aether] New swapchain image count: " << imageCount << '\n';

  return true;
}

} // namespace Aether
