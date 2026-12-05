#pragma once

#define VK_NO_PROTOTYPES
#include <SDL3/SDL_vulkan.h>
#include <string>
#include <vulkan/vulkan.h>
#include <vector>
#include <array>
#include <shaderc/shaderc.hpp>
#include "camera.h"

#ifndef ATOM_SHADER_DIR
#define ATOM_SHADER_DIR "src/shaders"
#endif

struct SDL_Window;
struct VmaAllocator_T;
typedef struct VmaAllocator_T* VmaAllocator;
struct VmaAllocation_T;
typedef struct VmaAllocation_T* VmaAllocation;

struct FrameResources
{
	VkDescriptorSet finalCompositeDescriptorSet = VK_NULL_HANDLE;
	VkDescriptorSet horizontalBlurDescriptorSet = VK_NULL_HANDLE;
	VkDescriptorSet verticalBlurDescriptorSet = VK_NULL_HANDLE;
	VkDescriptorSet compositeDescriptorSet = VK_NULL_HANDLE;
	VkCommandPool commandPool = nullptr;
	VkCommandBuffer commandBuffer = nullptr;
	VkSemaphore imageAcquiredSemaphore = nullptr;
	VkImage hdrImage = VK_NULL_HANDLE;
	VmaAllocation hdrAllocation = VK_NULL_HANDLE;
	VkImageView hdrImageView = VK_NULL_HANDLE;
	VkImageLayout hdrLayout = VK_IMAGE_LAYOUT_UNDEFINED;

	VkImage brightImage = VK_NULL_HANDLE;
	VmaAllocation brightAllocation = VK_NULL_HANDLE;
	VkImageView brightImageView = VK_NULL_HANDLE;
	VkImageLayout brightLayout = VK_IMAGE_LAYOUT_UNDEFINED;

	VkImage blurImageA = VK_NULL_HANDLE;
	VmaAllocation blurAllocationA = VK_NULL_HANDLE;
	VkImageView blurImageViewA = VK_NULL_HANDLE;
	VkImageLayout blurLayoutA = VK_IMAGE_LAYOUT_UNDEFINED;

	VkImage blurImageB = VK_NULL_HANDLE;
	VmaAllocation blurAllocationB = VK_NULL_HANDLE;
	VkImageView blurImageViewB = VK_NULL_HANDLE;
	VkImageLayout blurLayoutB = VK_IMAGE_LAYOUT_UNDEFINED;
};


class Application
{
    VkDescriptorSet finalCompositeDescriptorSet = VK_NULL_HANDLE;
    VkDescriptorSetLayout finalCompositeDescriptorSetLayout = VK_NULL_HANDLE;

    VkPipelineLayout finalCompositePipelineLayout = VK_NULL_HANDLE;
    VkPipeline finalCompositePipeline = VK_NULL_HANDLE;
    VkShaderModule finalCompositeFragShader = VK_NULL_HANDLE;

    VkPipeline blurPipeline = VK_NULL_HANDLE;
    VkPipelineLayout blurPipelineLayout = VK_NULL_HANDLE;
    VkShaderModule blurFragShader = VK_NULL_HANDLE;

    VkPipeline brightPassPipeline = VK_NULL_HANDLE;
    VkShaderModule brightPassFragShader = VK_NULL_HANDLE;

    VkPipeline compositePipeline = VK_NULL_HANDLE;
    VkShaderModule compositeVertShader = VK_NULL_HANDLE;
    VkShaderModule compositeFragShader = VK_NULL_HANDLE;
    VkPipelineLayout compositePipelineLayout = VK_NULL_HANDLE;
    VkDescriptorPool CompositeDescriptorPool = VK_NULL_HANDLE;
    VkSampler hdrSampler = VK_NULL_HANDLE;
    VkDescriptorSetLayout compositeDescriptorSetLayout = VK_NULL_HANDLE;

    Camera camera;

    constexpr static uint32_t VulkanVersion{ VK_API_VERSION_1_4 };
    constexpr static uint32_t MaxFramesInFlight{ 2 };
    constexpr static VkFormat swapchainFormat{ VK_FORMAT_B8G8R8A8_SRGB };
    constexpr static VkFormat depthFormat{ VK_FORMAT_D32_SFLOAT };

    bool mouseCaptured = false;
    float movementSpeed = 2.5f;
    float mouseSensitivity = 0.12f;
    int orbitalType = 1;
    float orbitalScale = 0.10f;
    float densityStrength = 2.2f;
    std::array<float, 3> particleTint{ 1.0f, 1.0f, 1.0f };
    bool imguiContextCreated = false;
    bool imguiPlatformInitialized = false;
    bool imguiRendererInitialized = false;

    struct alignas(16) RaymarchPushConstants {
        glm::mat4 inverseViewProjection{ 1.0f };
        glm::vec4 cameraPosition{ 0.0f };
        glm::vec4 params{ 0.0f };
        glm::vec4 appearance{ 1.0f };
    };

    static_assert(sizeof(RaymarchPushConstants) == 112);

    SDL_Window* window = nullptr;
    uint32_t width = 1280;
    uint32_t height = 720;
    bool running = false;

    uint64_t frameIndex = 0;
    uint64_t nextSignalValue = MaxFramesInFlight + 1;

    VkInstance vulkanInstance = nullptr;
    VkPhysicalDevice physicalDevice = nullptr;
    VkDevice device = nullptr;
    VkSurfaceKHR surface = nullptr;
    VmaAllocator vmaAllocator = nullptr;

    uint32_t gfxQueueFamIdx = UINT32_MAX;
    VkQueue gfxQueue = nullptr;

    VkSwapchainKHR swapchain = nullptr;
    std::vector<VkImage> swapchainImages;
    std::vector<VkImageView> swapchainImageViews;
    std::vector<VkSemaphore> renderCompleteSemaphores;

    bool requireSwapchainRecreate = false;
    uint32_t swapchainWidth = 0;
    uint32_t swapchainHeight = 0;
    uint32_t swapchainMinImageCount = 2;

    VkImage depthImage = nullptr;
    VkImageView depthImageView = nullptr;
    VmaAllocation depthImageAllocation = nullptr;

    VkPipelineLayout pipelineLayout = nullptr;
    VkPipeline pipeline = nullptr;

    VkShaderModule vertShader = nullptr;
    VkShaderModule fragShader = nullptr;

    VkSemaphore timelineSemaphore = nullptr;
    std::array<FrameResources, MaxFramesInFlight> frameResources;

    void showError(const std::string& errorMessasge) const;

    bool initializeVulkan();
    bool createVulkanInstance();
    bool createSurface();
    VkPhysicalDevice findPhysicalDevice();
    bool findGraphicsQueue();
    bool createDevice(VkPhysicalDevice physicalDevice);
    bool initializeVMA();

    bool createSwapchain(uint32_t width, uint32_t height);
    void destroySwapchain();

    VkShaderModule createShaderModule(
        const std::string& fileName,
        shaderc_shader_kind kind
    ) const;

    bool createShaders();
    VkPipeline createGraphicsPipeline();

    bool createSyncResources();
    bool createCommandBuffers();
    bool initializeImGui();
    bool initializeImGuiVulkanBackend();
    void shutdownImGui();
    void buildControlPanel(float deltaTime);

    void render();

    bool checkHDRFormatSupport();
    bool createHdrTarget(FrameResources& res);
    void destroyHdrTargets();

    bool createCompositeDescriptorSetLayout();
    bool createHdrSampler();
    bool createCompositeDescriptorPool();
    bool createCompositeDescriptorSets();
    bool createCompositePipelineLayout();
    bool createCompositePipeline();

    bool createBloomTargets(FrameResources& res);
    bool createBrightPassPipeline();
    void destroyBloomTargets();

    bool createBlurPipelineLayout();
    bool createBlurPipeline();
    bool createBloomDescriptorSets();

    bool createFinalCompositeDescriptorSetLayout();
    bool createFinalCompositePipelineLayout();
    bool createFinalCompositeDescriptorSets();
    bool createFinalCompositePipeline();

public:
    bool initialize();
    void shutdown();
    void run();
};

