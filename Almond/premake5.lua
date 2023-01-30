project "Almond"
	kind "StaticLib"
	language "C++"
	cppdialect "C++20"
	staticruntime "off"

	targetdir ("%{wks.location}/bin/" .. outputdir .. "/%{prj.name}")
	objdir ("%{wks.location}/intermediate/" .. outputdir .. "/%{prj.name}")

	pchheader "alpch.h"
	pchsource "source/alpch.cpp"

	files
	{
		"source/**.h",
		"source/**.c",
		"source/**.hpp",
		"source/**.cpp",

		"vendor/FastNoise/**.cpp",

		"vendor/yaml-cpp/src/**.cpp",
		"vendor/yaml-cpp/src/**.h",
		"vendor/yaml-cpp/include/**.h",

		"vendor/VulkanMemoryAllocator/**.h",
		"vendor/VulkanMemoryAllocator/**.cpp",
	}

	defines
	{
		"PX_PHYSX_STATIC_LIB",
		"GLM_FORCE_DEPTH_ZERO_TO_ONE"
	}

	includedirs
	{
		"source",
		"vendor",

		"vendor/spdlog/include",
		"%{IncludeDir.Assimp}",
		"%{IncludeDir.stb_image}",
		"%{IncludeDir.Vulkan}",
		"%{IncludeDir.VulkanSDK_LocalInclude}",
		"%{IncludeDir.glm}",
		"%{IncludeDir.entt}",
		"%{IncludeDir.ImGui}",
		"%{IncludeDir.ImGuiNodeEditor}",
		"%{IncludeDir.FastNoise}",
		"%{IncludeDir.PhysX}",
		"%{IncludeDir.PhysX}/PhysX",
		"%{IncludeDir.msdf_atlas_gen}",
		"%{IncludeDir.msdfgen}",
		"%{IncludeDir.VulkanSDK}",
				
		"%{IncludeDir.miniaudio}",
		"%{IncludeDir.farbot}",
		"%{IncludeDir.choc}",

		"%{IncludeDir.GLFW}",
		"%{IncludeDir.yaml_cpp}",
	}

	links
	{
		"GLFW",
		"ImGui",
		"Optick",
		"msdf-atlas-gen",

		"%{Library.Vulkan}",
		"%{Library.VulkanUtils}",

		"%{Library.PhysX}",
		"%{Library.PhysXCharacterKinematic}",
		"%{Library.PhysXCommon}",
		"%{Library.PhysXCooking}",
		"%{Library.PhysXExtensions}",
		"%{Library.PhysXFoundation}",
		"%{Library.PhysXPvd}",
	}

	filter "files:vendor/FastNoise/**.cpp or files:vendor/yaml-cpp/src/**.cpp"
	flags { "NoPCH" }

	filter "system:windows"
		systemversion "latest"

		defines
		{
			"AL_PLATFORM_WINDOWS",
			"AL_BUILD_DLL"
		}

	filter "configurations:Debug"
		symbols "on"

		includedirs
		{
			"%{IncludeDir.Optick}",
			"%{IncludeDir.NvidiaAftermath}",
			"%{IncludeDir.shaderc_util}",
			"%{IncludeDir.shaderc_glslc}"
		}

		links
		{
			"%{Library.NvidiaAftermath}",
			"%{Library.dxc}",

			"%{Library.ShaderC_Debug}",
			"%{Library.ShaderC_Utils_Debug}",
			"%{Library.SPIRV_Cross_Debug}",
			"%{Library.SPIRV_Cross_GLSL_Debug}",
			"%{Library.SPIRV_Tools_Debug}",
		}

		defines 
		{
			"AL_DEBUG",
			"AL_TRACK_MEMORY"
		}

	filter "configurations:Release"
		optimize "on"

		includedirs
		{
			"%{IncludeDir.Optick}",
			"%{IncludeDir.NvidiaAftermath}",
			"%{IncludeDir.shaderc_util}",
			"%{IncludeDir.shaderc_glslc}"
		}

		defines
		{
			"AL_RELEASE",
			"AL_TRACK_MEMORY",
			"NDEBUG" -- PhysX Requires This
		}

		links
		{
			"%{Library.NvidiaAftermath}",
			"%{Library.dxc}",

			"%{Library.ShaderC_Release}",
			"%{Library.ShaderC_Utils_Release}",
			"%{Library.SPIRV_Cross_Release}",
			"%{Library.SPIRV_Cross_GLSL_Release}",
		}

	filter "configurations:Dist"
		optimize "On"
		symbols "Off"

		defines
		{
			"AL_DIST",
			"NDEBUG" -- PhysX Requires This
		}

		removefiles
		{
			"source/Almond/Platform/Vulkan/ShaderCompiler/**.cpp",
			"source/Almond/Platform/Vulkan/Debug/**.cpp"
		}
