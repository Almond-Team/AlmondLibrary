project "AlmondLauncher"
	kind "ConsoleApp"
	language "C++"
	cppdialect "C++20"
	staticruntime "off"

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
		"source/**.cpp" 
	}

	includedirs 
	{
		"source",
		"%{wks.location}/Almond/source",
		"%{wks.location}/Almond/vendor",
		"%{IncludeDir.yaml_cpp}",
		"%{IncludeDir.entt}",
		"%{IncludeDir.glm}",
		"%{IncludeDir.ImGui}",
		"%{IncludeDir.ImGuiNodeEditor}",
		"%{IncludeDir.PhysX}",
		"%{IncludeDir.PhysX}/PhysX",
		"%{IncludeDir.Vulkan}",
		"%{IncludeDir.miniaudio}",
		"%{IncludeDir.farbot}",
		"%{IncludeDir.Optick}",
		"%{IncludeDir.choc}"
	}

	postbuildcommands 
	{
		'{COPY} "../Almond/vendor/NvidiaAftermath/lib/x64/GFSDK_Aftermath_Lib.x64.dll" "%{cfg.targetdir}"'
	}

	filter "system:windows"
		systemversion "latest"

		defines 
		{ 
			"AL_PLATFORM_WINDOWS"
		}

	filter "configurations:Debug"
		symbols "on"

		defines 
		{
			"AL_DEBUG",
			"AL_TRACK_MEMORY"
		}

		links
		{
			"%{Library.Assimp_Debug}"
		}

		postbuildcommands 
		{
			'{COPY} "%{Binaries.Assimp_Debug}" "%{cfg.targetdir}"',
		}

	filter "configurations:Release"
		defines
		{
			"AL_RELEASE",
			"AL_TRACK_MEMORY",
			"NDEBUG" -- PhysX Requires This
		}

		optimize "on"

		links
		{
			"%{Library.Assimp_Release}"
		}

		postbuildcommands 
		{
			'{COPY} "%{Binaries.Assimp_Release}" "%{cfg.targetdir}"',
		}

	filter "configurations:Dist"
		defines "AL_DIST"
		optimize "on"

		links
		{
			"%{Library.Assimp_Release}"
		}

		postbuildcommands 
		{
			'{COPY} "%{Binaries.Assimp_Release}" "%{cfg.targetdir}"',
		}