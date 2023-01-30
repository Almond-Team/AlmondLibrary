-- Almond Dependencies

VULKAN_SDK = os.getenv("VULKAN_SDK")

IncludeDir = {}
IncludeDir["Assimp"] = "%{wks.location}/Almond/vendor/Assimp/include"
IncludeDir["stb_image"] = "%{wks.location}/Almond/vendor/stb_image"
IncludeDir["yaml_cpp"] = "%{wks.location}/Almond/vendor/yaml-cpp/include"
IncludeDir["GLFW"] = "%{wks.location}/Almond/vendor/GLFW/include"
IncludeDir["Glad"] = "%{wks.location}/Almond/vendor/Glad/include"
IncludeDir["ImGui"] = "%{wks.location}/Almond/vendor/imgui"
IncludeDir["ImGuiNodeEditor"] = "%{wks.location}/Almond/vendor/imgui-node-editor"
IncludeDir["glm"] = "%{wks.location}/Almond/vendor/glm"
IncludeDir["entt"] = "%{wks.location}/Almond/vendor/entt/include"
IncludeDir["FastNoise"] = "%{wks.location}/Almond/vendor/FastNoise"
IncludeDir["PhysX"] = "%{wks.location}/Almond/vendor/PhysX/include"
IncludeDir["shaderc_util"] = "%{wks.location}/Almond/vendor/shaderc/libshaderc_util/include"
IncludeDir["shaderc_glslc"] = "%{wks.location}/Almond/vendor/shaderc/glslc"
IncludeDir["SPIRV_Cross"] = "%{wks.location}/Almond/vendor/SPIRV-Cross"
IncludeDir["VulkanSDK"] = "%{VULKAN_SDK}/Include"
IncludeDir["VulkanSDK_LocalInclude"] = "%{wks.location}/Almond/vendor/VulkanSDK/Include"
IncludeDir["NvidiaAftermath"] = "%{wks.location}/Almond/vendor/NvidiaAftermath/include"
IncludeDir["miniaudio"] = "%{wks.location}/Almond/vendor/miniaudio/include"
IncludeDir["farbot"] = "%{wks.location}/Almond/vendor/farbot/include"
IncludeDir["Optick"] = "%{wks.location}/Almond/vendor/Optick/src"
IncludeDir["msdf_atlas_gen"] = "%{wks.location}/Almond/vendor/msdf-atlas-gen/msdf-atlas-gen"
IncludeDir["msdfgen"] = "%{wks.location}/Almond/vendor/msdf-atlas-gen/msdfgen"
IncludeDir["choc"] = "%{wks.location}/Almond/vendor/choc"

LibraryDir = {}
LibraryDir["PhysX"] = "%{wks.location}/Almond/vendor/PhysX/lib/%{cfg.buildcfg}"
LibraryDir["VulkanSDK"] = "%{VULKAN_SDK}/Lib"
LibraryDir["NvidiaAftermath"] = "%{wks.location}/Almond/vendor/NvidiaAftermath/lib/x64"

Library = {}
Library["Assimp_Debug"] = "%{wks.location}/Almond/vendor/assimp/bin/Debug/assimp-vc143-mtd.lib"
Library["Assimp_Release"] = "%{wks.location}/Almond/vendor/assimp/bin/Release/assimp-vc143-mt.lib"

Library["PhysX"] = "%{LibraryDir.PhysX}/PhysX_static_64.lib"
Library["PhysXCharacterKinematic"] = "%{LibraryDir.PhysX}/PhysXCharacterKinematic_static_64.lib"
Library["PhysXCommon"] = "%{LibraryDir.PhysX}/PhysXCommon_static_64.lib"
Library["PhysXCooking"] = "%{LibraryDir.PhysX}/PhysXCooking_static_64.lib"
Library["PhysXExtensions"] = "%{LibraryDir.PhysX}/PhysXExtensions_static_64.lib"
Library["PhysXFoundation"] = "%{LibraryDir.PhysX}/PhysXFoundation_static_64.lib"
Library["PhysXPvd"] = "%{LibraryDir.PhysX}/PhysXPvdSDK_static_64.lib"
Library["Vulkan"] = "%{LibraryDir.VulkanSDK}/vulkan-1.lib"
Library["VulkanUtils"] = "%{LibraryDir.VulkanSDK}/VkLayer_utils.lib"
Library["NvidiaAftermath"] = "%{LibraryDir.NvidiaAftermath}/GFSDK_Aftermath_Lib.x64.lib"
Library["dxc"] = "%{LibraryDir.VulkanSDK}/dxcompiler.lib"

Library["ShaderC_Debug"] = "%{LibraryDir.VulkanSDK}/shaderc_sharedd.lib"
Library["ShaderC_Utils_Debug"] = "%{LibraryDir.VulkanSDK}/shaderc_utild.lib"
Library["SPIRV_Cross_Debug"] = "%{LibraryDir.VulkanSDK}/spirv-cross-cored.lib"
Library["SPIRV_Cross_GLSL_Debug"] = "%{LibraryDir.VulkanSDK}/spirv-cross-glsld.lib"
Library["SPIRV_Tools_Debug"] = "%{LibraryDir.VulkanSDK}/SPIRV-Toolsd.lib"

Library["ShaderC_Release"] = "%{LibraryDir.VulkanSDK}/shaderc_shared.lib"
Library["ShaderC_Utils_Release"] = "%{LibraryDir.VulkanSDK}/shaderc_util.lib"
Library["SPIRV_Cross_Release"] = "%{LibraryDir.VulkanSDK}/spirv-cross-core.lib"
Library["SPIRV_Cross_GLSL_Release"] = "%{LibraryDir.VulkanSDK}/spirv-cross-glsl.lib"

-- Temporarily use our own SPIRV-Cross binaries
-- Vulkan SDK 1.3.204.1 (currently latest) shipped with a critical bug for us (see https://github.com/KhronosGroup/SPIRV-Cross/issues/1879)
Library["SPIRV_Cross_Debug"] = "%{wks.location}/Almond/vendor/SPIRV-Cross/lib/spirv-cross-cored.lib"
Library["SPIRV_Cross_Release"] = "%{wks.location}/Almond/vendor/SPIRV-Cross/lib/spirv-cross-core.lib"
Library["SPIRV_Cross_GLSL_Debug"] = "%{wks.location}/Almond/vendor/SPIRV-Cross/lib/spirv-cross-glsld.lib"
Library["SPIRV_Cross_GLSL_Release"] = "%{wks.location}/Almond/vendor/SPIRV-Cross/lib/spirv-cross-glsl.lib"

Binaries = {}
Binaries["Assimp_Debug"] = "%{wks.location}/Almond/vendor/assimp/bin/Debug/assimp-vc143-mtd.dll"
Binaries["Assimp_Release"] = "%{wks.location}/Almond/vendor/assimp/bin/Release/assimp-vc143-mt.dll"
