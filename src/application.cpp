#include "application.h"
#include "utils.h"
#include <cstring>
#include <SDL3/SDL.h>
#define VOLK_NAMESPACE
#define VOLK_IMPLEMENTATION
#include <Volk/volk.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_vulkan.h>
#define VMA_IMPLEMENTATION
#include <vma/vk_mem_alloc.h>
#include <filesystem>
#include <iostream>

bool Application::initialize()
{
	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		showError(
			std::string("SDL initialization failed: ") +
			SDL_GetError()
		);
		return false;
	}

	window = SDL_CreateWindow(
		"Vulkan Learning",
		width,
		height,
		SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE
	);

	if (!window)
	{
		showError(
			std::string("SDL window creation failed: ") +
			SDL_GetError()
		);
		return false;
	}

	if (!initializeVulkan())
	{
		return false;
	}

	return true;
}


void Application::shutdown()
{
	// Only perform device cleanup if the logical device exists.
	if (device != VK_NULL_HANDLE)
	{
		// Wait for GPU operations to finish.
		if (vkDeviceWaitIdle != nullptr)
		{
			vkDeviceWaitIdle(device);
		}

		shutdownImGui();

		// Synchronization resources.
		if (timelineSemaphore != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(device, timelineSemaphore, nullptr);
			timelineSemaphore = VK_NULL_HANDLE;
		}

		for (auto& res : frameResources)
		{
			if (res.imageAcquiredSemaphore != VK_NULL_HANDLE)
			{
				vkDestroySemaphore(
					device,
					res.imageAcquiredSemaphore,
					nullptr
				);

				res.imageAcquiredSemaphore = VK_NULL_HANDLE;
			}

			if (res.commandPool != VK_NULL_HANDLE)
			{
				vkDestroyCommandPool(
					device,
					res.commandPool,
					nullptr
				);

				res.commandPool = VK_NULL_HANDLE;
			}
		}

		// Pipeline resources.
		if (pipelineLayout != VK_NULL_HANDLE)
		{
			vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
			pipelineLayout = VK_NULL_HANDLE;
		}

		if (pipeline != VK_NULL_HANDLE)
		{
			vkDestroyPipeline(device, pipeline, nullptr);
			pipeline = VK_NULL_HANDLE;
		}

		if (compositePipeline != VK_NULL_HANDLE)
		{
			vkDestroyPipeline(device, compositePipeline, nullptr);
			compositePipeline = VK_NULL_HANDLE;
		}

		if (brightPassPipeline != VK_NULL_HANDLE)
		{
			vkDestroyPipeline(device, brightPassPipeline, nullptr);
			brightPassPipeline = VK_NULL_HANDLE;
		}

		if (blurPipeline != VK_NULL_HANDLE)
		{
			vkDestroyPipeline(device, blurPipeline, nullptr);
			blurPipeline = VK_NULL_HANDLE;
		}

		if (finalCompositePipeline != VK_NULL_HANDLE)
		{
			vkDestroyPipeline(device, finalCompositePipeline, nullptr);
			finalCompositePipeline = VK_NULL_HANDLE;
		}

		if (compositePipelineLayout != VK_NULL_HANDLE)
		{
			vkDestroyPipelineLayout(device, compositePipelineLayout, nullptr);
			compositePipelineLayout = VK_NULL_HANDLE;
		}

		if (blurPipelineLayout != VK_NULL_HANDLE)
		{
			vkDestroyPipelineLayout(device, blurPipelineLayout, nullptr);
			blurPipelineLayout = VK_NULL_HANDLE;
		}

		if (finalCompositePipelineLayout != VK_NULL_HANDLE)
		{
			vkDestroyPipelineLayout(device, finalCompositePipelineLayout, nullptr);
			finalCompositePipelineLayout = VK_NULL_HANDLE;
		}

		// Shader modules.
		if (vertShader != VK_NULL_HANDLE)
		{
			vkDestroyShaderModule(device, vertShader, nullptr);
			vertShader = VK_NULL_HANDLE;
		}

		if (fragShader != VK_NULL_HANDLE)
		{
			vkDestroyShaderModule(device, fragShader, nullptr);
			fragShader = VK_NULL_HANDLE;
		}

		if (compositeVertShader != VK_NULL_HANDLE)
		{
			vkDestroyShaderModule(device, compositeVertShader, nullptr);
			compositeVertShader = VK_NULL_HANDLE;
		}

		if (compositeFragShader != VK_NULL_HANDLE)
		{	
			vkDestroyShaderModule(device, compositeFragShader, nullptr);
			compositeFragShader = VK_NULL_HANDLE;
		}

		if (blurFragShader != VK_NULL_HANDLE)
		{
			vkDestroyShaderModule(device, blurFragShader, nullptr);
			blurFragShader = VK_NULL_HANDLE;
		}

		if (brightPassFragShader != VK_NULL_HANDLE)
		{
			vkDestroyShaderModule(device, brightPassFragShader, nullptr);
			brightPassFragShader = VK_NULL_HANDLE;
		}

		if (finalCompositeFragShader != VK_NULL_HANDLE)
		{
			vkDestroyShaderModule(device, finalCompositeFragShader, nullptr);
			finalCompositeFragShader = VK_NULL_HANDLE;
		}

		// Swapchain resources.
		destroySwapchain();

		// VMA allocator.
		if (vmaAllocator != VK_NULL_HANDLE)
		{
			vmaDestroyAllocator(vmaAllocator);
			vmaAllocator = VK_NULL_HANDLE;
		}

		if (CompositeDescriptorPool)
			vkDestroyDescriptorPool(device, CompositeDescriptorPool, nullptr);

		if (hdrSampler)
			vkDestroySampler(device, hdrSampler, nullptr);

		if (compositeDescriptorSetLayout)
			vkDestroyDescriptorSetLayout(device, compositeDescriptorSetLayout, nullptr);

		if (finalCompositeDescriptorSetLayout)
		{
			vkDestroyDescriptorSetLayout(device, finalCompositeDescriptorSetLayout, nullptr);
			finalCompositeDescriptorSetLayout = VK_NULL_HANDLE;
		}

		// Destroy logical device.
		vkDestroyDevice(device, nullptr);
		device = VK_NULL_HANDLE;
	}

	shutdownImGui();

	// Surface.
	if (surface != VK_NULL_HANDLE &&
		vulkanInstance != VK_NULL_HANDLE)
	{
		vkDestroySurfaceKHR(vulkanInstance, surface, nullptr);
		surface = VK_NULL_HANDLE;
	}

	// Instance.
	if (vulkanInstance != VK_NULL_HANDLE)
	{
		vkDestroyInstance(vulkanInstance, nullptr);
		vulkanInstance = VK_NULL_HANDLE;
	}

	// Finalize Volk after Vulkan cleanup.
	volkFinalize();

	// SDL cleanup.
	if (window)
	{
		SDL_DestroyWindow(window);
		window = nullptr;
	}

	SDL_Quit();
}

bool Application::initializeImGui()
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	imguiContextCreated = true;
	ImGui::StyleColorsDark();

	if (!ImGui_ImplSDL3_InitForVulkan(window))
	{
		showError("Failed to initialize the ImGui SDL3 backend");
		shutdownImGui();
		return false;
	}
	imguiPlatformInitialized = true;

	if (!initializeImGuiVulkanBackend())
	{
		shutdownImGui();
		return false;
	}

	return true;
}

bool Application::initializeImGuiVulkanBackend()
{
	const auto loadVulkanFunction = [](const char* functionName, void* userData) -> PFN_vkVoidFunction
		{
			return vkGetInstanceProcAddr(
				static_cast<VkInstance>(userData),
				functionName
			);
		};

	if (!ImGui_ImplVulkan_LoadFunctions(VulkanVersion, loadVulkanFunction, vulkanInstance))
	{
		showError("Failed to load Vulkan functions for the ImGui backend");
		return false;
	}

	ImGui_ImplVulkan_InitInfo initInfo{};
	initInfo.ApiVersion = VulkanVersion;
	initInfo.Instance = vulkanInstance;
	initInfo.PhysicalDevice = physicalDevice;
	initInfo.Device = device;
	initInfo.QueueFamily = gfxQueueFamIdx;
	initInfo.Queue = gfxQueue;
	initInfo.DescriptorPoolSize = 1000;
	initInfo.MinImageCount = swapchainMinImageCount;
	initInfo.ImageCount = static_cast<uint32_t>(swapchainImages.size());
	initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
	initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.sType =
		VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
	initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
	initInfo.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &swapchainFormat;
	initInfo.UseDynamicRendering = true;
	initInfo.CheckVkResultFn = [](VkResult result)
		{
			if (result < 0)
			{
				SDL_Log("ImGui Vulkan backend error: %d", static_cast<int>(result));
			}
		};

	if (!ImGui_ImplVulkan_Init(&initInfo))
	{
		showError("Failed to initialize the ImGui Vulkan backend");
		return false;
	}
	imguiRendererInitialized = true;
	return true;
}

void Application::shutdownImGui()
{
	if (imguiRendererInitialized)
	{
		ImGui_ImplVulkan_Shutdown();
		imguiRendererInitialized = false;
	}

	if (imguiPlatformInitialized)
	{
		ImGui_ImplSDL3_Shutdown();
		imguiPlatformInitialized = false;
	}

	if (imguiContextCreated)
	{
		ImGui::DestroyContext();
		imguiContextCreated = false;
	}
}

void Application::buildControlPanel(float deltaTime)
{
	ImGui::SetNextWindowSize(ImVec2(330.0f, 0.0f), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Atom Simulation"))
	{
		ImGui::TextUnformatted("Electron orbital controls");
		ImGui::Separator();

		const char* orbitalNames[] = { "1s - spherical", "2p - two lobes" };
		ImGui::Combo("Orbital", &orbitalType, orbitalNames, IM_ARRAYSIZE(orbitalNames));
		ImGui::SliderFloat("Orbital radius", &orbitalScale, 0.03f, 0.30f, "%.3f");
		ImGui::SliderFloat("Density", &densityStrength, 0.0f, 10.0f, "%.2f");
		ImGui::ColorEdit3("Cloud tint", particleTint.data());

		if (ImGui::Button("Reset defaults"))
		{
			orbitalType = 1;
			orbitalScale = 0.10f;
			densityStrength = 2.2f;
			particleTint = { 1.0f, 1.0f, 1.0f };
		}

		ImGui::Separator();
		ImGui::Text("Camera: WASD + Space/Ctrl, mouse look");
		ImGui::Text("Tab toggles mouse capture; Esc releases it");
		ImGui::Text("%.1f FPS (%.2f ms)", ImGui::GetIO().Framerate, deltaTime * 1000.0f);
	}
	ImGui::End();
}

void Application::run()
{
	running = true;
	while (running)
	{
		SDL_Event event{ 0 };
		static auto previousFrameTime =
			std::chrono::steady_clock::now();

		auto currentFrameTime =
			std::chrono::steady_clock::now();

		float deltaTime =
			std::chrono::duration<float>(
				currentFrameTime - previousFrameTime
			).count();

		previousFrameTime = currentFrameTime;

		// Avoid unusually large movement after a frame stall.
		deltaTime = std::min(deltaTime, 0.1f);
		while (SDL_PollEvent(&event)) {
			ImGui_ImplSDL3_ProcessEvent(&event);
			switch (event.type) {

			case SDL_EVENT_QUIT:
				running = false;
				break;

			case SDL_EVENT_KEY_DOWN:

				// Toggle mouse capture with Tab.
				if (event.key.key == SDLK_TAB && !event.key.repeat) {
					mouseCaptured = !mouseCaptured;

					if (!SDL_SetWindowRelativeMouseMode(window, mouseCaptured)) {
						SDL_Log("Mouse mode error: %s", SDL_GetError());
						mouseCaptured =
							SDL_GetWindowRelativeMouseMode(window);
					}
				}

				// Release the mouse with Escape.
				if (event.key.key == SDLK_ESCAPE && mouseCaptured) {
					mouseCaptured = false;
					SDL_SetWindowRelativeMouseMode(window, false);
				}

				break;

			case SDL_EVENT_MOUSE_MOTION:

				if (mouseCaptured) {
					float mouseX = static_cast<float>(event.motion.xrel);
					float mouseY = static_cast<float>(event.motion.yrel);

					camera.rotate(
						mouseX * mouseSensitivity,
						-mouseY * mouseSensitivity
					);
				}

				break;
			}
		}
		const bool* keys = SDL_GetKeyboardState(nullptr);

		float forward = 0.0f;
		float right = 0.0f;
		float vertical = 0.0f;

		if (!ImGui::GetIO().WantCaptureKeyboard) {
			if (keys[SDL_SCANCODE_W]) forward += 1.0f;
			if (keys[SDL_SCANCODE_S]) forward -= 1.0f;
			if (keys[SDL_SCANCODE_D]) right += 1.0f;
			if (keys[SDL_SCANCODE_A]) right -= 1.0f;
			if (keys[SDL_SCANCODE_SPACE]) vertical += 1.0f;
		}

		if (!ImGui::GetIO().WantCaptureKeyboard &&
			(keys[SDL_SCANCODE_LCTRL] || keys[SDL_SCANCODE_RCTRL])) {
			vertical -= 1.0f;
		}

		float speed = movementSpeed;

		if (!ImGui::GetIO().WantCaptureKeyboard &&
			(keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT])) {
			speed *= 2.0f;
		}

		// Normalize diagonal movement.
		float magnitude = std::sqrt(
			forward * forward +
			right * right +
			vertical * vertical
		);

		if (magnitude > 0.0f) {
			forward /= magnitude;
			right /= magnitude;
			vertical /= magnitude;

			camera.moveForward(forward * speed * deltaTime);
			camera.moveRight(right * speed * deltaTime);
			camera.moveUp(vertical * speed * deltaTime);
		}

		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplSDL3_NewFrame();
		ImGui::NewFrame();
		buildControlPanel(deltaTime);
		ImGui::Render();

		render();
	}
}

bool Application::initializeVulkan()
{
	if (!createVulkanInstance())
	{
		showError("Couldn't create a vulkan instance");
		return false;
	}

	if (!createSurface())
	{
		showError("Couldn't create window surface");
		return false;
	}

	if (physicalDevice = findPhysicalDevice(); !physicalDevice)
	{
		showError("Unable to find an appropriate physical device");
		return false;
	}

	if (!findGraphicsQueue())
	{
		showError("Unable to find a compatible graphics queue");
		return false;
	}

	if (!createDevice(physicalDevice))
	{
		showError("Couldn't create the logical GPU device");
		return false;
	}
	if (!createCompositeDescriptorSetLayout())
	{
		showError("Unable to create composite descriptor set layout");
		return false;
	}

	if (!createHdrSampler())
	{
		showError("Unable to create HDR sampler");
		return false;
	}

	if (!checkHDRFormatSupport()) {
		return false;
	}

	if (!initializeVMA())
	{
		showError("Unable to create Vulkan Memory Allocator");
		return false;
	}

	if (!createSwapchain(width, height))
	{
		showError("Unable to create swapchain");
		return false;
	}

	if (!createCompositeDescriptorPool()) {
		return false;
	}

	if (!createCompositeDescriptorSets()) {
		return false;
	}

	if (!createShaders())
	{
		showError("Error creating shader modules");
		return false;
	}

	if (pipeline = createGraphicsPipeline(); !pipeline)
	{
		showError("Unable to initialize the graphics pipeline");
		return false;
	}

	if (!createCompositePipelineLayout())
	{
		showError("Unable to create the composite pipeline layout");
		return false;
	}

	if (!createCompositePipeline())
	{
		showError("Unable to create the composite pipeline");
		return false;
	}

	if (!createBrightPassPipeline())
	{
		showError("Unable to create the bright-pass pipeline");
		return false;
	}

	if (!createBlurPipelineLayout() || !createBlurPipeline())
	{
		showError("Unable to create the blur pipeline");
		return false;
	}

	if (!createFinalCompositeDescriptorSetLayout() || !createFinalCompositePipelineLayout())
	{
		showError("Unable to create the final-composite pipeline layout");
		return false;
	}

	if (!createBloomDescriptorSets() || !createFinalCompositeDescriptorSets())
	{
		showError("Unable to create bloom and final-composite descriptor sets");
		return false;
	}

	if (!createFinalCompositePipeline())
	{
		showError("Unable to create the final-composite pipeline");
		return false;
	}

	if (!createSyncResources())
	{
		showError("Couldn't create the sync related resources");
		return false;
	}

	if (!createCommandBuffers())
	{
		showError("Couldn't create command buffer objects");
		return false;
	}

	if (!initializeImGui())
	{
		return false;
	}

	return true;
}

bool Application::createVulkanInstance()
{
	// Initialize Volk and load Vk function pointers
	if (volkInitialize() != VK_SUCCESS)
	{
		showError("Error initializing Volk");
		return false;
	}

	// Create the vulkan application instance
	VkApplicationInfo appInfo
	{
		.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
		.pApplicationName = "My First Triangle",
		.apiVersion = VulkanVersion,
	};

	uint32_t instExtCount = 0;
	const char *const *extensions = SDL_Vulkan_GetInstanceExtensions(&instExtCount);

	std::vector<const char *> requestedLayers
	{
		"VK_LAYER_KHRONOS_validation"
	};

	VkInstanceCreateInfo instCreateInfo
	{
		.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
		.pApplicationInfo = &appInfo,
		.enabledLayerCount = static_cast<uint32_t>(requestedLayers.size()),
		.ppEnabledLayerNames = requestedLayers.data(),
		.enabledExtensionCount = instExtCount,
		.ppEnabledExtensionNames = extensions
	};

	if (vkCreateInstance(&instCreateInfo, nullptr, &vulkanInstance) != VK_SUCCESS)
	{
		return false;
	}

	volkLoadInstance(vulkanInstance);
	return true;
}

bool Application::createSurface()
{
	if (!SDL_Vulkan_CreateSurface(window, vulkanInstance, nullptr, &surface))
	{
		return false;
	}
	return true;
}

VkPhysicalDevice Application::findPhysicalDevice()
{
	// enumerate all physical devices
	uint32_t physDeviceCount = 0;
	vkEnumeratePhysicalDevices(vulkanInstance, &physDeviceCount, nullptr);
	std::vector<VkPhysicalDevice> physicalDevices(physDeviceCount);
	vkEnumeratePhysicalDevices(vulkanInstance, &physDeviceCount, physicalDevices.data());

	VkPhysicalDevice physicalDevice = nullptr;
	if (physDeviceCount)
	{
		// if you have issues, you can always just hardcode a GPU index while learning
		physicalDevice = physicalDevices[0]; // default to first GPU
		// look through list and see if a dGPU exists
		for (auto &pDev : physicalDevices)
		{
			VkPhysicalDeviceProperties props{};
			vkGetPhysicalDeviceProperties(pDev, &props);
			if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
			{
				physicalDevice = pDev;
				break;
			}
		}
	}

	// ensure the desired swapchain format is supported
	uint32_t formatCount = 0;
	vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, nullptr);
	std::vector<VkSurfaceFormatKHR> surfaceFormats(formatCount);
	vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, surfaceFormats.data());

	bool formatSupported = false;
	for (const VkSurfaceFormatKHR &surfFormat : surfaceFormats)
	{
		if (surfFormat.format == swapchainFormat)
		{
			formatSupported = true;
			break;
		}
	}
	if (!formatSupported)
	{
		showError("Requested swapchain format is not supported by the surface");
		return nullptr;
	}

	return physicalDevice;
}

bool Application::findGraphicsQueue()
{
	// eventually we'll have more complex queue lookup for presentation, etc
	// grab all of the queue families
	uint32_t queueFamCount = 0;
	vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, &queueFamCount, nullptr);
	std::vector<VkQueueFamilyProperties2> queueFamProps(queueFamCount, { VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2 });
	vkGetPhysicalDeviceQueueFamilyProperties2(physicalDevice, &queueFamCount, queueFamProps.data());

	for (int currentFamIdx = 0; currentFamIdx < queueFamProps.size(); currentFamIdx++)
	{
		// ensure it has presentation support
		VkBool32 hasPresentSupport = false;
		vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, currentFamIdx, surface, &hasPresentSupport);

		const auto &props = queueFamProps[currentFamIdx];
		// ensure this is a GRAPHICS queue with presentation support
		if (props.queueFamilyProperties.queueFlags & VK_QUEUE_GRAPHICS_BIT && hasPresentSupport)
		{
			gfxQueueFamIdx = currentFamIdx;
			return true;
		}
	}
	return false;
}


bool Application::createDevice(VkPhysicalDevice physicalDevice)
{
	float queuePriority = 1.0f;
	std::vector<uint32_t> queueFamiles{ gfxQueueFamIdx };

	VkDeviceQueueCreateInfo gfxQueueInfo
	{
		.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
		.queueFamilyIndex = gfxQueueFamIdx,
		.queueCount = 1,
		.pQueuePriorities = &queuePriority
	};

	// query suppoted features
	VkPhysicalDeviceVulkan14Features supportedFeatures14{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES, .pNext = nullptr };
	VkPhysicalDeviceVulkan13Features supportedFeatures13{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, .pNext = &supportedFeatures14 };
	VkPhysicalDeviceVulkan12Features supportedFeatures12{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, .pNext = &supportedFeatures13 };
	VkPhysicalDeviceFeatures2 supportedFeatures{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &supportedFeatures12 };
	vkGetPhysicalDeviceFeatures2(physicalDevice, &supportedFeatures);

	// check if what we need is supported
	if (!supportedFeatures13.dynamicRendering || !supportedFeatures13.synchronization2 ||
		!supportedFeatures12.timelineSemaphore)
	{
		showError("Physical device doesn't meet the feature requirements");
		return false;
	}

	// produce a separate features struct chain for device creation
	VkPhysicalDeviceVulkan14Features features14
	{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
		.pNext = nullptr,
	};
	VkPhysicalDeviceVulkan13Features features13
	{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
		.pNext = &features14,
		.synchronization2 = VK_TRUE,
		.dynamicRendering = VK_TRUE,
	};
	VkPhysicalDeviceVulkan12Features features12
	{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
		.pNext = &features13,
		.timelineSemaphore = VK_TRUE
	};
	VkPhysicalDeviceFeatures2 features{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &features12 };

	uint32_t extensionCount = 0;

	if (vkEnumerateDeviceExtensionProperties(
		physicalDevice, nullptr, &extensionCount, nullptr) != VK_SUCCESS)
	{
		showError("Failed to enumerate device extensions");
		return false;
	}

	std::vector<VkExtensionProperties> availableExtensions(extensionCount);

	if (vkEnumerateDeviceExtensionProperties(
		physicalDevice, nullptr, &extensionCount, availableExtensions.data()) != VK_SUCCESS)
	{
		showError("Failed to retrieve device extensions");
		return false;
	}

	bool dynamicRenderingExtensionAvailable = false;

	for (const auto& extension : availableExtensions)
	{
		if (std::strcmp(
			extension.extensionName,
			VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME) == 0)
		{
			dynamicRenderingExtensionAvailable = true;
			break;
		}
	}

	if (!dynamicRenderingExtensionAvailable)
	{
		showError("VK_KHR_dynamic_rendering is not available");
		return false;
	}

	const std::vector<const char *> deviceExtensions{ VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME };
	VkDeviceCreateInfo devCreateInfo
	{
		.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
		.pNext = &features,
		.queueCreateInfoCount = 1,
		.pQueueCreateInfos = &gfxQueueInfo,
		.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size()),
		.ppEnabledExtensionNames = deviceExtensions.data(),
		.pEnabledFeatures = nullptr // features struct chain is set in pNext
	};

	if (vkCreateDevice(physicalDevice, &devCreateInfo, nullptr, &device) != VK_SUCCESS)
	{
		return false;
	}

	// Load device-specific Vulkan function pointers.
	volkLoadDevice(device);

	// Grab the VkQueue object.
	vkGetDeviceQueue(device, gfxQueueFamIdx, 0, &gfxQueue);

	if (!gfxQueue)
	{
		showError("Couldn't get the graphics queue");
		return false;
	}

	// grab the VkQueue object finally
	vkGetDeviceQueue(device, gfxQueueFamIdx, 0, &gfxQueue);
	if (!gfxQueue)
	{
		showError("Couldn't get the graphics queue");
		return false;
	}
	return true;
}

bool Application::checkHDRFormatSupport() {
	VkFormatProperties formatProperties;
	vkGetPhysicalDeviceFormatProperties(physicalDevice, VK_FORMAT_R16G16B16A16_SFLOAT,&formatProperties);
	VkFormatFeatureFlagBits2 RequiredFeatures = VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
	if (formatProperties.optimalTilingFeatures && RequiredFeatures != RequiredFeatures) {
		showError("This Device does NOT support the requiredFeatures for HDR");
		return false;
	}
	return true;
}

void Application::destroyHdrTargets()
{
	for (FrameResources& res : frameResources)
	{
		// 1. Destroy the image view first.
		if (res.hdrImageView != VK_NULL_HANDLE)
		{
			vkDestroyImageView(
				device,
				res.hdrImageView,
				nullptr
			);

			res.hdrImageView = VK_NULL_HANDLE;
		}

		// 2. Destroy the image and its allocated memory.
		if (res.hdrImage != VK_NULL_HANDLE &&
			res.hdrAllocation != VK_NULL_HANDLE)
		{
			vmaDestroyImage(
				vmaAllocator,
				res.hdrImage,
				res.hdrAllocation
			);

			res.hdrImage = VK_NULL_HANDLE;
			res.hdrAllocation = VK_NULL_HANDLE;
		}
	}
}

bool Application::createHdrTarget(FrameResources& res)
{
	// ========================================================
	// 1. DESCRIBE THE IMAGE
	// ========================================================

	VkImageCreateInfo imageInfo{};

	imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	imageInfo.imageType = VK_IMAGE_TYPE_2D;
	imageInfo.format = VK_FORMAT_R16G16B16A16_SFLOAT;

	imageInfo.extent = {
		swapchainWidth,
		swapchainHeight,
		1
	};

	imageInfo.mipLevels = 1;
	imageInfo.arrayLayers = 1;
	imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
	imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;

	imageInfo.usage =
		VK_IMAGE_USAGE_SAMPLED_BIT |
		VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

	imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;


	// ========================================================
	// 2. DESCRIBE MEMORY ALLOCATION
	// ========================================================

	VmaAllocationCreateInfo allocInfo{};

	allocInfo.usage = VMA_MEMORY_USAGE_AUTO;


	// ========================================================
	// 3. CREATE IMAGE AND ALLOCATE MEMORY
	// ========================================================

	VkResult result = vmaCreateImage(
		vmaAllocator,
		&imageInfo,
		&allocInfo,
		&res.hdrImage,
		&res.hdrAllocation,
		nullptr
	);

	if (result != VK_SUCCESS)
	{
		showError("Failed to create HDR image");
		return false;
	}


	// ========================================================
	// 4. CREATE IMAGE VIEW
	// ========================================================

	VkImageViewCreateInfo imageViewInfo{};

	imageViewInfo.sType =
		VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;

	imageViewInfo.image = res.hdrImage;
	imageViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
	imageViewInfo.format = VK_FORMAT_R16G16B16A16_SFLOAT;

	imageViewInfo.subresourceRange.aspectMask =
		VK_IMAGE_ASPECT_COLOR_BIT;

	imageViewInfo.subresourceRange.baseMipLevel = 0;
	imageViewInfo.subresourceRange.levelCount = 1;

	imageViewInfo.subresourceRange.baseArrayLayer = 0;
	imageViewInfo.subresourceRange.layerCount = 1;


	// ========================================================
	// 5. CREATE IMAGE VIEW HANDLE
	// ========================================================

	result = vkCreateImageView(
		device,
		&imageViewInfo,
		nullptr,
		&res.hdrImageView
	);

	if (result != VK_SUCCESS)
	{
		showError("Failed to create HDR image view");

		vmaDestroyImage(
			vmaAllocator,
			res.hdrImage,
			res.hdrAllocation
		);

		res.hdrImage = VK_NULL_HANDLE;
		res.hdrAllocation = VK_NULL_HANDLE;

		return false;
	}

	return true;
}
bool Application::initializeVMA()
{
	VmaVulkanFunctions vmaFuncInfo{};
	VmaAllocatorCreateInfo vmaAllocInfo
	{
		.flags = 0,
		.physicalDevice = physicalDevice,
		.device = device,
		.pVulkanFunctions = &vmaFuncInfo,
		.instance = vulkanInstance,
		.vulkanApiVersion = VulkanVersion
	};

	// vma can import directly from volk
	vmaImportVulkanFunctionsFromVolk(&vmaAllocInfo, &vmaFuncInfo);

	if (vmaCreateAllocator(&vmaAllocInfo, &vmaAllocator) != VK_SUCCESS)
	{
		return false;
	}
	return true;
}

bool Application::createSwapchain(uint32_t width, uint32_t height)
{
	swapchainWidth = width;
	swapchainHeight = height;

	VkSurfaceCapabilitiesKHR surfaceCaps{};
	if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCaps) != VK_SUCCESS)
	{
		showError("Couldn't get the surface capabilities");
		return false;
	}

	swapchainMinImageCount = std::max(2u, surfaceCaps.minImageCount);
	if (surfaceCaps.maxImageCount > 0)
	{
		swapchainMinImageCount = std::min(swapchainMinImageCount, surfaceCaps.maxImageCount);
	}
	if (swapchainMinImageCount < 2)
	{
		showError("The surface does not support enough swapchain images for ImGui");
		return false;
	}

	VkSwapchainCreateInfoKHR swapchainCreateInfo
	{
		.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
		.surface = surface,
		.minImageCount = swapchainMinImageCount,
		.imageFormat = swapchainFormat,
		.imageColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR,
		.imageExtent{.width = swapchainWidth, .height = swapchainHeight },
		.imageArrayLayers = 1,
		.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
		.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
		.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
		.presentMode = VK_PRESENT_MODE_FIFO_KHR
	};

	if (vkCreateSwapchainKHR(device, &swapchainCreateInfo, nullptr, &swapchain) != VK_SUCCESS)
	{
		showError("Error creating swapchain");
		return false;
	}

	// grab the swapchain images
	uint32_t imageCount = 0;
	vkGetSwapchainImagesKHR(device, swapchain, &imageCount, nullptr);
	swapchainImages.resize(imageCount);
	vkGetSwapchainImagesKHR(device, swapchain, &imageCount, swapchainImages.data());
	swapchainImageViews.resize(imageCount);

	// create the swapchain image views
	for (size_t i = 0; i < swapchainImages.size(); ++i)
	{
		VkImageViewCreateInfo imgViewInfo
		{
			.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
			.image = swapchainImages[i],
			.viewType = VK_IMAGE_VIEW_TYPE_2D,
			.format = swapchainFormat,
			.subresourceRange
			{
				.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
				.levelCount = 1,
				.layerCount = 1
			}
		};

		if (vkCreateImageView(device, &imgViewInfo, nullptr, &swapchainImageViews[i]) != VK_SUCCESS)
		{
			showError("Error creating swapchain image view");
			return false;
		}
	}

	// semaphores used to signal render completion
	renderCompleteSemaphores.resize(swapchainImages.size());
	for (VkSemaphore &semaphore : renderCompleteSemaphores)
	{
		VkSemaphoreCreateInfo semaphoreInfo{ .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
		if (vkCreateSemaphore(device, &semaphoreInfo, nullptr, &semaphore) != VK_SUCCESS)
		{
			showError("Error creating the render-complete semaphore");
			return false;
		}
	}

	// create depth image
	VkImageCreateInfo depthCreateInfo
	{
		.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
		.imageType = VK_IMAGE_TYPE_2D,
		.format = depthFormat,
		.extent{.width = swapchainWidth, .height = swapchainHeight, .depth = 1 },
		.mipLevels = 1,
		.arrayLayers = 1,
		.samples = VK_SAMPLE_COUNT_1_BIT,
		.tiling = VK_IMAGE_TILING_OPTIMAL,
		.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
		.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
	};

	VmaAllocationCreateInfo allocInfo
	{
		.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
		.usage = VMA_MEMORY_USAGE_AUTO
	};
	if (vmaCreateImage(vmaAllocator, &depthCreateInfo, &allocInfo, &depthImage, &depthImageAllocation, nullptr) != VK_SUCCESS)
	{
		showError("Error allocating depth image");
		return false;
	}
	
	VkImageViewCreateInfo depthImgViewInfo
	{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = depthImage,
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = depthFormat,
		.subresourceRange{.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT, .levelCount = 1, .layerCount = 1}
	};
	if (vkCreateImageView(device, &depthImgViewInfo, nullptr, &depthImageView) != VK_SUCCESS)
	{
		showError("Error creating depth image view");
		return false;
	}

	for (FrameResources& res : frameResources) {
		if (!createHdrTarget(res)) {
			return false;
		}
		if (!createBloomTargets(res)) {
			return false;
		}
	}


	return true;
}

void Application::destroySwapchain()
{
	destroyHdrTargets();
	destroyBloomTargets();
	for (VkImageView swapchainImgView : swapchainImageViews)
	{
		vkDestroyImageView(device, swapchainImgView, nullptr);
	}
	swapchainImageViews.clear();

	// destroy render-complete ssemaphores
	for (VkSemaphore &semaphore : renderCompleteSemaphores)
	{
		vkDestroySemaphore(device, semaphore, nullptr);
	}
	renderCompleteSemaphores.clear();

	if (swapchain)
	{
		vkDestroySwapchainKHR(device, swapchain, nullptr);
		swapchain = nullptr;
	}

	// destroy the depth buffer along with the swapchain
	if (depthImageView)
	{
		vkDestroyImageView(device, depthImageView, nullptr);
		vmaDestroyImage(vmaAllocator, depthImage, depthImageAllocation);
		depthImageView = nullptr;
	}
}

VkShaderModule Application::createShaderModule(const std::string &fileName, shaderc_shader_kind kind) const
{
	// read shader file from disk
	const std::filesystem::path shaderPath = std::filesystem::path(ATOM_SHADER_DIR) / fileName;
	const std::string src = readTextFile(shaderPath.string());
	if (src.empty())
	{
		showError("Specified shader file doesn't exist: " + shaderPath.string());
		return VK_NULL_HANDLE;
	}

	// compile the shader to SPIR-V
	std::cout << "Compiling shader: " << shaderPath << std::endl;
	shaderc::Compiler compiler;
	shaderc::CompileOptions opts;
	opts.SetTargetEnvironment(shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_4);
	opts.SetTargetSpirv(shaderc_spirv_version_1_6);
	opts.SetOptimizationLevel(shaderc_optimization_level_performance);
	shaderc::CompilationResult result = compiler.CompileGlslToSpv(src, kind, fileName.c_str(), opts);

	if (result.GetCompilationStatus() != shaderc_compilation_status_success)
	{
		std::cerr << "Shader Compilation Error: " << result.GetErrorMessage() << std::endl;
		return nullptr;
	}
	std::vector<uint32_t> spv = { result.cbegin(), result.cend() };

	// pass spir-v to vulkan and create shader-module
	VkShaderModuleCreateInfo moduleCreateInfo
	{
		.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
		.codeSize = spv.size() * sizeof(uint32_t),
		.pCode = spv.data()
	};
	VkShaderModule shaderModule = nullptr;
	if (vkCreateShaderModule(device, &moduleCreateInfo, nullptr, &shaderModule) != VK_SUCCESS)
	{
		showError("Error creating shader module");
		return nullptr;
	}
	return shaderModule;
}

bool Application::createShaders()
{
	// Raymarch shaders
	if (vertShader = createShaderModule("shader.vert", shaderc_vertex_shader); !vertShader)
	{
		return false;
	}

	if (fragShader = createShaderModule("shader.frag", shaderc_fragment_shader); !fragShader)
	{
		return false;
	}

	// Composite shaders
	if (compositeVertShader = createShaderModule("composite.vert", shaderc_vertex_shader); !compositeVertShader)
	{
		return false;
	}

	if (compositeFragShader = createShaderModule("composite.frag", shaderc_fragment_shader); !compositeFragShader)
	{
		return false;
	}
	if (brightPassFragShader = createShaderModule("brightpass.frag", shaderc_fragment_shader); !brightPassFragShader)
	{
		return false;
	}

	if (blurFragShader = createShaderModule("blur.frag", shaderc_fragment_shader); !blurFragShader)
	{
		return false;
	}

	if (finalCompositeFragShader = createShaderModule("finalComposite.frag",shaderc_fragment_shader); !finalCompositeFragShader)
	{
		return false;
	}
	return true;
}

VkPipeline Application::createGraphicsPipeline()
{
	// Pipeline layout
	VkPushConstantRange viewportPushConstantRange
	{
		.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
		.offset = 0,
		.size = sizeof(RaymarchPushConstants)
	};

	VkPipelineLayoutCreateInfo pipelineLayoutInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = 0,
		.pushConstantRangeCount = 1,
		.pPushConstantRanges = &viewportPushConstantRange
	};

	if (vkCreatePipelineLayout(
		device,
		&pipelineLayoutInfo,
		nullptr,
		&pipelineLayout
	) != VK_SUCCESS)
	{
		showError("Unable to create the pipeline layout");
		return nullptr;
	}


	// Shader stages
	const char* entryPoint = "main";

	std::vector<VkPipelineShaderStageCreateInfo> shaderStages
	{
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_VERTEX_BIT,
			.module = vertShader,
			.pName = entryPoint
		},
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
			.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
			.module = fragShader,
			.pName = entryPoint
		}
	};


	// Vertex input: procedural geometry.
	VkPipelineVertexInputStateCreateInfo vertInputInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO
	};


	// Input assembly
	VkPipelineInputAssemblyStateCreateInfo inputAssemblyInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST
	};


	// Depth configuration
	VkPipelineDepthStencilStateCreateInfo depthStencilInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,

		.depthTestEnable = VK_FALSE,

		// Important for transparent particles:
		// test depth, but don't prevent later particles
		// from contributing to the cloud.
		.depthWriteEnable = VK_FALSE,

		.depthCompareOp = VK_COMPARE_OP_ALWAYS,

		.depthBoundsTestEnable = VK_FALSE,
		.stencilTestEnable = VK_FALSE
	};


	// Dynamic viewport and scissor
	VkPipelineViewportStateCreateInfo viewportInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.viewportCount = 1,
		.pViewports = nullptr,
		.scissorCount = 1,
		.pScissors = nullptr
	};


	// Rasterizer
	VkPipelineRasterizationStateCreateInfo rasterInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.polygonMode = VK_POLYGON_MODE_FILL,

		// Billboard quads must be visible from both sides.
		.cullMode = VK_CULL_MODE_NONE,

		.frontFace = VK_FRONT_FACE_CLOCKWISE,
		.lineWidth = 1.0f
	};


	// Multisampling
	VkPipelineMultisampleStateCreateInfo multiSampleInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT
	};


	// ========================================================
	// ADDITIVE BLENDING
	// ========================================================

	VkPipelineColorBlendAttachmentState attachState
	{
		.blendEnable = VK_FALSE,
		.colorWriteMask =
			VK_COLOR_COMPONENT_R_BIT |
			VK_COLOR_COMPONENT_G_BIT |
			VK_COLOR_COMPONENT_B_BIT |
			VK_COLOR_COMPONENT_A_BIT
	};

	VkPipelineColorBlendStateCreateInfo blendInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
		.attachmentCount = 1,
		.pAttachments = &attachState
	};


	// Dynamic state
	std::vector<VkDynamicState> dynamicState
	{
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR
	};

	VkPipelineDynamicStateCreateInfo dynamicStateInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount =
			static_cast<uint32_t>(dynamicState.size()),
		.pDynamicStates = dynamicState.data()
	};


	// Dynamic rendering configuration
	VkFormat colorAttachmentFormats[] = {
		VK_FORMAT_R16G16B16A16_SFLOAT
	};
	VkPipelineRenderingCreateInfo renderInfo
	{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
		.colorAttachmentCount = 1,
		.pColorAttachmentFormats = colorAttachmentFormats,
		.depthAttachmentFormat = VK_FORMAT_UNDEFINED
	};


	// Graphics pipeline
	VkGraphicsPipelineCreateInfo pipelineInfo
	{
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.pNext = &renderInfo,

		.stageCount = static_cast<uint32_t>(shaderStages.size()),
		.pStages = shaderStages.data(),

		.pVertexInputState = &vertInputInfo,
		.pInputAssemblyState = &inputAssemblyInfo,
		.pViewportState = &viewportInfo,
		.pRasterizationState = &rasterInfo,
		.pMultisampleState = &multiSampleInfo,
		.pDepthStencilState = &depthStencilInfo,
		.pColorBlendState = &blendInfo,
		.pDynamicState = &dynamicStateInfo,

		.layout = pipelineLayout,
		.renderPass = VK_NULL_HANDLE
	};

	if (vkCreateGraphicsPipelines(
		device,
		nullptr,
		1,
		&pipelineInfo,
		nullptr,
		&pipeline
	) != VK_SUCCESS)
	{
		showError("Error creating the pipeline");
		return nullptr;
	}

	return pipeline;
}

bool Application::createSyncResources()
{
	VkSemaphoreTypeCreateInfo semaphoreTypeInfo
	{
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,
		.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE,
		.initialValue = MaxFramesInFlight
	};
	VkSemaphoreCreateInfo semaphoreInfo
	{
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
		.pNext = &semaphoreTypeInfo
	};
	if (vkCreateSemaphore(device, &semaphoreInfo, nullptr, &timelineSemaphore) != VK_SUCCESS)
	{
		showError("Unable to create the timeline semaphore");
		return false;
	}

	// per-frame image-acquire semaphores
	for (FrameResources &res : frameResources)
	{
		// create the binary semaphores
		VkSemaphoreCreateInfo semaphoreInfo{ .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
		if (vkCreateSemaphore(device, &semaphoreInfo, nullptr, &res.imageAcquiredSemaphore) != VK_SUCCESS)
		{
			showError("Error creating the per-frame image-acquire semaphore");
			return false;
		}
	}

	return true;
}

bool Application::createCommandBuffers()
{
	for (FrameResources &res : frameResources)
	{
		// we'll give each frame its own pool, faster cmd buffer resets this way
		VkCommandPoolCreateInfo poolInfo
		{
			.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
			.queueFamilyIndex = gfxQueueFamIdx
		};
		if (vkCreateCommandPool(device, &poolInfo, nullptr, &res.commandPool) != VK_SUCCESS)
		{
			showError("Unable to create command buffer pool");
			return false;
		}

		// create the command buffer for this frame
		VkCommandBufferAllocateInfo cmdAllocInfo
		{
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = res.commandPool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = 1,
		};

		if (vkAllocateCommandBuffers(device, &cmdAllocInfo, &res.commandBuffer) != VK_SUCCESS)
		{
			showError("Unable to allocate command buffer");
			return false;
		}
	}
	return true;
}



void Application::render()
{
	if (pipeline == VK_NULL_HANDLE ||
		pipelineLayout == VK_NULL_HANDLE ||
		brightPassPipeline == VK_NULL_HANDLE ||
		compositePipelineLayout == VK_NULL_HANDLE ||
		blurPipeline == VK_NULL_HANDLE ||
		blurPipelineLayout == VK_NULL_HANDLE ||
		finalCompositePipeline == VK_NULL_HANDLE ||
		finalCompositePipelineLayout == VK_NULL_HANDLE)
	{
		showError("Cannot render because a graphics pipeline or pipeline layout is unavailable");
		running = false;
		return;
	}

	if (requireSwapchainRecreate)
	{
		if (vkDeviceWaitIdle(device) != VK_SUCCESS)
		{
			showError("Failed to wait for device idle during swapchain recreation");
			running = false;
			return;
		}

		if (vkResetDescriptorPool(device, CompositeDescriptorPool, 0) != VK_SUCCESS)
		{
			showError("Failed to reset composite descriptor pool");
			return;
		}

		destroySwapchain();

		if (!createSwapchain(width, height))
		{
			showError("Failed to recreate swapchain");
			return;
		}

		if (!createCompositeDescriptorSets())
		{
			showError("Failed to recreate composite descriptor sets");
			return;
		}

		if (!createBloomDescriptorSets())
		{
			showError("Failed to recreate bloom descriptor sets");
			return;
		}

		if (!createFinalCompositeDescriptorSets())
		{
			showError("Failed to recreate final composite descriptor sets");
			return;
		}

		ImGui_ImplVulkan_SetMinImageCount(swapchainMinImageCount);
		requireSwapchainRecreate = false;
	}

	const uint32_t frameResIndex = static_cast<uint32_t>(frameIndex % MaxFramesInFlight);
	const uint64_t signalValue = nextSignalValue;
	const uint64_t waitValue = signalValue - MaxFramesInFlight;

	VkSemaphoreWaitInfo waitInfo
	{
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
		.semaphoreCount = 1,
		.pSemaphores = &timelineSemaphore,
		.pValues = &waitValue
	};

	VkResult waitResult = vkWaitSemaphores(device, &waitInfo, UINT64_MAX);

	if (waitResult != VK_SUCCESS)
	{
		showError("Failed to wait for frame semaphore: " + std::to_string(waitResult));
		running = false;
		return;
	}

	FrameResources& res = frameResources[frameResIndex];

	if (res.compositeDescriptorSet == VK_NULL_HANDLE ||
		res.horizontalBlurDescriptorSet == VK_NULL_HANDLE ||
		res.verticalBlurDescriptorSet == VK_NULL_HANDLE ||
		res.finalCompositeDescriptorSet == VK_NULL_HANDLE)
	{
		showError("Frame descriptor sets are unavailable");
		running = false;
		return;
	}

	vkResetCommandPool(device, res.commandPool, 0);

	VkSemaphore imageAcquireSemaphore = res.imageAcquiredSemaphore;

	uint32_t imageIndex = 0;

	VkResult acquireResult = vkAcquireNextImageKHR(
		device,
		swapchain,
		UINT64_MAX,
		imageAcquireSemaphore,
		VK_NULL_HANDLE,
		&imageIndex
	);

	if (acquireResult == VK_ERROR_OUT_OF_DATE_KHR)
	{
		requireSwapchainRecreate = true;
		return;
	}
	else if (acquireResult == VK_SUBOPTIMAL_KHR)
	{
		requireSwapchainRecreate = true;
	}
	else if (acquireResult != VK_SUCCESS)
	{
		showError("Failed to acquire swapchain image: " + std::to_string(acquireResult));
		return;
	}

	VkCommandBufferBeginInfo cmdBeginInfo
	{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
	};

	VkResult beginResult = vkBeginCommandBuffer(res.commandBuffer, &cmdBeginInfo);

	if (beginResult != VK_SUCCESS)
	{
		showError("Failed to begin command buffer: " + std::to_string(beginResult));
		running = false;
		return;
	}

	auto transitionToColorAttachment = [&](VkImage image, VkImageLayout& currentLayout) -> bool
		{
			VkPipelineStageFlags2 srcStage = VK_PIPELINE_STAGE_2_NONE;
			VkAccessFlags2 srcAccess = 0;

			if (currentLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
			{
				srcStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
				srcAccess = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
			}
			else if (currentLayout != VK_IMAGE_LAYOUT_UNDEFINED)
			{
				showError("Unexpected image layout before color attachment transition");
				return false;
			}

			VkImageMemoryBarrier2 barrier
			{
				.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
				.srcStageMask = srcStage,
				.srcAccessMask = srcAccess,
				.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
				.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
				.oldLayout = currentLayout,
				.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
				.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				.image = image,
				.subresourceRange = {
					.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
					.baseMipLevel = 0,
					.levelCount = 1,
					.baseArrayLayer = 0,
					.layerCount = 1
				}
			};

			VkDependencyInfo dependencyInfo
			{
				.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
				.imageMemoryBarrierCount = 1,
				.pImageMemoryBarriers = &barrier
			};

			vkCmdPipelineBarrier2(res.commandBuffer, &dependencyInfo);

			currentLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

			return true;
		};

	auto transitionToShaderRead = [&](VkImage image, VkImageLayout& currentLayout) -> bool
		{
			if (currentLayout != VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
			{
				showError("Unexpected image layout before shader read transition");
				return false;
			}

			VkImageMemoryBarrier2 barrier
			{
				.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
				.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
				.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
				.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
				.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
				.oldLayout = currentLayout,
				.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
				.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				.image = image,
				.subresourceRange = {
					.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
					.baseMipLevel = 0,
					.levelCount = 1,
					.baseArrayLayer = 0,
					.layerCount = 1
				}
			};

			VkDependencyInfo dependencyInfo
			{
				.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
				.imageMemoryBarrierCount = 1,
				.pImageMemoryBarriers = &barrier
			};

			vkCmdPipelineBarrier2(res.commandBuffer, &dependencyInfo);

			currentLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

			return true;
		};

	VkImageMemoryBarrier2 swapchainBarrier
	{
		.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
		.srcStageMask = VK_PIPELINE_STAGE_2_NONE,
		.srcAccessMask = 0,
		.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
		.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = swapchainImages[imageIndex],
		.subresourceRange = {
			.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
			.baseMipLevel = 0,
			.levelCount = 1,
			.baseArrayLayer = 0,
			.layerCount = 1
		}
	};

	VkDependencyInfo swapchainDependency
	{
		.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
		.imageMemoryBarrierCount = 1,
		.pImageMemoryBarriers = &swapchainBarrier
	};

	vkCmdPipelineBarrier2(res.commandBuffer, &swapchainDependency);

	if (!transitionToColorAttachment(res.hdrImage, res.hdrLayout))
		return;

	VkRenderingAttachmentInfo hdrColorAttachment
	{
		.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
		.imageView = res.hdrImageView,
		.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
		.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
		.clearValue = {
			.color = { { 0.0f, 0.0f, 0.0f, 1.0f } }
		}
	};

	VkRenderingInfo hdrRenderingInfo
	{
		.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
		.renderArea = {
			.offset = { 0, 0 },
			.extent = { swapchainWidth, swapchainHeight }
		},
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &hdrColorAttachment
	};

	VkViewport viewport
	{
		.x = 0.0f,
		.y = 0.0f,
		.width = static_cast<float>(swapchainWidth),
		.height = static_cast<float>(swapchainHeight),
		.minDepth = 0.0f,
		.maxDepth = 1.0f
	};

	VkRect2D scissor
	{
		.offset{ .x = 0, .y = 0 },
		.extent{ .width = swapchainWidth, .height = swapchainHeight }
	};

	vkCmdBeginRendering(res.commandBuffer, &hdrRenderingInfo);

	vkCmdSetViewport(res.commandBuffer, 0, 1, &viewport);
	vkCmdSetScissor(res.commandBuffer, 0, 1, &scissor);

	vkCmdBindPipeline(
		res.commandBuffer,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		pipeline
	);

	const float aspectRatio =
		static_cast<float>(swapchainWidth) /
		static_cast<float>(swapchainHeight);

	glm::mat4 view = camera.getViewMatrix();
	glm::mat4 projection = camera.getProjectionMatrix(aspectRatio);
	glm::mat4 viewProjection = projection * view;

	RaymarchPushConstants pushConstants{};
	pushConstants.inverseViewProjection = glm::inverse(viewProjection);
	pushConstants.cameraPosition = glm::vec4(camera.getPosition(), 1.0f);
	pushConstants.params = glm::vec4(
		static_cast<float>(swapchainWidth),
		static_cast<float>(swapchainHeight),
		orbitalScale,
		densityStrength
	);
	pushConstants.appearance = glm::vec4(
		particleTint[0],
		particleTint[1],
		particleTint[2],
		static_cast<float>(orbitalType)
	);

	vkCmdPushConstants(
		res.commandBuffer,
		pipelineLayout,
		VK_SHADER_STAGE_FRAGMENT_BIT,
		0,
		sizeof(RaymarchPushConstants),
		&pushConstants
	);

	vkCmdDraw(res.commandBuffer, 3, 1, 0, 0);
	vkCmdEndRendering(res.commandBuffer);

	if (!transitionToShaderRead(res.hdrImage, res.hdrLayout))
		return;

	if (!transitionToColorAttachment(res.brightImage, res.brightLayout))
		return;

	VkRenderingAttachmentInfo brightColorAttachment
	{
		.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
		.imageView = res.brightImageView,
		.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
		.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
		.clearValue = {
			.color = { { 0.0f, 0.0f, 0.0f, 0.0f } }
		}
	};

	VkRenderingInfo brightRenderingInfo
	{
		.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
		.renderArea = {
			.offset = { 0, 0 },
			.extent = { swapchainWidth, swapchainHeight }
		},
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &brightColorAttachment
	};

	vkCmdBeginRendering(res.commandBuffer, &brightRenderingInfo);

	vkCmdSetViewport(res.commandBuffer, 0, 1, &viewport);
	vkCmdSetScissor(res.commandBuffer, 0, 1, &scissor);

	vkCmdBindPipeline(
		res.commandBuffer,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		brightPassPipeline
	);

	vkCmdBindDescriptorSets(
		res.commandBuffer,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		compositePipelineLayout,
		0,
		1,
		&res.compositeDescriptorSet,
		0,
		nullptr
	);

	vkCmdDraw(res.commandBuffer, 3, 1, 0, 0);

	vkCmdEndRendering(res.commandBuffer);

	if (!transitionToShaderRead(res.brightImage, res.brightLayout))
		return;

	if (!transitionToColorAttachment(res.blurImageA, res.blurLayoutA))
		return;

	VkRenderingAttachmentInfo blurImageAAttachment
	{
		.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
		.imageView = res.blurImageViewA,
		.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
		.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
		.clearValue = {
			.color = { { 0.0f, 0.0f, 0.0f, 0.0f } }
		}
	};

	VkRenderingInfo horizontalBlurRenderingInfo
	{
		.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
		.renderArea = {
			.offset = { 0, 0 },
			.extent = { swapchainWidth, swapchainHeight }
		},
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &blurImageAAttachment
	};

	vkCmdBeginRendering(res.commandBuffer, &horizontalBlurRenderingInfo);

	vkCmdSetViewport(res.commandBuffer, 0, 1, &viewport);
	vkCmdSetScissor(res.commandBuffer, 0, 1, &scissor);

	vkCmdBindPipeline(
		res.commandBuffer,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		blurPipeline
	);

	vkCmdBindDescriptorSets(
		res.commandBuffer,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		blurPipelineLayout,
		0,
		1,
		&res.horizontalBlurDescriptorSet,
		0,
		nullptr
	);

	glm::vec2 horizontalBlurDirection{ 1.0f, 0.0f };

	vkCmdPushConstants(
		res.commandBuffer,
		blurPipelineLayout,
		VK_SHADER_STAGE_FRAGMENT_BIT,
		0,
		sizeof(glm::vec2),
		&horizontalBlurDirection
	);

	vkCmdDraw(res.commandBuffer, 3, 1, 0, 0);
	vkCmdEndRendering(res.commandBuffer);

	if (!transitionToShaderRead(res.blurImageA, res.blurLayoutA))
		return;

	if (!transitionToColorAttachment(res.blurImageB, res.blurLayoutB))
		return;

	VkRenderingAttachmentInfo blurImageBAttachment
	{
		.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
		.imageView = res.blurImageViewB,
		.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
		.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
		.clearValue = {
			.color = { { 0.0f, 0.0f, 0.0f, 0.0f } }
		}
	};

	VkRenderingInfo verticalBlurRenderingInfo
	{
		.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
		.renderArea = {
			.offset = { 0, 0 },
			.extent = { swapchainWidth, swapchainHeight }
		},
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &blurImageBAttachment
	};

	vkCmdBeginRendering(res.commandBuffer, &verticalBlurRenderingInfo);

	vkCmdSetViewport(res.commandBuffer, 0, 1, &viewport);
	vkCmdSetScissor(res.commandBuffer, 0, 1, &scissor);

	vkCmdBindPipeline(
		res.commandBuffer,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		blurPipeline
	);

	vkCmdBindDescriptorSets(
		res.commandBuffer,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		blurPipelineLayout,
		0,
		1,
		&res.verticalBlurDescriptorSet,
		0,
		nullptr
	);

	glm::vec2 verticalBlurDirection{ 0.0f, 1.0f };

	vkCmdPushConstants(
		res.commandBuffer,
		blurPipelineLayout,
		VK_SHADER_STAGE_FRAGMENT_BIT,
		0,
		sizeof(glm::vec2),
		&verticalBlurDirection
	);

	vkCmdDraw(res.commandBuffer, 3, 1, 0, 0);
	vkCmdEndRendering(res.commandBuffer);

	if (!transitionToShaderRead(res.blurImageB, res.blurLayoutB))
		return;

	VkRenderingAttachmentInfo colorAttachInfo
	{
		.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
		.imageView = swapchainImageViews[imageIndex],
		.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
		.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
		.clearValue = {
			.color = { { 0.01f, 0.01f, 0.01f, 1.0f } }
		}
	};

	VkRenderingInfo renderingInfo
	{
		.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
		.renderArea = {
			.offset = { 0, 0 },
			.extent = { swapchainWidth, swapchainHeight }
		},
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &colorAttachInfo
	};

	vkCmdBeginRendering(res.commandBuffer, &renderingInfo);

	vkCmdSetViewport(res.commandBuffer, 0, 1, &viewport);
	vkCmdSetScissor(res.commandBuffer, 0, 1, &scissor);

	vkCmdBindPipeline(
		res.commandBuffer,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		finalCompositePipeline
	);

	vkCmdBindDescriptorSets(
		res.commandBuffer,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		finalCompositePipelineLayout,
		0,
		1,
		&res.finalCompositeDescriptorSet,
		0,
		nullptr
	);

	vkCmdDraw(res.commandBuffer, 3, 1, 0, 0);
	ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), res.commandBuffer);

	vkCmdEndRendering(res.commandBuffer);

	VkImageMemoryBarrier2 presentLayoutBarrier
	{
		.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
		.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		.dstStageMask = VK_PIPELINE_STAGE_2_NONE,
		.dstAccessMask = 0,
		.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = swapchainImages[imageIndex],
		.subresourceRange = {
			.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
			.baseMipLevel = 0,
			.levelCount = 1,
			.baseArrayLayer = 0,
			.layerCount = 1
		}
	};

	VkDependencyInfo presentDepInfo
	{
		.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
		.imageMemoryBarrierCount = 1,
		.pImageMemoryBarriers = &presentLayoutBarrier
	};

	vkCmdPipelineBarrier2(res.commandBuffer, &presentDepInfo);

	VkResult endResult = vkEndCommandBuffer(res.commandBuffer);

	if (endResult != VK_SUCCESS)
	{
		showError("Failed to end command buffer: " + std::to_string(endResult));
		running = false;
		return;
	}

	VkSemaphoreSubmitInfo imageAcquireWaitInfo
	{
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
		.semaphore = imageAcquireSemaphore,
		.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT
	};

	std::vector<VkSemaphoreSubmitInfo> semaphoreSignals
	{
		{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = renderCompleteSemaphores[imageIndex],
			.stageMask = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT
		},
		{
			.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
			.semaphore = timelineSemaphore,
			.value = signalValue,
			.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT
		}
	};

	VkCommandBufferSubmitInfo cmdSubmitInfo
	{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
		.commandBuffer = res.commandBuffer
	};

	VkSubmitInfo2 submitInfo
	{
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
		.waitSemaphoreInfoCount = 1,
		.pWaitSemaphoreInfos = &imageAcquireWaitInfo,
		.commandBufferInfoCount = 1,
		.pCommandBufferInfos = &cmdSubmitInfo,
		.signalSemaphoreInfoCount = static_cast<uint32_t>(semaphoreSignals.size()),
		.pSignalSemaphoreInfos = semaphoreSignals.data()
	};

	VkResult submitResult = vkQueueSubmit2(gfxQueue, 1, &submitInfo, VK_NULL_HANDLE);

	if (submitResult != VK_SUCCESS)
	{
		showError("Failed to submit command buffer: " + std::to_string(submitResult));
		running = false;
		return;
	}

	frameIndex++;
	nextSignalValue++;

	VkPresentInfoKHR presentInfo
	{
		.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &renderCompleteSemaphores[imageIndex],
		.swapchainCount = 1,
		.pSwapchains = &swapchain,
		.pImageIndices = &imageIndex,
		.pResults = nullptr
	};

	VkResult presentResult = vkQueuePresentKHR(gfxQueue, &presentInfo);

	if (presentResult == VK_ERROR_OUT_OF_DATE_KHR ||
		presentResult == VK_SUBOPTIMAL_KHR)
	{
		requireSwapchainRecreate = true;
	}
	else if (presentResult != VK_SUCCESS)
	{
		showError("Failed to present swapchain image: " + std::to_string(presentResult));
	}
}

bool Application::createCompositeDescriptorSetLayout() {
	VkDescriptorSetLayoutBinding compositeBinding{
		.binding = 0,
		.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
		.descriptorCount = 1,
		.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
		.pImmutableSamplers = nullptr
	};
	VkDescriptorSetLayoutCreateInfo compositeCreateInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		.bindingCount = 1,
		.pBindings = &compositeBinding
	};
	VkResult result = vkCreateDescriptorSetLayout(device, &compositeCreateInfo, nullptr, &compositeDescriptorSetLayout);
	if (result != VK_SUCCESS) {
		showError("Error Creating Descriptor Resources");
		std::cerr << "Error Creating Descriptor Resources" << std::endl;
		return false;
	}
	return true;
};

bool Application::createHdrSampler() {
	VkSamplerCreateInfo compositeSampler{
		.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.magFilter = VK_FILTER_LINEAR,
		.minFilter = VK_FILTER_LINEAR,
		.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
		.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
		.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
		.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
		.mipLodBias = 0.0,
		.anisotropyEnable = VK_FALSE,
		.maxAnisotropy = 1.0f,
		.compareEnable = VK_FALSE,
		.compareOp = VK_COMPARE_OP_ALWAYS,
		.minLod = 0.0f,
		.maxLod = 0.0f,
		.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
		.unnormalizedCoordinates = VK_FALSE
	};
	VkResult result = vkCreateSampler(device, &compositeSampler, nullptr, &hdrSampler);
	if (result != VK_SUCCESS) {
		showError("Error Creating Sampler Resources");
		std::cerr << "Error Creating Sampler Resources" << std::endl;
		return false;
	}
	return true;
}

bool Application::createCompositeDescriptorPool()
{
	VkDescriptorPoolSize poolSize
	{
		.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
		.descriptorCount = MaxFramesInFlight * 5
	};

	VkDescriptorPoolCreateInfo poolInfo
	{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
		.flags = 0,
		.maxSets = MaxFramesInFlight * 4,
		.poolSizeCount = 1,
		.pPoolSizes = &poolSize
	};

	VkResult result = vkCreateDescriptorPool(
		device,
		&poolInfo,
		nullptr,
		&CompositeDescriptorPool
	);

	if (result != VK_SUCCESS)
	{
		showError("Failed to create composite descriptor pool. VkResult: " +
			std::to_string(result));
		return false;
	}

	return true;
}
bool Application::createCompositeDescriptorSets()
{
	// One descriptor set layout for each frame
	std::array<VkDescriptorSetLayout, MaxFramesInFlight> layouts{};

	for (uint32_t i = 0; i < MaxFramesInFlight; i++)
	{
		layouts[i] = compositeDescriptorSetLayout;
	}

	// Allocate descriptor sets
	std::array<VkDescriptorSet, MaxFramesInFlight> descriptorSets{};

	VkDescriptorSetAllocateInfo allocationInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.descriptorPool = CompositeDescriptorPool,
		.descriptorSetCount = MaxFramesInFlight,
		.pSetLayouts = layouts.data()
	};

	VkResult result = vkAllocateDescriptorSets(
		device,
		&allocationInfo,
		descriptorSets.data()
	);

	if (result != VK_SUCCESS)
	{
		std::cerr << "Failed to allocate composite descriptor sets. VkResult: "
			<< result << '\n';

		return false;
	}

	// Connect each descriptor set to its corresponding HDR image
	for (uint32_t i = 0; i < MaxFramesInFlight; i++)
	{
		frameResources[i].compositeDescriptorSet = descriptorSets[i];

		VkDescriptorImageInfo imageInfo{
			.sampler = hdrSampler,
			.imageView = frameResources[i].hdrImageView,
			.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		};

		VkWriteDescriptorSet descriptorWrite{
			.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,

			.dstSet = frameResources[i].compositeDescriptorSet,
			.dstBinding = 0,
			.dstArrayElement = 0,

			.descriptorCount = 1,
			.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,

			.pImageInfo = &imageInfo
		};

		vkUpdateDescriptorSets(
			device,
			1,
			&descriptorWrite,
			0,
			nullptr
		);
	}

	return true;
}

bool Application::createCompositePipelineLayout() {
	VkPipelineLayoutCreateInfo layoutCreationInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.setLayoutCount = 1,
		.pSetLayouts = &compositeDescriptorSetLayout,
		.pushConstantRangeCount = 0,
		.pPushConstantRanges = nullptr
	};
	VkResult result = vkCreatePipelineLayout(device, &layoutCreationInfo, nullptr, &compositePipelineLayout);
	if (result != VK_SUCCESS) {
		showError("Error Creating Composite Pipeline Layout");
		std::cerr << "Error Creating Composite Pipeline Layout" << std::endl;
		return false;
	};
	return true;
}

bool Application::createCompositePipeline()
{
	// Shader stages
	std::array<VkPipelineShaderStageCreateInfo, 2> shaderStages{
		{
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.stage = VK_SHADER_STAGE_VERTEX_BIT,
				.module = compositeVertShader,
				.pName = "main",
				.pSpecializationInfo = nullptr
			},
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
				.module = compositeFragShader,
				.pName = "main",
				.pSpecializationInfo = nullptr
			}
		}
	};

	// Vertex input
	VkPipelineVertexInputStateCreateInfo vertexInputInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		.vertexBindingDescriptionCount = 0,
		.pVertexBindingDescriptions = nullptr,
		.vertexAttributeDescriptionCount = 0,
		.pVertexAttributeDescriptions = nullptr
	};

	// Input assembly
	VkPipelineInputAssemblyStateCreateInfo inputAssemblyInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
		.primitiveRestartEnable = VK_FALSE
	};

	// Viewport state
	VkPipelineViewportStateCreateInfo viewportInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.viewportCount = 1,
		.pViewports = nullptr,
		.scissorCount = 1,
		.pScissors = nullptr
	};

	// Rasterization
	VkPipelineRasterizationStateCreateInfo rasterizationInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.depthClampEnable = VK_FALSE,
		.rasterizerDiscardEnable = VK_FALSE,
		.polygonMode = VK_POLYGON_MODE_FILL,
		.cullMode = VK_CULL_MODE_NONE,
		.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
		.depthBiasEnable = VK_FALSE,
		.lineWidth = 1.0f
	};

	// Multisampling
	VkPipelineMultisampleStateCreateInfo multisampleInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
		.sampleShadingEnable = VK_FALSE
	};

	// Color blending
	VkPipelineColorBlendAttachmentState colorBlendAttachment{
		.blendEnable = VK_FALSE,
		.colorWriteMask =
			VK_COLOR_COMPONENT_R_BIT |
			VK_COLOR_COMPONENT_G_BIT |
			VK_COLOR_COMPONENT_B_BIT |
			VK_COLOR_COMPONENT_A_BIT
	};

	VkPipelineColorBlendStateCreateInfo colorBlendInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
		.logicOpEnable = VK_FALSE,
		.attachmentCount = 1,
		.pAttachments = &colorBlendAttachment
	};

	// Dynamic states
	std::array<VkDynamicState, 2> dynamicStates{
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR
	};

	VkPipelineDynamicStateCreateInfo dynamicStateInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
		.pDynamicStates = dynamicStates.data()
	};

	// Dynamic rendering information
	VkPipelineRenderingCreateInfo renderingInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
		.colorAttachmentCount = 1,
		.pColorAttachmentFormats = &swapchainFormat,
		.depthAttachmentFormat = VK_FORMAT_UNDEFINED,
		.stencilAttachmentFormat = VK_FORMAT_UNDEFINED
	};

	// Graphics pipeline
	VkGraphicsPipelineCreateInfo pipelineInfo{
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.pNext = &renderingInfo,

		.stageCount = static_cast<uint32_t>(shaderStages.size()),
		.pStages = shaderStages.data(),

		.pVertexInputState = &vertexInputInfo,
		.pInputAssemblyState = &inputAssemblyInfo,
		.pTessellationState = nullptr,
		.pViewportState = &viewportInfo,
		.pRasterizationState = &rasterizationInfo,
		.pMultisampleState = &multisampleInfo,
		.pDepthStencilState = nullptr,
		.pColorBlendState = &colorBlendInfo,
		.pDynamicState = &dynamicStateInfo,

		.layout = compositePipelineLayout,

		.renderPass = VK_NULL_HANDLE,
		.subpass = 0,

		.basePipelineHandle = VK_NULL_HANDLE,
		.basePipelineIndex = -1
	};

	VkResult result = vkCreateGraphicsPipelines(
		device,
		VK_NULL_HANDLE,
		1,
		&pipelineInfo,
		nullptr,
		&compositePipeline
	);

	if (result != VK_SUCCESS)
	{
		showError("Failed to create composite pipeline: " +
			std::to_string(result));
		return false;
	}

	return true;
}

bool Application::createBloomTargets(FrameResources& res) {
	VkImageCreateInfo bloomImageInfo{
		.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
		.imageType = VK_IMAGE_TYPE_2D,
		.format = VK_FORMAT_R16G16B16A16_SFLOAT,
		.extent = { swapchainWidth, swapchainHeight, 1 },
		.mipLevels = 1,
		.arrayLayers = 1,
		.samples = VK_SAMPLE_COUNT_1_BIT,
		.tiling = VK_IMAGE_TILING_OPTIMAL,
		.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
		.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
	};
	VmaAllocationCreateInfo allocInfo{
		.usage = VMA_MEMORY_USAGE_AUTO
	};
	VkResult result = vmaCreateImage(vmaAllocator, &bloomImageInfo, &allocInfo, &res.brightImage, &res.brightAllocation, nullptr);
	if (result != VK_SUCCESS) {
		showError("Failed to create bloom image: " + std::to_string(result));
		return false;
	}

	VkImageViewCreateInfo imageViewInfo{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = res.brightImage,
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = VK_FORMAT_R16G16B16A16_SFLOAT,
		.subresourceRange{
			.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
			.baseMipLevel = 0,
			.levelCount = 1,
			.baseArrayLayer = 0,
			.layerCount = 1,
		}
	};

	result = vkCreateImageView(
		device,
		&imageViewInfo,
		nullptr,
		&res.brightImageView
	);

	if (result != VK_SUCCESS)
	{
		showError("Failed to create BrightImageView");

		vmaDestroyImage(
			vmaAllocator,
			res.brightImage,
			res.brightAllocation
		);
		res.brightImage = VK_NULL_HANDLE;
		res.brightAllocation = VK_NULL_HANDLE;

		return false;
	}

	VkResult result1 = vmaCreateImage(vmaAllocator, &bloomImageInfo, &allocInfo, &res.blurImageA, &res.blurAllocationA, nullptr);
	if (result1 != VK_SUCCESS) {
		showError("Failed to create Blur Image A:" + std::to_string(result1));
		return false;
	}

	VkImageViewCreateInfo BlurAimageViewInfo{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = res.blurImageA,
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = VK_FORMAT_R16G16B16A16_SFLOAT,
		.subresourceRange{
			.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
			.baseMipLevel = 0,
			.levelCount = 1,
			.baseArrayLayer = 0,
			.layerCount = 1,
		}
	};
	 
	result = vkCreateImageView(
		device,
		&BlurAimageViewInfo,
		nullptr,
		&res.blurImageViewA
	);

	if (result != VK_SUCCESS)
	{
		showError("Failed to create BlurImageViewA");

		vmaDestroyImage(
			vmaAllocator,
			res.brightImage,
			res.brightAllocation
		);
		res.brightImage = VK_NULL_HANDLE;
		res.brightAllocation = VK_NULL_HANDLE;

		return false;
	}

	VkResult result2 = vmaCreateImage(vmaAllocator, &bloomImageInfo, &allocInfo, &res.blurImageB, &res.blurAllocationB, nullptr);;
	if (result2 != VK_SUCCESS) {
		showError("Failed to create Blur Image B:" + std::to_string(result2));
		return false;
	}

	VkImageViewCreateInfo BlurBimageViewInfo{
		.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
		.image = res.blurImageB,
		.viewType = VK_IMAGE_VIEW_TYPE_2D,
		.format = VK_FORMAT_R16G16B16A16_SFLOAT,
		.subresourceRange{
			.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
			.baseMipLevel = 0,
			.levelCount = 1,
			.baseArrayLayer = 0,
			.layerCount = 1,
		}
	};
	result = vkCreateImageView(
		device,
		&BlurBimageViewInfo,
		nullptr,
		&res.blurImageViewB
	);

	if (result != VK_SUCCESS)
	{
		showError("Failed to create BrightImageViewB");

		vmaDestroyImage(
			vmaAllocator,
			res.brightImage,
			res.brightAllocation
		);
		res.brightImage = VK_NULL_HANDLE;
		res.brightAllocation = VK_NULL_HANDLE;

		return false;
	}
	return true;
};

void Application::destroyBloomTargets()
{
	for (FrameResources& res : frameResources)
	{
		if (res.brightImageView != VK_NULL_HANDLE)
		{
			vkDestroyImageView(device, res.brightImageView, nullptr);
			res.brightImageView = VK_NULL_HANDLE;
		}

		if (res.blurImageViewA != VK_NULL_HANDLE)
		{
			vkDestroyImageView(device, res.blurImageViewA, nullptr);
			res.blurImageViewA = VK_NULL_HANDLE;
		}

		if (res.blurImageViewB != VK_NULL_HANDLE)
		{
			vkDestroyImageView(device, res.blurImageViewB, nullptr);
			res.blurImageViewB = VK_NULL_HANDLE;
		}

		if (res.brightImage != VK_NULL_HANDLE)
		{
			vmaDestroyImage(vmaAllocator, res.brightImage, res.brightAllocation);
			res.brightImage = VK_NULL_HANDLE;
			res.brightAllocation = VK_NULL_HANDLE;
		}

		if (res.blurImageA != VK_NULL_HANDLE)
		{
			vmaDestroyImage(vmaAllocator, res.blurImageA, res.blurAllocationA);
			res.blurImageA = VK_NULL_HANDLE;
			res.blurAllocationA = VK_NULL_HANDLE;
		}

		if (res.blurImageB != VK_NULL_HANDLE)
		{
			vmaDestroyImage(vmaAllocator, res.blurImageB, res.blurAllocationB);
			res.blurImageB = VK_NULL_HANDLE;
			res.blurAllocationB = VK_NULL_HANDLE;
		}
		res.brightLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		res.blurLayoutA = VK_IMAGE_LAYOUT_UNDEFINED;
		res.blurLayoutB = VK_IMAGE_LAYOUT_UNDEFINED;
	}
}

bool Application::createBrightPassPipeline() {
	std::array<VkPipelineShaderStageCreateInfo, 2> shaderStages{
		{
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.stage = VK_SHADER_STAGE_VERTEX_BIT,
				.module = compositeVertShader,
				.pName = "main",
				.pSpecializationInfo = nullptr
			},
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
				.module = brightPassFragShader,
				.pName = "main",
				.pSpecializationInfo = nullptr
			}
		}
	};

	// Vertex input
	VkPipelineVertexInputStateCreateInfo vertexInputInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		.vertexBindingDescriptionCount = 0,
		.pVertexBindingDescriptions = nullptr,
		.vertexAttributeDescriptionCount = 0,
		.pVertexAttributeDescriptions = nullptr
	};

	// Input assembly
	VkPipelineInputAssemblyStateCreateInfo inputAssemblyInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
		.primitiveRestartEnable = VK_FALSE
	};

	// Viewport state
	VkPipelineViewportStateCreateInfo viewportInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.viewportCount = 1,
		.pViewports = nullptr,
		.scissorCount = 1,
		.pScissors = nullptr
	};

	// Rasterization
	VkPipelineRasterizationStateCreateInfo rasterizationInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.depthClampEnable = VK_FALSE,
		.rasterizerDiscardEnable = VK_FALSE,
		.polygonMode = VK_POLYGON_MODE_FILL,
		.cullMode = VK_CULL_MODE_NONE,
		.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
		.depthBiasEnable = VK_FALSE,
		.lineWidth = 1.0f
	};

	// Multisampling
	VkPipelineMultisampleStateCreateInfo multisampleInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
		.sampleShadingEnable = VK_FALSE
	};

	// Color blending
	VkPipelineColorBlendAttachmentState colorBlendAttachment{
		.blendEnable = VK_FALSE,
		.colorWriteMask =
			VK_COLOR_COMPONENT_R_BIT |
			VK_COLOR_COMPONENT_G_BIT |
			VK_COLOR_COMPONENT_B_BIT |
			VK_COLOR_COMPONENT_A_BIT
	};

	VkPipelineColorBlendStateCreateInfo colorBlendInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
		.logicOpEnable = VK_FALSE,
		.attachmentCount = 1,
		.pAttachments = &colorBlendAttachment
	};

	// Dynamic states
	std::array<VkDynamicState, 2> dynamicStates{
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR
	};

	VkPipelineDynamicStateCreateInfo dynamicStateInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
		.pDynamicStates = dynamicStates.data()
	};

	VkFormat format = VK_FORMAT_R16G16B16A16_SFLOAT;

	// Dynamic rendering information
	VkPipelineRenderingCreateInfo renderingInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
		.colorAttachmentCount = 1,
		.pColorAttachmentFormats = &format,
		.depthAttachmentFormat = VK_FORMAT_UNDEFINED,
		.stencilAttachmentFormat = VK_FORMAT_UNDEFINED
	};

	// Graphics pipeline
	VkGraphicsPipelineCreateInfo pipelineInfo{
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.pNext = &renderingInfo,

		.stageCount = static_cast<uint32_t>(shaderStages.size()),
		.pStages = shaderStages.data(),

		.pVertexInputState = &vertexInputInfo,
		.pInputAssemblyState = &inputAssemblyInfo,
		.pTessellationState = nullptr,
		.pViewportState = &viewportInfo,
		.pRasterizationState = &rasterizationInfo,
		.pMultisampleState = &multisampleInfo,
		.pDepthStencilState = nullptr,
		.pColorBlendState = &colorBlendInfo,
		.pDynamicState = &dynamicStateInfo,

		.layout = compositePipelineLayout,

		.renderPass = VK_NULL_HANDLE,
		.subpass = 0,

		.basePipelineHandle = VK_NULL_HANDLE,
		.basePipelineIndex = -1
	};

	VkResult result = vkCreateGraphicsPipelines(
		device,
		VK_NULL_HANDLE,
		1,
		&pipelineInfo,
		nullptr,
		&brightPassPipeline
	);

	if (result != VK_SUCCESS)
	{
		showError("Failed to create BrightPass pipeline: " +
			std::to_string(result));
		return false;
	}

	return true;
}

bool Application::createBlurPipelineLayout() {
	VkPushConstantRange PushConstantRange{
		.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
		.offset = 0,
		.size = sizeof(glm::vec2)
	};

	VkPipelineLayoutCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.setLayoutCount = 1,
		.pSetLayouts = &compositeDescriptorSetLayout,
		.pushConstantRangeCount = 1,
		.pPushConstantRanges = &PushConstantRange
	};
	VkResult result = vkCreatePipelineLayout(device, &createInfo, nullptr, &blurPipelineLayout);
	if (result != VK_SUCCESS) {
		return false;
	}
	return true;
}
bool Application::createBlurPipeline() {
	std::array<VkPipelineShaderStageCreateInfo, 2> shaderStages{
		{
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.stage = VK_SHADER_STAGE_VERTEX_BIT,
				.module = compositeVertShader,
				.pName = "main",
				.pSpecializationInfo = nullptr
			},
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
				.module = blurFragShader,
				.pName = "main",
				.pSpecializationInfo = nullptr
			}
		}
	};

	// Vertex input
	VkPipelineVertexInputStateCreateInfo vertexInputInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		.vertexBindingDescriptionCount = 0,
		.pVertexBindingDescriptions = nullptr,
		.vertexAttributeDescriptionCount = 0,
		.pVertexAttributeDescriptions = nullptr
	};

	// Input assembly
	VkPipelineInputAssemblyStateCreateInfo inputAssemblyInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
		.primitiveRestartEnable = VK_FALSE
	};

	// Viewport state
	VkPipelineViewportStateCreateInfo viewportInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.viewportCount = 1,
		.pViewports = nullptr,
		.scissorCount = 1,
		.pScissors = nullptr
	};

	// Rasterization
	VkPipelineRasterizationStateCreateInfo rasterizationInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.depthClampEnable = VK_FALSE,
		.rasterizerDiscardEnable = VK_FALSE,
		.polygonMode = VK_POLYGON_MODE_FILL,
		.cullMode = VK_CULL_MODE_NONE,
		.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
		.depthBiasEnable = VK_FALSE,
		.lineWidth = 1.0f
	};

	// Multisampling
	VkPipelineMultisampleStateCreateInfo multisampleInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
		.sampleShadingEnable = VK_FALSE
	};

	// Color blending
	VkPipelineColorBlendAttachmentState colorBlendAttachment{
		.blendEnable = VK_FALSE,
		.colorWriteMask =
			VK_COLOR_COMPONENT_R_BIT |
			VK_COLOR_COMPONENT_G_BIT |
			VK_COLOR_COMPONENT_B_BIT |
			VK_COLOR_COMPONENT_A_BIT
	};

	VkPipelineColorBlendStateCreateInfo colorBlendInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
		.logicOpEnable = VK_FALSE,
		.attachmentCount = 1,
		.pAttachments = &colorBlendAttachment
	};

	// Dynamic states
	std::array<VkDynamicState, 2> dynamicStates{
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR
	};

	VkPipelineDynamicStateCreateInfo dynamicStateInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
		.pDynamicStates = dynamicStates.data()
	};

	VkFormat format = VK_FORMAT_R16G16B16A16_SFLOAT;

	// Dynamic rendering information
	VkPipelineRenderingCreateInfo renderingInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
		.colorAttachmentCount = 1,
		.pColorAttachmentFormats = &format,
		.depthAttachmentFormat = VK_FORMAT_UNDEFINED,
		.stencilAttachmentFormat = VK_FORMAT_UNDEFINED
	};

	// Graphics pipeline
	VkGraphicsPipelineCreateInfo pipelineInfo{
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.pNext = &renderingInfo,

		.stageCount = static_cast<uint32_t>(shaderStages.size()),
		.pStages = shaderStages.data(),

		.pVertexInputState = &vertexInputInfo,
		.pInputAssemblyState = &inputAssemblyInfo,
		.pTessellationState = nullptr,
		.pViewportState = &viewportInfo,
		.pRasterizationState = &rasterizationInfo,
		.pMultisampleState = &multisampleInfo,
		.pDepthStencilState = nullptr,
		.pColorBlendState = &colorBlendInfo,
		.pDynamicState = &dynamicStateInfo,

		.layout = blurPipelineLayout,

		.renderPass = VK_NULL_HANDLE,
		.subpass = 0,

		.basePipelineHandle = VK_NULL_HANDLE,
		.basePipelineIndex = -1
	};

	VkResult result = vkCreateGraphicsPipelines(
		device,
		VK_NULL_HANDLE,
		1,
		&pipelineInfo,
		nullptr,
		&blurPipeline
	);

	if (result != VK_SUCCESS)
	{
		showError("Failed to create Blur pipeline: " +
			std::to_string(result));
		return false;
	}

	return true;
}

bool Application::createBloomDescriptorSets() {
	std::array<VkDescriptorSetLayout, MaxFramesInFlight * 2> layouts;

	layouts.fill(compositeDescriptorSetLayout);

	std::array<VkDescriptorSet, MaxFramesInFlight * 2> descriptorSets{};

	VkDescriptorSetAllocateInfo allocInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.descriptorPool = CompositeDescriptorPool,
		.descriptorSetCount = static_cast<uint32_t>(descriptorSets.size()),
		.pSetLayouts = layouts.data()
	};

	VkResult result = vkAllocateDescriptorSets(
		device,
		&allocInfo,
		descriptorSets.data()
	);
	if (result != VK_SUCCESS) {
		std::cerr << "Error Allocating Descriptor Sets" << std::endl;
		return false;
	}
	for (uint32_t i = 0; i < MaxFramesInFlight; i++)
	{
		frameResources[i].horizontalBlurDescriptorSet = descriptorSets[i * 2];
		frameResources[i].verticalBlurDescriptorSet = descriptorSets[i * 2 + 1];
	}
	for (uint32_t i = 0; i < MaxFramesInFlight; i++) {
		FrameResources& res = frameResources[i];
		VkDescriptorImageInfo horizontalImageInfo{
			.sampler = hdrSampler,
			.imageView = res.brightImageView,
			.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		};
		VkDescriptorImageInfo verticalImageInfo{
			.sampler = hdrSampler,
			.imageView = res.blurImageViewA,
			.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		};
		std::array<VkWriteDescriptorSet, 2> descriptorWrites{};
		descriptorWrites[0] = {
			.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
			.dstSet = res.horizontalBlurDescriptorSet,
			.dstBinding = 0,
			.dstArrayElement = 0,
			.descriptorCount = 1,
			.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
			.pImageInfo = &horizontalImageInfo
		};
		descriptorWrites[1] = {
			.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
			.dstSet = res.verticalBlurDescriptorSet,
			.dstBinding = 0,
			.dstArrayElement = 0,
			.descriptorCount = 1,
			.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
			.pImageInfo = &verticalImageInfo
		};
		vkUpdateDescriptorSets(
			device,
			static_cast<uint32_t>(descriptorWrites.size()),
			descriptorWrites.data(),
			0,
			nullptr
		);
	}
	return true;
}

bool Application::createFinalCompositeDescriptorSetLayout() {
	std::array<VkDescriptorSetLayoutBinding, 2> bindings{
		{
			{
				.binding = 0,
				.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
				.descriptorCount = 1,
				.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
				.pImmutableSamplers = nullptr
			},
			{
				.binding = 1,
				.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
				.descriptorCount = 1,
				.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
				.pImmutableSamplers = nullptr
			}
		}
	};

	VkDescriptorSetLayoutCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.bindingCount = static_cast<uint32_t>(bindings.size()),
		.pBindings = bindings.data()
	};

	VkResult result = vkCreateDescriptorSetLayout(
		device,
		&createInfo,
		nullptr,
		&finalCompositeDescriptorSetLayout
	);

	if (result != VK_SUCCESS)
	{
		showError("Failed to create final composite descriptor set layout: " +
			std::to_string(result));
		return false;
	}

	return true;
}
bool Application::createFinalCompositePipelineLayout() {
	VkPipelineLayoutCreateInfo createInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.setLayoutCount = 1,
		.pSetLayouts = &finalCompositeDescriptorSetLayout,
		.pushConstantRangeCount = 0,
		.pPushConstantRanges = nullptr
	};
	VkResult result = vkCreatePipelineLayout(device, &createInfo, nullptr, &finalCompositePipelineLayout);
	if (result != VK_SUCCESS) {
		showError("Error creating pipeline Layout" + std::to_string(result));
		return false;
	}
	return true;
}

bool Application::createFinalCompositeDescriptorSets() {
	std::array<VkDescriptorSetLayout, MaxFramesInFlight> layouts;

	layouts.fill(finalCompositeDescriptorSetLayout);
	std::array<VkDescriptorSet, MaxFramesInFlight> descriptorSets{};

	VkDescriptorSetAllocateInfo AllocInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.pNext = nullptr,
		.descriptorPool = CompositeDescriptorPool,
		.descriptorSetCount = static_cast<uint32_t>(descriptorSets.size()),
		.pSetLayouts = layouts.data()
	};
	VkResult result = vkAllocateDescriptorSets(device, &AllocInfo, descriptorSets.data());
	if (result != VK_SUCCESS) {
		showError("Failed to allocate final composite descriptor sets: " + std::to_string(result));
		return false;
	}
	for (uint16_t i = 0; i < MaxFramesInFlight; i++) {
		frameResources[i].finalCompositeDescriptorSet = descriptorSets[i];
	}
	for (uint32_t i = 0; i < MaxFramesInFlight; i++)
	{
		FrameResources& res = frameResources[i];

		std::array<VkDescriptorImageInfo, 2> imageInfos{
			{
				{
					.sampler = hdrSampler,
					.imageView = res.hdrImageView,
					.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
				},
				{
					.sampler = hdrSampler,
					.imageView = res.blurImageViewB,
					.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
				}
			}
		};

		std::array<VkWriteDescriptorSet, 2> descriptorWrites{};

		descriptorWrites[0] = {
			.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
			.dstSet = res.finalCompositeDescriptorSet,
			.dstBinding = 0,
			.dstArrayElement = 0,
			.descriptorCount = 1,
			.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
			.pImageInfo = &imageInfos[0]
		};

		descriptorWrites[1] = {
			.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
			.dstSet = res.finalCompositeDescriptorSet,
			.dstBinding = 1,
			.dstArrayElement = 0,
			.descriptorCount = 1,
			.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
			.pImageInfo = &imageInfos[1]
		};

		vkUpdateDescriptorSets(
			device,
			static_cast<uint32_t>(descriptorWrites.size()),
			descriptorWrites.data(),
			0,
			nullptr
		);
	};
	return true;
}

bool Application::createFinalCompositePipeline() {
	std::array<VkPipelineShaderStageCreateInfo, 2> ShaderStages{
		{
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.pNext = nullptr,
				.flags = 0,
				.stage = VK_SHADER_STAGE_VERTEX_BIT,
				.module = compositeVertShader,
				.pName = "main",
				.pSpecializationInfo = nullptr
			},
			{
				.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
				.pNext = nullptr,
				.flags = 0,
				.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
				.module = finalCompositeFragShader,
				.pName = "main",
				.pSpecializationInfo = nullptr
			}
		}
	};

	VkPipelineVertexInputStateCreateInfo vertInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.vertexBindingDescriptionCount = 0,
		.pVertexBindingDescriptions = nullptr,
		.vertexAttributeDescriptionCount = 0,
		.pVertexAttributeDescriptions = nullptr
	};

	VkPipelineInputAssemblyStateCreateInfo InputAssemblyInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
	};

	VkPipelineViewportStateCreateInfo viewport{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.viewportCount = 1,
		.pViewports = nullptr,
		.scissorCount = 1,
		.pScissors = nullptr
	};

	VkPipelineRasterizationStateCreateInfo RasterInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.pNext = nullptr,
		.flags = 0,
		.depthClampEnable = false,
		.rasterizerDiscardEnable = false,
		.polygonMode = VK_POLYGON_MODE_FILL,
		.cullMode = VK_CULL_MODE_NONE,
		.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
		.depthBiasEnable = VK_FALSE,
		.lineWidth = 1.0f
	};

	VkPipelineMultisampleStateCreateInfo MultiSampleInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
		.sampleShadingEnable = VK_FALSE
	};

	VkPipelineColorBlendAttachmentState colorBlendAttachment{
	   .blendEnable = VK_FALSE,
	   .colorWriteMask =
		   VK_COLOR_COMPONENT_R_BIT |
		   VK_COLOR_COMPONENT_G_BIT |
		   VK_COLOR_COMPONENT_B_BIT |
		   VK_COLOR_COMPONENT_A_BIT
	};

	VkPipelineColorBlendStateCreateInfo colorBlendInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
		.logicOpEnable = VK_FALSE,
		.attachmentCount = 1,
		.pAttachments = &colorBlendAttachment
	};

	std::array<VkDynamicState, 2> dynamicStates{
		   VK_DYNAMIC_STATE_VIEWPORT,
		   VK_DYNAMIC_STATE_SCISSOR
	};

	VkPipelineDynamicStateCreateInfo dynamicStateInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
		.pDynamicStates = dynamicStates.data()
	};

	VkPipelineRenderingCreateInfo renderingInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
		.colorAttachmentCount = 1,
		.pColorAttachmentFormats = &swapchainFormat,
		.depthAttachmentFormat = VK_FORMAT_UNDEFINED,
		.stencilAttachmentFormat = VK_FORMAT_UNDEFINED
	};


	VkGraphicsPipelineCreateInfo CreateInfo{
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.pNext = &renderingInfo,
		.flags = 0,
		.stageCount = 2,
		.pStages = ShaderStages.data(),
		.pVertexInputState = &vertInfo,
		.pInputAssemblyState = &InputAssemblyInfo,
		.pTessellationState = nullptr,
		.pViewportState = &viewport,
		.pRasterizationState = &RasterInfo,
		.pMultisampleState = &MultiSampleInfo,
		.pDepthStencilState = nullptr,
		.pColorBlendState = &colorBlendInfo,
		.pDynamicState = &dynamicStateInfo,
		.layout = finalCompositePipelineLayout,
		.renderPass = VK_NULL_HANDLE,
		.subpass = 0,
		.basePipelineHandle = VK_NULL_HANDLE,
		.basePipelineIndex = -1
	};
	VkResult result = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &CreateInfo, nullptr, &finalCompositePipeline);
		if (result != VK_SUCCESS) {
			showError("Failed to create final composite pipeline: " + std::to_string(result));
			return false;
		}

	return true;
}

