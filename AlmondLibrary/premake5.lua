project "AlmondLibrary"
	kind "ConsoleApp"

	targetdir ("%{wks.location}/bin/" .. outputdir .. "/%{prj.name}")
	objdir ("%{wks.location}/intermediate/" .. outputdir .. "/%{prj.name}")

	links
	{
		"Almond"
	}

	defines 
	{
		"GLM_FORCE_DEPTH_ZERO_TO_ONE"
	}

	files
	{
		"source/**.h", 
		"source/**.c", 
		"source/**.hpp", 
		"source/**.cpp",

		-- Shaders
		"Resources/Shaders/**.glsl",
		"Resources/Shaders/**.glslh",
		"Resources/Shaders/**.hlsl",
		"Resources/Shaders/**.hlslh",
		"Resources/Shaders/**.slh",
	}

	includedirs
	{
		"source",
		"%{wks.location}/Almond/vendor/spdlog/include",
		"%{wks.location}/Almond/source",
		"%{wks.location}/Almond/vendor",
		
		--"%{IncludeDir.yaml_cpp}",
		--"%{IncludeDir.glm}",
		--"%{IncludeDir.entt}",
		--"%{IncludeDir.ImGui}",
		--"%{IncludeDir.ImGuiNodeEditor}",
		-- "%{IncludeDir.PhysX}",
		-- "%{IncludeDir.PhysX}/PhysX",
		--"%{IncludeDir.VulkanSDK}",
		--"%{IncludeDir.miniaudio}",
		--"%{IncludeDir.farbot}",
		--"%{IncludeDir.choc}",
		--"%{IncludeDir.magic_enum}",
	}

	filter "system:windows"
		systemversion "latest"
	
		defines { "AL_PLATFORM_WINDOWS" }
	
		postbuildcommands 
		{
			'{COPY} "../Almond/vendor/NvidiaAftermath/lib/x64/GFSDK_Aftermath_Lib.x64.dll" "%{cfg.targetdir}"',
		}
	
	filter { "system:windows", "configurations:Debug" }
		postbuildcommands 
		{
			'{COPY} "../Almond/vendor/assimp/bin/Debug/assimp-vc143-mtd.dll" "%{cfg.targetdir}"',
		}
	
	filter { "system:windows", "configurations:Release or configurations:Dist" }
		postbuildcommands 
		{
			'{COPY} "../Almond/vendor/assimp/bin/Release/assimp-vc143-mt.dll" "%{cfg.targetdir}"',
		}
	
	filter "system:linux"
		defines { "AL_PLATFORM_LINUX", "__EMULATE_UUID" }
	
		result, err = os.outputof("pkg-config --libs gtk+-3.0")
		linkoptions { result }
	
	filter "configurations:Debug"
		symbols "On"
		defines { "AL_DEBUG", }
	
		ProcessDependencies("Debug")
	
	filter "configurations:Release"
		optimize "On"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
		defines { "AL_RELEASE", }
		
		ProcessDependencies("Release")
	
	filter "configurations:Debug or configurations:Release"
		defines 
		{
			"AL_TRACK_MEMORY",
		
			"JPH_DEBUG_RENDERER",
			"JPH_FLOATING_POINT_EXCEPTIONS_ENABLED",
			"JPH_EXTERNAL_PROFILE"
		}
	
	filter "configurations:Dist"
		optimize "On"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
		defines { "AL_DIST" }
		
		ProcessDependencies("Dist")
	
	filter "files:**.hlsl"
		flags {"ExcludeFromBuild"}
		