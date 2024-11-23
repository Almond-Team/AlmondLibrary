project "Almond"
	kind "StaticLib"

	debuggertype "Mixed"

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

		"Platform/" .. firstToUpper(os.target()) .. "/**.hpp",
		"Platform/" .. firstToUpper(os.target()) .. "/**.cpp",

		"vendor/FastNoise/**.cpp",

		"vendor/yaml-cpp/src/**.cpp",
		"vendor/yaml-cpp/src/**.h",
		"vendor/yaml-cpp/include/**.h",

		"vendor/VulkanMemoryAllocator/**.h",
		"vendor/VulkanMemoryAllocator/**.cpp",

		"vendor/imgui/misc/cpp/imgui_stdlib.cpp",
		"vendor/imgui/misc/cpp/imgui_stdlib.h",
	}

	includedirs
	{
		"source/",
		"vendor/",
	}

	IncludeDependencies()

	defines { 
	    "GLM_FORCE_DEPTH_ZERO_TO_ONE",
		"IMGUI_DEFINE_MATH_OPERATORS",
        "_HAS_CXX17",
        "_HAS_CXX20",
        "_HAS_CXX23",
    }

	filter "files:vendor/FastNoise/**.cpp or files:vendor/yaml-cpp/src/**.cpp or files:vendor/imgui/misc/cpp/imgui_stdlib.cpp or files:src/Almond/Tiering/TieringSerializer.cpp or files:src/Almond/Core/ApplicationSettings.cpp"
		flags { "NoPCH" }

	filter "system:windows"
		systemversion "latest"
		defines { "AL_PLATFORM_WINDOWS", }
	
	filter "system:linux"
		defines { "AL_PLATFORM_LINUX", "__EMULATE_UUID", "BACKWARD_HAS_DW", "BACKWARD_HAS_LIBUNWIND" }
		links { "dw", "dl", "unwind", "pthread" }

	filter "configurations:Debug or configurations:Debug-AS"
		symbols "On"
		defines { "AL_DEBUG", "_DEBUG", "ACL_ON_ASSERT_ABORT", }

	filter { "system:windows", "configurations:Debug-AS" }
		sanitize { "Address" }
		editandcontinue "Off"
		flags { "NoRuntimeChecks", "NoIncrementalLink" }
	
	filter "configurations:Release"
		optimize "On"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
		defines { "AL_RELEASE", "NDEBUG", }

	filter { "configurations:Debug or configurations:Debug-AS or configurations:Release" }
		defines 
		{
			"AL_TRACK_MEMORY",
		
			"JPH_DEBUG_RENDERER",
			"JPH_FLOATING_POINT_EXCEPTIONS_ENABLED",
			"JPH_EXTERNAL_PROFILE"
		}
	
	filter "configurations:Dist"
		optimize "On"
		symbols "Off"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
		defines { "AL_DIST" }
	
		removefiles 
		{
			"source/Platform/Vulkan/ShaderCompiler/**.cpp",
			"source/Platform/Vulkan/Debug/**.cpp",
		
			"source/Almond/Asset/AssimpAnimationImporter.cpp",
			"source/Almond/Asset/AssimpMeshImporter.cpp",
		}
