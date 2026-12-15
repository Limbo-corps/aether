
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
  // Preserve the default configuration for existing mesh pipelines.
  return Create(device, pipelineLayout, vertexShader, fragmentShader,
                colorFormat, depthFormat, Options{});
}

bool VulkanGraphicsPipeline::Create(VkDevice device,
                                    VkPipelineLayout pipelineLayout,
                                    VkShaderModule vertexShader,
                                    VkShaderModule fragmentShader,
                                    VkFormat colorFormat, VkFormat depthFormat,
                                    const Options &options) {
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

  // Regular mesh pipelines use Vertex data.
  // Fullscreen pipelines, such as the editor grid, generate
  // their vertices directly inside the vertex shader.

  VkVertexInputBindingDescription bindingDescription{};
  bindingDescription.binding = 0;
  bindingDescription.stride = sizeof(Vertex);
  bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

  VkVertexInputAttributeDescription positionAttribute{};
  positionAttribute.binding = 0;
  positionAttribute.location = 0;
  positionAttribute.format = VK_FORMAT_R32G32B32_SFLOAT;
  positionAttribute.offset = offsetof(Vertex, x);

  VkVertexInputAttributeDescription colorAttribute{};
  colorAttribute.binding = 0;
  colorAttribute.location = 1;
  colorAttribute.format = VK_FORMAT_R32G32B32_SFLOAT;
  colorAttribute.offset = offsetof(Vertex, r);

  const VkVertexInputAttributeDescription attributeDescriptions[] = {
      positionAttribute, colorAttribute};

  VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
  vertexInputInfo.sType =
      VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

  vertexInputInfo.vertexBindingDescriptionCount =
      options.useVertexInput ? 1 : 0;

  vertexInputInfo.pVertexBindingDescriptions =
      options.useVertexInput ? &bindingDescription : nullptr;

  vertexInputInfo.vertexAttributeDescriptionCount =
      options.useVertexInput ? 2 : 0;

  vertexInputInfo.pVertexAttributeDescriptions =
      options.useVertexInput ? attributeDescriptions : nullptr;

  // ---------------------------------------------------------
  // 4. Input assembly
  // ---------------------------------------------------------

  VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
  inputAssembly.sType =
      VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;

  inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  inputAssembly.primitiveRestartEnable = VK_FALSE;

  // ---------------------------------------------------------
  // 5. Viewport and scissor
  // ---------------------------------------------------------

  // Viewport and scissor dimensions are configured dynamically
  // when recording the command buffer.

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

  // Disable face culling.
  rasterizer.cullMode = VK_CULL_MODE_NONE;
  rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
  rasterizer.depthBiasEnable = VK_FALSE;

  // ---------------------------------------------------------
  // 7. Multisampling
  // ---------------------------------------------------------

  VkPipelineMultisampleStateCreateInfo multisampling{};
  multisampling.sType =
      VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;

  multisampling.sampleShadingEnable = VK_FALSE;
  multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

  // ---------------------------------------------------------
  // 8. Depth and stencil testing
  // ---------------------------------------------------------

  VkPipelineDepthStencilStateCreateInfo depthStencil{};
  depthStencil.sType =
      VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;

  // Configure depth testing according to the pipeline options.
  depthStencil.depthTestEnable = options.depthTestEnable ? VK_TRUE : VK_FALSE;

  // Some pipelines, such as the grid, test against scene depth
  // but must not modify the existing depth buffer.
  depthStencil.depthWriteEnable = options.depthWriteEnable ? VK_TRUE : VK_FALSE;

  depthStencil.depthCompareOp = options.depthCompareOp;

  depthStencil.depthBoundsTestEnable = VK_FALSE;
  depthStencil.stencilTestEnable = VK_FALSE;

  // ---------------------------------------------------------
  // 9. Color blending
  // ---------------------------------------------------------

  VkPipelineColorBlendAttachmentState colorBlendAttachment{};

  colorBlendAttachment.colorWriteMask =
      VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
      VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

  colorBlendAttachment.blendEnable = options.blendEnable ? VK_TRUE : VK_FALSE;

  // Standard alpha blending:
  //
  // Result = Source * SourceAlpha
  //        + Destination * (1 - SourceAlpha)

  colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;

  colorBlendAttachment.dstColorBlendFactor =
      VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;

  colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;

  colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;

  colorBlendAttachment.dstAlphaBlendFactor =
      VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;

  colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;

  VkPipelineColorBlendStateCreateInfo colorBlending{};
  colorBlending.sType =
      VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;

  colorBlending.logicOpEnable = VK_FALSE;
  colorBlending.attachmentCount = 1;
  colorBlending.pAttachments = &colorBlendAttachment;

  // ---------------------------------------------------------
  // 10. Dynamic states
  // ---------------------------------------------------------

  VkDynamicState dynamicStateValues[] = {VK_DYNAMIC_STATE_VIEWPORT,
                                         VK_DYNAMIC_STATE_SCISSOR};

  VkPipelineDynamicStateCreateInfo dynamicState{};
  dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;

  dynamicState.dynamicStateCount = 2;
  dynamicState.pDynamicStates = dynamicStateValues;

  // ---------------------------------------------------------
  // 11. Dynamic rendering configuration
  // ---------------------------------------------------------

  VkPipelineRenderingCreateInfo renderingInfo{};
  renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;

  renderingInfo.colorAttachmentCount = 1;
  renderingInfo.pColorAttachmentFormats = &colorFormat;
  renderingInfo.depthAttachmentFormat = depthFormat;

  // ---------------------------------------------------------
  // 12. Graphics pipeline configuration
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
  pipelineInfo.pDepthStencilState = &depthStencil;
  pipelineInfo.pColorBlendState = &colorBlending;
  pipelineInfo.pDynamicState = &dynamicState;

  pipelineInfo.layout = pipelineLayout;

  // We use Vulkan Dynamic Rendering instead of a traditional
  // VkRenderPass.
  pipelineInfo.renderPass = VK_NULL_HANDLE;
  pipelineInfo.subpass = 0;

  pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
  pipelineInfo.basePipelineIndex = -1;

  // ---------------------------------------------------------
  // 13. Create the graphics pipeline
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
