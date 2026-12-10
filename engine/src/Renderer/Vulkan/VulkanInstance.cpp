#include <Aether/Renderer/Vulkan/VulkanInstance.hpp>

#include <SDL3/SDL.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_vulkan.h>

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include <vulkan/vulkan_core.h>

namespace Aether {

namespace {

constexpr const char *VALIDATION_LAYER = "VK_LAYER_KHRONOS_validation";

bool isValidationLayerAvailable() {
  uint32_t layerCount = 0;

  vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

  std::vector<VkLayerProperties> layers(layerCount);

  vkEnumerateInstanceLayerProperties(&layerCount, layers.data());

  for (const auto &layer : layers) {
    if (std::string(layer.layerName) == VALIDATION_LAYER) {
      return true;
    }
  }

  return false;
}

} // namespace

VulkanInstance::VulkanInstance() = default;

VulkanInstance::~VulkanInstance() {
  if (m_Instance != VK_NULL_HANDLE) {
    vkDestroyInstance(m_Instance, nullptr);
    std::cout << "[Aether] Vulkan instance destroyed.\n";
  }
}

bool VulkanInstance::Initialize() {
  // 1. Get the extension required by SDL3
  uint32_t extensionCount = 0;

  const char *const *sdlExtensions =
      SDL_Vulkan_GetInstanceExtensions(&extensionCount);

  if (!sdlExtensions) {
    std::cerr << "[Aether] Failed to get SDL Vulkan extensions: "
              << SDL_GetError() << '\n';
    return false;
  }

  std::vector<const char *> extensions(sdlExtensions,
                                       sdlExtensions + extensionCount);

  // 2. Configure Validation Layers
  std::vector<const char *> layers;

#ifdef AETHER_ENABLE_VALIDATION
  if (!isValidationLayerAvailable()) {
    std::cerr << "[Aether] Vulkan validation layer unavailable.\n";
    return false;
  }

  layers.push_back(VALIDATION_LAYER);
  std::cout << "[Aether] Vulkan validation enabled.\n";
#endif

  // 3. Describe our application to Vulkan
  VkApplicationInfo applicationInfo{};
  applicationInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  applicationInfo.pApplicationName = "Aether";
  applicationInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
  applicationInfo.pEngineName = "Aether Engine";
  applicationInfo.engineVersion = VK_MAKE_VERSION(0, 1, 0);
  applicationInfo.apiVersion = VK_API_VERSION_1_3;

  // 4. Configure Instance creation
  VkInstanceCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  createInfo.pApplicationInfo = &applicationInfo;
  createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
  createInfo.ppEnabledExtensionNames = extensions.data();
  createInfo.enabledLayerCount = static_cast<uint32_t>(layers.size());
  createInfo.ppEnabledLayerNames = layers.data();

  // 5. Create the Vulkan Instance.
  const VkResult result = vkCreateInstance(&createInfo, nullptr, &m_Instance);

  if (result != VK_SUCCESS) {
    std::cerr << "[Aether] Failed to create Vulkan instance. Error: " << result
              << '\n';
    return false;
  }

  std::cout << "[Aether] Vulkan instance created successfully.\n";

  return true;
}

VkInstance VulkanInstance::GetHandle() const { return m_Instance; }

} // namespace Aether
