
#include <Aether/Renderer/Vertex.hpp>
#include <Aether/Renderer/Vulkan/VulkanGraphicsPipeline.hpp>
#include <cstddef>

#include <iostream>
#include <vulkan/vulkan_core.h>

namespace Aether {
VulkanGraphicsPipeline::~VulkanGraphicsPipeline() { Destroy(); }

bool VulkanGraphicsPipeline::Create(VkDevice device,
                                    VkPipelineLayout pipelineLayout,
                                    VkShaderModule vertexShader,
                                    VkShaderModule fragmentShader,
                                    VkFormat colorFormat,
                                    VkFormat depthFormat) {
  // ---------------------------------------------------------
  // 1. Validate creation parameters
  // ---------------------------------------------------------

  if (device == VK_NULL_HANDLE || pipelineLayout == VK_NULL_HANDLE ||
      vertexShader == VK_NULL_HANDLE || fragmentShader == VK_NULL_HANDLE ||
      colorFormat == VK_FORMAT_UNDEFINED ||
      depthFormat == VK_FORMAT_UNDEFINED) {
    std::cerr << "[VulkanGraphicsPipeline] Invalid creation parameters.\n";
    return false;
  }

  Destroy();

  // ---------------------------------------------------------
  // 2. Shader stages
  // ---------------------------------------------------------

  VkPipelineShaderStageCreateInfo vertexStage{};
  vertexStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  vertexStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
  vertexStage.module = vertexShader;
  vertexStage.pName = "main";

  VkPipelineShaderStageCreateInfo fragmentStage{};
  fragmentStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  fragmentStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
  fragmentStage.module = fragmentShader;
  fragmentStage.pName = "main";

  VkPipelineShaderStageCreateInfo shaderStages[] = {vertexStage, fragmentStage};

  // ---------------------------------------------------------
  // 3. Vertex input
  // ---------------------------------------------------------

  // Describes how vertex data is laid out in the vertex buffer.
  //
  // We use one vertex buffer (binding 0).
  // Each vertex contains:
  //   - Position: 3 floats (x, y, z)
  //   - Color:    3 floats (r, g, b)
  //
  // sizeof(Vertex) automatically accounts for the complete
  // size of one vertex, so Vulkan knows how far to advance
  // when fetching the next vertex.
  VkVertexInputBindingDescription bindingDescription{};
  bindingDescription.binding = 0;
  bindingDescription.stride = sizeof(Vertex);
  bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

  // Attribute 0: Position (x, y, z).
  //
  // The vertex shader receives this attribute at location 0.
  // Three 32-bit floats represent a 3D position.
  VkVertexInputAttributeDescription positionAttribute{};
  positionAttribute.binding = 0;
  positionAttribute.location = 0;
  positionAttribute.format = VK_FORMAT_R32G32B32_SFLOAT;
  positionAttribute.offset = offsetof(Vertex, x);

  // Attribute 1: Color (r, g, b).
  //
  // The vertex shader receives this attribute at location 1.
  // Three 32-bit floats represent the RGB color.
  VkVertexInputAttributeDescription colorAttribute{};
  colorAttribute.binding = 0;
  colorAttribute.location = 1;
  colorAttribute.format = VK_FORMAT_R32G32B32_SFLOAT;
  colorAttribute.offset = offsetof(Vertex, r);

  // Both attributes are fetched from the same vertex buffer.
  // Their offsets determine where each attribute begins
  // within an individual Vertex structure.
  const VkVertexInputAttributeDescription attributeDescriptions[] = {
      positionAttribute, colorAttribute};

  // Configure the graphics pipeline's vertex input state.
  VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
  vertexInputInfo.sType =
      VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

  vertexInputInfo.vertexBindingDescriptionCount = 1;
  vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;

  vertexInputInfo.vertexAttributeDescriptionCount = 2;
  vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions;
  // ---------------------------------------------------------
  // 4. Input assembly
  // ---------------------------------------------------------

  // Interpret every group of three vertices as one triangle.
  VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
  inputAssembly.sType =
      VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
  inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  inputAssembly.primitiveRestartEnable = VK_FALSE;

  // ---------------------------------------------------------
  // 5. Viewport and scissor
  // ---------------------------------------------------------

  // These are dynamic states. Their actual values will be
  // supplied while recording the command buffer.

  VkPipelineViewportStateCreateInfo viewportState{};
  viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
  viewportState.viewportCount = 1;
  viewportState.scissorCount = 1;

  // ---------------------------------------------------------
  // 6. Rasterization
  // ---------------------------------------------------------

  VkPipelineRasterizationStateCreateInfo rasterizer{};
  rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;

  rasterizer.depthClampEnable = VK_FALSE;
  rasterizer.rasterizerDiscardEnable = VK_FALSE;

  rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
  rasterizer.lineWidth = 1.0f;

  // Disable back-face culling for the initial triangle.
  rasterizer.cullMode = VK_CULL_MODE_NONE;

  rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
  rasterizer.depthBiasEnable = VK_FALSE;

  // ---------------------------------------------------------
  // 7. Multisampling
  // ---------------------------------------------------------

  // Start without multisampling.
  VkPipelineMultisampleStateCreateInfo multisampling{};
  multisampling.sType =
      VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
  multisampling.sampleShadingEnable = VK_FALSE;
  multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

  // Configure depth testing and depth writing.
  VkPipelineDepthStencilStateCreateInfo depthStencil{};

  depthStencil.sType =
      VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;

  // Enable depth testing so fragments behind existing geometry are rejected.
  depthStencil.depthTestEnable = VK_TRUE;

  // Store depth values for subsequent depth comparisons.
  depthStencil.depthWriteEnable = VK_TRUE;

  // A fragment passes when its depth is smaller than the stored depth.
  depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;

  // We are not using depth bounds testing or stencil testing.
  depthStencil.depthBoundsTestEnable = VK_FALSE;
  depthStencil.stencilTestEnable = VK_FALSE;

  // ---------------------------------------------------------
  // 8. Color blending
  // ---------------------------------------------------------

  // Write the fragment shader's RGBA output directly
  // into the color attachment without blending.

  VkPipelineColorBlendAttachmentState colorBlendAttachment{};
  colorBlendAttachment.colorWriteMask =
      VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
      VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

  colorBlendAttachment.blendEnable = VK_FALSE;

  VkPipelineColorBlendStateCreateInfo colorBlending{};
  colorBlending.sType =
      VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
  colorBlending.logicOpEnable = VK_FALSE;
  colorBlending.attachmentCount = 1;
  colorBlending.pAttachments = &colorBlendAttachment;

  // ---------------------------------------------------------
  // 9. Dynamic states
  // ---------------------------------------------------------

  // The viewport and scissor will be configured for each frame.
  VkDynamicState dynamicStateValues[] = {VK_DYNAMIC_STATE_VIEWPORT,
                                         VK_DYNAMIC_STATE_SCISSOR};

  VkPipelineDynamicStateCreateInfo dynamicState{};
  dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
  dynamicState.dynamicStateCount = 2;
  dynamicState.pDynamicStates = dynamicStateValues;

  // ---------------------------------------------------------
  // 10. Dynamic rendering configuration
  // ---------------------------------------------------------

  // We use Vulkan Dynamic Rendering instead of a traditional
  // VkRenderPass. Specify the color attachment format here.

  VkPipelineRenderingCreateInfo renderingInfo{};
  renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
  renderingInfo.colorAttachmentCount = 1;
  renderingInfo.pColorAttachmentFormats = &colorFormat;
  renderingInfo.depthAttachmentFormat = depthFormat;

  // ---------------------------------------------------------
  // 11. Graphics pipeline configuration
  // ---------------------------------------------------------

  VkGraphicsPipelineCreateInfo pipelineInfo{};
  pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;

  pipelineInfo.pNext = &renderingInfo;

  pipelineInfo.stageCount = 2;
  pipelineInfo.pStages = shaderStages;

  pipelineInfo.pVertexInputState = &vertexInputInfo;
  pipelineInfo.pInputAssemblyState = &inputAssembly;
  pipelineInfo.pViewportState = &viewportState;
  pipelineInfo.pRasterizationState = &rasterizer;
  pipelineInfo.pMultisampleState = &multisampling;

  // This triangle does not use depth testing or stencil testing.
  pipelineInfo.pDepthStencilState = &depthStencil;

  pipelineInfo.pColorBlendState = &colorBlending;
  pipelineInfo.pDynamicState = &dynamicState;

  pipelineInfo.layout = pipelineLayout;

  // Dynamic rendering means no traditional render pass is used.
  pipelineInfo.renderPass = VK_NULL_HANDLE;
  pipelineInfo.subpass = 0;

  pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
  pipelineInfo.basePipelineIndex = -1;

  // ---------------------------------------------------------
  // 12. Create the graphics pipeline
  // ---------------------------------------------------------

  if (vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo,
                                nullptr, &m_Pipeline) != VK_SUCCESS) {
    std::cerr
        << "[VulkanGraphicsPipeline] Failed to create graphics pipeline.\n";
    return false;
  }

  m_Device = device;

  std::cout << "[VulkanGraphicsPipeline] Created successfully.\n";

  return true;
}

void VulkanGraphicsPipeline::Destroy() {
  // A pipeline must be destroyed before its logical device.
  if (m_Pipeline != VK_NULL_HANDLE) {
    vkDestroyPipeline(m_Device, m_Pipeline, nullptr);
    m_Pipeline = VK_NULL_HANDLE;
  }

  m_Device = VK_NULL_HANDLE;
}
} // namespace Aether
