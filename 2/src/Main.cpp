/*
* Copyright (c) 2023 Vienna University of Technology, Institute of Visual Computing & Human-Centered Technology.
* This file is part of the GCG Lab Framework and must not be redistributed.
*
* Original version created by Lukas Gersthofer and Bernhard Steiner.
* Original Vulkan edition created by Johannes Unterguggenberger.
* Provided edition created by Annalena Ulschmid and Joao L. Cardoso.
*/

#include "VulkanLaunchpad.h"
#include <vulkan/vulkan.h>
#include "Utils.h"
#include "Teapot.h"

#include <vector>
#include <limits>

/* ------------------------------------------------ */
// Constants
/* ------------------------------------------------ */

constexpr glm::vec3 CAMERA_POSITION = glm::vec3{0.0f, 0.0f, 5.0f};
constexpr float FOV = 60.0f;
constexpr float NEAR_PLANE_DISTANCE = 0.1f;
constexpr float FAR_PLANE_DISTANCE = 100.0f;

constexpr glm::vec3 TEAPOT1_POSITION = glm::vec3(-1.0f, -1.0f, 0.0f);
constexpr glm::vec3 TEAPOT1_ROT_AXIS = glm::vec3(0.0f, 1.0f, 0.0f);
constexpr float TEAPOT1_ROT_DEGREES = 180.0f;
constexpr float TEAPOT1_R = 0.49f;
constexpr float TEAPOT1_G = 0.06f;
constexpr float TEAPOT1_B = 0.22f;

constexpr glm::vec3 TEAPOT2_POSITION = glm::vec3(1.5f, 1.0f, 0.0f);
constexpr float TEAPOT2_SCALE_Y = 2.0f;
constexpr float TEAPOT2_R = 0.0f;
constexpr float TEAPOT2_G = 0.13f;
constexpr float TEAPOT2_B = 0.31f;

constexpr float ORBIT_SPEED = 5.0f;
constexpr float ORBIT_STEP = 0.05f;
constexpr float PITCH_LIMIT = 1.5f;

/* ------------------------------------------------ */
// Data Structures
/* ------------------------------------------------ */
struct UniformBuffer {
	glm::vec4 color; // Color value, stored as four floats, to properly align to 16 byte boundaries.
	glm::mat4 modelViewProjMatrix; //  Storage for a matrix consisting of 16 float values.
};

struct OrbitInput {
	bool left = false;
	bool right = false;
	bool up = false;
	bool down = false;
};

/* ------------------------------------------------ */
// Main
/* ------------------------------------------------ */

OrbitInput input;

int main(int argc, char** argv) {
	glfwSetErrorCallback([](int error, const char* description) {
		std::cout << "GLFW error " << error << ": " << description << std::endl;
	});

	// Initialize GLFW:
	if (!glfwInit()) {
		VKL_EXIT_WITH_ERROR("Failed to init GLFW");
	}

	constexpr int window_width  = 800;
	constexpr int window_height = 800;
	constexpr bool fullscreen = false;
	constexpr const char* window_title = "Transformations and Shaders";

	GLFWmonitor* monitor = nullptr;
	if (fullscreen) {
		monitor = glfwGetPrimaryMonitor();
	}

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

	GLFWwindow* window = glfwCreateWindow(window_width, window_height, window_title, monitor, nullptr);
	if (!window) {
		VKL_EXIT_WITH_ERROR("No GLFW window created.");
	}

	// Create a Vulkan instance:
	VkInstance vk_instance = VK_NULL_HANDLE;
	VkApplicationInfo application_info = {}; // Zero-initialize every member
	application_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	application_info.pEngineName = "Vulkan Launchpad";
	application_info.engineVersion = VK_MAKE_API_VERSION(0, 2025, 1, 0);
	application_info.pApplicationName = "An Introduction to Vulkan";
	application_info.applicationVersion = VK_MAKE_API_VERSION(0, 2025, 1, 1);
	application_info.apiVersion = VK_API_VERSION_1_1;

	// We'll require some extensions (e.g., for presenting something on a window surface, and more):
	std::vector<const char*> required_extensions = getRequiredInstanceExtensions();
#ifdef __APPLE__
	required_extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
#endif

	// Layers enable additional functionality. We'd like to enable the standard validation layer, 
	// so that we get meaningful and descriptive error messages whenever we messed up something:
	if (!isInstanceLayerSupported("VK_LAYER_KHRONOS_validation")) {
		VKL_EXIT_WITH_ERROR("Validation layer \"VK_LAYER_KHRONOS_validation\" is not supported.");
	}

	std::vector<const char*> enabled_layers{ "VK_LAYER_KHRONOS_validation" };

	// Tie everything from above together in an instance of VkInstanceCreateInfo:
	VkInstanceCreateInfo instance_create_info = {}; // Zero-initialize every member
	instance_create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO; // Set this struct instance's type
	instance_create_info.pApplicationInfo = &application_info;
	instance_create_info.enabledExtensionCount = static_cast<uint32_t>(required_extensions.size());
	instance_create_info.ppEnabledExtensionNames = required_extensions.data();
	instance_create_info.enabledLayerCount = static_cast<uint32_t>(enabled_layers.size());
	instance_create_info.ppEnabledLayerNames = enabled_layers.data();
#ifdef __APPLE__
	instance_create_info.flags = VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
#endif

	vkCreateInstance(&instance_create_info, nullptr, &vk_instance);
	if (!vk_instance) {
		VKL_EXIT_WITH_ERROR("No VkInstance created or handle not assigned.");
	}
	
	// Create a Vulkan window surface:
	VkSurfaceKHR vk_surface = VK_NULL_HANDLE;
	glfwCreateWindowSurface(vk_instance, window, nullptr, &vk_surface);
	if (!vk_surface) {
		VKL_EXIT_WITH_ERROR("No VkSurfaceKHR created or handle not assigned.");
	}

	// Pick a physical device:
	VkPhysicalDevice vk_physical_device = VK_NULL_HANDLE;

	uint32_t num_physical_devices;
	vkEnumeratePhysicalDevices(vk_instance, &num_physical_devices, nullptr);
	if (num_physical_devices == 0) {
		VKL_EXIT_WITH_ERROR("Vulkan does not recognize any physical devices.");
	}
	
	std::vector<VkPhysicalDevice> physical_devices(num_physical_devices);
	vkEnumeratePhysicalDevices(vk_instance, &num_physical_devices, physical_devices.data());	
	
	vk_physical_device = physical_devices[selectPhysicalDeviceIndex(physical_devices, vk_surface)];
	if (!vk_physical_device) {
		VKL_EXIT_WITH_ERROR("No VkPhysicalDevice selected or handle not assigned.");
	}

	// Select a queue family:
	uint32_t selected_queue_family_index = selectQueueFamilyIndex(vk_physical_device, vk_surface);
	uint32_t queue_family_count = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(vk_physical_device, &queue_family_count, nullptr);

	if (selected_queue_family_index >= queue_family_count) {
		VKL_EXIT_WITH_ERROR("Invalid queue family index selected.");
	}

	// Create a logical device and get queue:
	constexpr float queue_priority = 1.0f;
	std::vector<const char*> device_extensions{ VK_KHR_SWAPCHAIN_EXTENSION_NAME };
#ifdef __APPLE__
	device_extensions.push_back("VK_KHR_portability_subset");
#endif

	VkDeviceQueueCreateInfo queue_create_info = {};
	queue_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
	queue_create_info.queueFamilyIndex = selected_queue_family_index;
	queue_create_info.queueCount = 1;
	queue_create_info.pQueuePriorities = &queue_priority;

	VkDeviceCreateInfo device_create_info = {};
	device_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	device_create_info.queueCreateInfoCount = 1;
	device_create_info.pQueueCreateInfos = &queue_create_info;
	device_create_info.enabledExtensionCount = static_cast<uint32_t>(device_extensions.size());
	device_create_info.ppEnabledExtensionNames = device_extensions.data();

	VkDevice vk_device = VK_NULL_HANDLE;
	vkCreateDevice(vk_physical_device, &device_create_info, nullptr, &vk_device);
	if (!vk_device) {
		VKL_EXIT_WITH_ERROR("No VkDevice created or handle not assigned.");
	}

	VkQueue  vk_queue  = VK_NULL_HANDLE;
	vkGetDeviceQueue(vk_device, selected_queue_family_index, 0, &vk_queue);
	if (!vk_queue) {
		VKL_EXIT_WITH_ERROR("No VkQueue selected or handle not assigned.");
	}

	// Create swap chain:
	VkSurfaceCapabilitiesKHR surface_capabilities = getPhysicalDeviceSurfaceCapabilities(vk_physical_device, vk_surface);
	VkSwapchainCreateInfoKHR swapchain_create_info = {};
	swapchain_create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	swapchain_create_info.surface = vk_surface;
	swapchain_create_info.minImageCount = surface_capabilities.minImageCount;
	swapchain_create_info.imageArrayLayers = 1u;
	swapchain_create_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	swapchain_create_info.preTransform = surface_capabilities.currentTransform;
	swapchain_create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	swapchain_create_info.clipped = VK_TRUE;
	swapchain_create_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
	swapchain_create_info.queueFamilyIndexCount = 1;
	swapchain_create_info.pQueueFamilyIndices = &selected_queue_family_index;
	swapchain_create_info.imageFormat     = getSurfaceImageFormat(vk_physical_device, vk_surface).format;
	swapchain_create_info.imageColorSpace = getSurfaceImageFormat(vk_physical_device, vk_surface).colorSpace;
	swapchain_create_info.imageExtent = VkExtent2D{ window_width, window_height };
	swapchain_create_info.presentMode = VK_PRESENT_MODE_FIFO_KHR;

	VkSwapchainKHR vk_swapchain = VK_NULL_HANDLE;
	vkCreateSwapchainKHR(vk_device, &swapchain_create_info, nullptr, &vk_swapchain);
	if (!vk_swapchain) {
		VKL_EXIT_WITH_ERROR("No VkSwapchainKHR created or handle not assigned.");
	}

	// Create a vector of VkImages with enough memory for all the swap chain's images:
	std::vector<VkImage> swap_chain_images(surface_capabilities.minImageCount);
	vkGetSwapchainImagesKHR(vk_device, vk_swapchain, &surface_capabilities.minImageCount, swap_chain_images.data());

	if (swap_chain_images.empty()) {
		VKL_EXIT_WITH_ERROR("Swap chain images not retrieved.");
	}

	/* --------------------------------------------- */
	// Task 2.7: Depth Test
	/* --------------------------------------------- */

	VkImage depth_buffer;
	VkClearValue depth_clear_value;

	// Initialize launchpad framework:
	VklSwapchainConfig swapchain_config = {};
	swapchain_config.imageExtent = swapchain_create_info.imageExtent;
	swapchain_config.swapchainHandle = vk_swapchain;
	
	for (VkImage vk_image : swap_chain_images) {
		VklSwapchainFramebufferComposition framebufferData;
		// Fill the data for the color attachment:
		framebufferData.colorAttachmentImageDetails.imageHandle = vk_image;
		framebufferData.colorAttachmentImageDetails.imageFormat = swapchain_create_info.imageFormat;
		framebufferData.colorAttachmentImageDetails.imageUsage  = swapchain_create_info.imageUsage;
		framebufferData.colorAttachmentImageDetails.clearValue.color = { 0.39f, 0.58f, 0.93f, 1.0f };

		// TODO! Fill the data for the depth attachment:
		framebufferData.depthAttachmentImageDetails.imageHandle = VK_NULL_HANDLE;

		// Add it to the vector:
		swapchain_config.swapchainImages.push_back(framebufferData);
	}
	
	if (!vklInitFramework(vk_instance, vk_surface, vk_physical_device, vk_device, vk_queue, swapchain_config)) {
		VKL_EXIT_WITH_ERROR("Failed to init Vulkan Launchpad");
	}

	/* --------------------------------------------- */
	// Task 2.1: Create a Custom Graphics Pipeline
	/* --------------------------------------------- */

	std::vector<VkDescriptorSetLayoutBinding> descriptorLayout;
	VkPipeline basic_pipeline = VK_NULL_HANDLE;

	if (!basic_pipeline) {
		VKL_EXIT_WITH_ERROR("Start by creating a graphics pipeline.");
	}

	/* --------------------------------------------- */
	// Task 2.2: Create two Uniform Buffers
	/* --------------------------------------------- */

	VkBuffer uniform_buffer1;
	VkBuffer uniform_buffer2;
	UniformBuffer uniform_data1;
	UniformBuffer uniform_data2;

	/* --------------------------------------------- */
	// Task 2.3: Allocate and Write Descriptors
	/* --------------------------------------------- */

	std::vector<VkDescriptorPoolSize> pool_sizes;

	VkDescriptorPoolCreateInfo descriptor_pool_create_info = {};
	VkDescriptorPool vk_descriptor_pool;

	VkResult result = vkCreateDescriptorPool(vk_device, &descriptor_pool_create_info, nullptr, &vk_descriptor_pool);
	VKL_CHECK_VULKAN_RESULT(result);

	VkDescriptorSetLayoutCreateInfo descriptor_set_layout_create_info = {};
	VkDescriptorSetLayout vk_descriptor_set_layout;
	
	result = vkCreateDescriptorSetLayout(vk_device, &descriptor_set_layout_create_info, nullptr, &vk_descriptor_set_layout);
	VKL_CHECK_VULKAN_RESULT(result);

	VkDescriptorSet vk_descriptor_set1;
	VkDescriptorSet vk_descriptor_set2;

	/* --------------------------------------------- */
	// Task 2.4: Create View and Projection Matrix
	/* --------------------------------------------- */

	glm::mat4 view_matrix;
	glm::mat4 projection_matrix;
	glm::mat4 view_projection_matrix;

	/* --------------------------------------------- */
	// Task 2.5: Create Transforms
	/* --------------------------------------------- */

	glm::mat4 model_matrix_teapot1;
	glm::mat4 model_matrix_teapot2;

	/* --------------------------------------------- */
	// Task 2.6: Orbit Camera
	/* --------------------------------------------- */

	vklEnablePipelineHotReloading(window, GLFW_KEY_F5);
	glfwSetKeyCallback(window, [](GLFWwindow* glfw_window, int key, int scancode, int action, int mods) {
		if (key == GLFW_KEY_ESCAPE && action != GLFW_RELEASE)
			glfwSetWindowShouldClose(glfw_window, true);
	});

	// Render loop:
	createTeapotGeometryAndBuffers();

	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();
		vklWaitForNextSwapchainImage();

		vklStartRecordingCommands();
		drawTeapot(basic_pipeline);
		vklEndRecordingCommands();

		vklPresentCurrentSwapchainImage();
	}
	vkDeviceWaitIdle(vk_device);

	// Cleanup:
	vklDestroyGraphicsPipeline(basic_pipeline);
	destroyTeapotBuffers();
	vklDestroyFramework();
	vkDestroySwapchainKHR(vk_device, vk_swapchain, nullptr);
	vkDestroyDevice(vk_device, nullptr);
	vkDestroySurfaceKHR(vk_instance, vk_surface, nullptr);
	vkDestroyInstance(vk_instance, nullptr);
	glfwDestroyWindow(window);
	glfwTerminate();

	return EXIT_SUCCESS;
}