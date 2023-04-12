project "Almond"
	kind "StaticLib"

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

	includedirs
	{
		"source",
		"vendor",

		--"vendor/spdlog/include",
		--"%{IncludeDir.Assimp}",
		--"%{IncludeDir.stb}",
		--"%{IncludeDir.yaml_cpp}",
		--"%{IncludeDir.GLFW}",
		--"%{IncludeDir.Vulkan}",
		--"%{IncludeDir.VulkanSDK_LocalInclude}",
		--"%{IncludeDir.glm}",
		--"%{IncludeDir.ImGui}",
		--"%{IncludeDir.ImGuiNodeEditor}",
		--"%{IncludeDir.entt}",
		--"%{IncludeDir.FastNoise}",
		--"%{IncludeDir.NFD_Extended}",
		--"%{IncludeDir.JoltPhysics}",
		--"%{IncludeDir.JoltPhysics}/Jolt",
		--"%{IncludeDir.msdf_atlas_gen}",
		--"%{IncludeDir.msdfgen}",
		--"%{IncludeDir.VulkanSDK}",
		--"%{IncludeDir.miniaudio}",
		--"%{IncludeDir.farbot}",
		--"%{IncludeDir.choc}",
		--"%{IncludeDir.magic_enum}",
	}

	IncludeDependencies()

	--links
	--{
	--	"GLFW",
	--	"ImGui",
	--	"Optick",
	--	"msdf-atlas-gen",
	--	"JoltPhysics",
	--	"NFD-Extended",
	--
	--	"%{Library.Vulkan}",
	--	"%{Library.VulkanUtils}",
	--
	--	-- "%{Library.PhysX}",
	--	-- "%{Library.PhysXCharacterKinematic}",
	--	-- "%{Library.PhysXCommon}",
	--	-- "%{Library.PhysXCooking}",
	--	-- "%{Library.PhysXExtensions}",
	--	-- "%{Library.PhysXFoundation}",
	--	-- "%{Library.PhysXPvd}",
	--}

	defines { "GLM_FORCE_DEPTH_ZERO_TO_ONE", }

	filter "files:vendor/FastNoise/**.cpp or files:vendor/yaml-cpp/src/**.cpp"
		flags { "NoPCH" }

	filter "system:windows"
		systemversion "latest"
		defines { "AL_PLATFORM_WINDOWS", }
	
	filter "system:linux"
		defines { "AL_PLATFORM_LINUX", "__EMULATE_UUID" }
	
	filter "configurations:Debug"
		symbols "On"
		defines { "AL_DEBUG", "_DEBUG", }
	
	filter "configurations:Release"
		optimize "On"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
		defines { "AL_RELEASE", "NDEBUG", }
	
	filter { "configurations:Debug or configurations:Release" }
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
		
			"source/Almond/Animation/AnimationImporterAssimp.cpp",
			"source/Almond/Asset/AssimpMeshImporter.cpp",
		}
