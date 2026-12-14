#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static PFN_vkGetInstanceProcAddr gipa;
#define LOAD_I(name) PFN_##name name = (PFN_##name)gipa(inst, #name)
#define PRINT_FEATURE(s, f) printf("%-48s %s\n", #f, (s)->f ? "YES" : "NO")
#define EXT(name) has_ext(exts, ne, name)

static int has_ext(const VkExtensionProperties *e, uint32_t n, const char *name) {
  for (uint32_t i = 0; i < n; i++) if (!strcmp(e[i].extensionName, name)) return 1;
  return 0;
}

int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "./libvulkan_panfrost.so";
  void *lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
  if (!lib) { fprintf(stderr, "dlopen %s: %s\n", path, dlerror()); return 2; }
  gipa = (PFN_vkGetInstanceProcAddr)dlsym(lib, "vk_icdGetInstanceProcAddr");
  if (!gipa) { fprintf(stderr, "missing vk_icdGetInstanceProcAddr\n"); return 2; }

  PFN_vkCreateInstance createInstance = (PFN_vkCreateInstance)gipa(VK_NULL_HANDLE, "vkCreateInstance");
  if (!createInstance) { fprintf(stderr, "missing vkCreateInstance\n"); return 2; }
  VkApplicationInfo app = { .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
    .pApplicationName = "PanVK DXVK requirements probe", .apiVersion = VK_API_VERSION_1_3 };
  VkInstanceCreateInfo ici = { .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app };
  VkInstance inst = VK_NULL_HANDLE;
  VkResult vr = createInstance(&ici, NULL, &inst);
  printf("vkCreateInstance: %d\n", vr);
  if (vr != VK_SUCCESS) return 3;

  LOAD_I(vkEnumeratePhysicalDevices);
  LOAD_I(vkGetPhysicalDeviceProperties2);
  LOAD_I(vkGetPhysicalDeviceFeatures2);
  LOAD_I(vkEnumerateDeviceExtensionProperties);
  LOAD_I(vkGetPhysicalDeviceFormatProperties);
  uint32_t count = 0;
  vr = vkEnumeratePhysicalDevices(inst, &count, NULL);
  if (vr != VK_SUCCESS || !count) { printf("No Vulkan physical device (%d)\n", vr); return 4; }
  VkPhysicalDevice *devices = calloc(count, sizeof(*devices));
  vkEnumeratePhysicalDevices(inst, &count, devices);
  VkPhysicalDevice pd = devices[0];

  VkPhysicalDeviceVulkan13Properties p13 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES };
  VkPhysicalDeviceVulkan12Properties p12 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES, .pNext = &p13 };
  VkPhysicalDeviceVulkan11Properties p11 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_PROPERTIES, .pNext = &p12 };
  VkPhysicalDeviceDriverProperties driver = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES, .pNext = &p11 };
  VkPhysicalDeviceProperties2 props = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, .pNext = &driver };
  vkGetPhysicalDeviceProperties2(pd, &props);
  VkPhysicalDeviceProperties *p = &props.properties;
  printf("\nDEVICE\n%s\nAPI %u.%u.%u  driver %s / %s\n",
    p->deviceName, VK_VERSION_MAJOR(p->apiVersion), VK_VERSION_MINOR(p->apiVersion),
    VK_VERSION_PATCH(p->apiVersion), driver.driverName, driver.driverInfo);
  printf("maxPushConstantsSize: %u (DXVK 3.x needs >= 256)\n", p->limits.maxPushConstantsSize);
  printf("maxMultiviewViewCount: %u (needs >= 6)\\n", p11.maxMultiviewViewCount);
  printf("maxMultiviewInstanceIndex: %u (needs >= 134217727)\\n", p11.maxMultiviewInstanceIndex);
  printf("maxTimelineSemaphoreValueDifference: %llu (needs >= 2147483647)\\n", (unsigned long long)p12.maxTimelineSemaphoreValueDifference);
  printf("maxBufferSize: %llu (needs >= 1073741824)\\n", (unsigned long long)p13.maxBufferSize);
  printf("maxInlineUniformBlockSize: %u (needs >= 256)\\n", p13.maxInlineUniformBlockSize);
  printf("maxPerStageDescriptorInlineUniformBlocks: %u (needs >= 4)\\n", p13.maxPerStageDescriptorInlineUniformBlocks);
  printf("maxPerStageDescriptorUpdateAfterBindInlineUniformBlocks: %u (needs >= 4)\\n", p13.maxPerStageDescriptorUpdateAfterBindInlineUniformBlocks);
  printf("maxDescriptorSetInlineUniformBlocks: %u (needs >= 4)\\n", p13.maxDescriptorSetInlineUniformBlocks);
  printf("maxDescriptorSetUpdateAfterBindInlineUniformBlocks: %u (needs >= 4)\\n", p13.maxDescriptorSetUpdateAfterBindInlineUniformBlocks);
  printf("maxInlineUniformTotalSize: %u (needs >= 4)\\n", p13.maxInlineUniformTotalSize);

  uint32_t ne = 0;
  vkEnumerateDeviceExtensionProperties(pd, NULL, &ne, NULL);
  VkExtensionProperties *exts = calloc(ne ? ne : 1, sizeof(*exts));
  vkEnumerateDeviceExtensionProperties(pd, NULL, &ne, exts);
  const char *required[] = {
    "VK_EXT_depth_clip_enable", "VK_KHR_maintenance5", "VK_KHR_maintenance6",
    "VK_KHR_load_store_op_none", "VK_EXT_robustness2"
  };
  printf("\nDXVK 3.x COMMON REQUIRED EXTENSIONS\n");
  for (unsigned i = 0; i < sizeof(required)/sizeof(required[0]); i++)
    printf("%-44s %s\n", required[i], EXT(required[i]) ? "PRESENT" : "MISSING");
  printf("%-44s %s (D3D11 baseline)\n", "VK_EXT_transform_feedback",
    EXT("VK_EXT_transform_feedback") ? "PRESENT" : "MISSING");

  VkPhysicalDeviceVulkan13Features f13 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
  VkPhysicalDeviceVulkan12Features f12 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, .pNext = &f13 };
  VkPhysicalDeviceVulkan11Features f11 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, .pNext = &f12 };
  VkPhysicalDeviceFeatures2 f2 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &f11 };
  VkPhysicalDeviceRobustness2FeaturesEXT rb = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT };
  VkPhysicalDeviceTransformFeedbackFeaturesEXT xfb = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT };
  VkPhysicalDeviceDepthClipEnableFeaturesEXT depth = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_ENABLE_FEATURES_EXT };
  VkPhysicalDeviceMaintenance5FeaturesKHR m5 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_5_FEATURES_KHR };
  VkPhysicalDeviceMaintenance6FeaturesKHR m6 = { .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_6_FEATURES_KHR };
  void **tail = &f13.pNext;
  if (EXT("VK_EXT_robustness2")) { *tail = &rb; tail = &rb.pNext; }
  if (EXT("VK_EXT_transform_feedback")) { *tail = &xfb; tail = &xfb.pNext; }
  if (EXT("VK_EXT_depth_clip_enable")) { *tail = &depth; tail = &depth.pNext; }
  if (EXT("VK_KHR_maintenance5")) { *tail = &m5; tail = &m5.pNext; }
  if (EXT("VK_KHR_maintenance6")) { *tail = &m6; tail = &m6.pNext; }
  vkGetPhysicalDeviceFeatures2(pd, &f2);

  printf("\nDXVK COMMON REQUIRED FEATURES\n");
  PRINT_FEATURE(&f2.features, fragmentStoresAndAtomics);
  PRINT_FEATURE(&f2.features, samplerAnisotropy);
  PRINT_FEATURE(&f2.features, shaderInt16);
  PRINT_FEATURE(&f2.features, shaderSampledImageArrayDynamicIndexing);
  PRINT_FEATURE(&f11, multiview);
  PRINT_FEATURE(&f11, storageBuffer16BitAccess);
  PRINT_FEATURE(&f11, shaderDrawParameters);
  PRINT_FEATURE(&f12, uniformBufferStandardLayout);
  PRINT_FEATURE(&f12, subgroupBroadcastDynamicId);
  PRINT_FEATURE(&f12, imagelessFramebuffer);
  PRINT_FEATURE(&f12, separateDepthStencilLayouts);
  PRINT_FEATURE(&f12, hostQueryReset);
  PRINT_FEATURE(&f12, timelineSemaphore);
  PRINT_FEATURE(&f12, shaderSubgroupExtendedTypes);
  PRINT_FEATURE(&f12, vulkanMemoryModel);
  PRINT_FEATURE(&f12, vulkanMemoryModelDeviceScope);
  PRINT_FEATURE(&f12, bufferDeviceAddress);
  PRINT_FEATURE(&f12, storageBuffer8BitAccess);
  PRINT_FEATURE(&f12, shaderInt8);
  PRINT_FEATURE(&f12, descriptorIndexing);
  PRINT_FEATURE(&f12, descriptorBindingSampledImageUpdateAfterBind);
  PRINT_FEATURE(&f12, descriptorBindingUpdateUnusedWhilePending);
  PRINT_FEATURE(&f12, descriptorBindingPartiallyBound);
  PRINT_FEATURE(&f12, runtimeDescriptorArray);
  PRINT_FEATURE(&f12, scalarBlockLayout);
  PRINT_FEATURE(&f13, robustImageAccess);
  PRINT_FEATURE(&f13, shaderTerminateInvocation);
  PRINT_FEATURE(&f13, shaderZeroInitializeWorkgroupMemory);
  PRINT_FEATURE(&f13, synchronization2);
  PRINT_FEATURE(&f13, shaderIntegerDotProduct);
  PRINT_FEATURE(&f13, maintenance4);
  PRINT_FEATURE(&f13, pipelineCreationCacheControl);
  PRINT_FEATURE(&f13, subgroupSizeControl);
  PRINT_FEATURE(&f13, computeFullSubgroups);
  PRINT_FEATURE(&f13, shaderDemoteToHelperInvocation);
  PRINT_FEATURE(&f13, inlineUniformBlock);
  PRINT_FEATURE(&f13, dynamicRendering);
  if (EXT("VK_EXT_robustness2")) {
    PRINT_FEATURE(&rb, robustBufferAccess2);
    PRINT_FEATURE(&rb, nullDescriptor);
    printf("robustImageAccess2 (diagnostic, not DXVK 3.x common-required): %s\n",
      rb.robustImageAccess2 ? "YES" : "NO");
  } else printf("VK_EXT_robustness2 feature structs: NOT QUERYABLE (extension absent)\n");
  printf("\nDXVK 2.4.1 BASELINE FEATURES\n");
  PRINT_FEATURE(&f2.features, imageCubeArray);
  PRINT_FEATURE(&f2.features, depthClamp);
  PRINT_FEATURE(&f2.features, depthBiasClamp);
  PRINT_FEATURE(&f2.features, fillModeNonSolid);
  PRINT_FEATURE(&f2.features, sampleRateShading);
  PRINT_FEATURE(&f2.features, shaderClipDistance);
  PRINT_FEATURE(&f2.features, shaderCullDistance);
  PRINT_FEATURE(&f2.features, occlusionQueryPrecise);
  PRINT_FEATURE(&f2.features, independentBlend);
  PRINT_FEATURE(&f2.features, fullDrawIndexUint32);
  PRINT_FEATURE(&f2.features, shaderImageGatherExtended);
  PRINT_FEATURE(&f12, samplerMirrorClampToEdge);
  printf("\nDXVK 2.7.1 DESCRIPTOR INDEXING GATES\n");
  PRINT_FEATURE(&f12, descriptorIndexing);
  PRINT_FEATURE(&f12, descriptorBindingSampledImageUpdateAfterBind);
  PRINT_FEATURE(&f12, descriptorBindingUpdateUnusedWhilePending);
  PRINT_FEATURE(&f12, descriptorBindingPartiallyBound);
  PRINT_FEATURE(&f12, runtimeDescriptorArray);
  if (EXT("VK_KHR_maintenance5")) PRINT_FEATURE(&m5, maintenance5);
  if (EXT("VK_KHR_maintenance6")) PRINT_FEATURE(&m6, maintenance6);
  if (EXT("VK_EXT_transform_feedback")) {
    printf("\nDXVK D3D11 BASELINE FEATURES\n");
    PRINT_FEATURE(&f2.features, geometryShader);
    PRINT_FEATURE(&f2.features, tessellationShader);
    PRINT_FEATURE(&f2.features, drawIndirectFirstInstance);
    PRINT_FEATURE(&f2.features, multiDrawIndirect);
    PRINT_FEATURE(&f2.features, textureCompressionBC);
    PRINT_FEATURE(&xfb, transformFeedback);
    PRINT_FEATURE(&xfb, geometryStreams);
  } else printf("VK_EXT_transform_feedback feature structs: NOT QUERYABLE (extension absent)\n");
  if (EXT("VK_EXT_depth_clip_enable")) PRINT_FEATURE(&depth, depthClipEnable);
  else printf("depthClipEnable: NOT QUERYABLE (extension absent)\n");

  printf("\nDXVK D3D9 / D3D11 BCN FORMAT SUPPORT\n");
  const VkFormat formats[] = { VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_FORMAT_BC1_RGBA_UNORM_BLOCK,
    VK_FORMAT_BC2_UNORM_BLOCK, VK_FORMAT_BC3_UNORM_BLOCK, VK_FORMAT_BC4_UNORM_BLOCK,
    VK_FORMAT_BC5_UNORM_BLOCK, VK_FORMAT_BC6H_UFLOAT_BLOCK, VK_FORMAT_BC7_UNORM_BLOCK };
  for (unsigned i = 0; i < sizeof(formats)/sizeof(formats[0]); i++) {
    VkFormatProperties fp; vkGetPhysicalDeviceFormatProperties(pd, formats[i], &fp);
    printf("VkFormat %-3u optimal features: 0x%08x sampled=%u\n", formats[i],
      fp.optimalTilingFeatures, !!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT));
  }
  printf("\nEND OF PROBE\n");
  free(exts); free(devices);
  return 0;
}
