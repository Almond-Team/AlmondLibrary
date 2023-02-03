project "AlmondLibrary"
	kind "ConsoleApp"
	language "C++"
	cppdialect "C++20"
	staticruntime "off"

	targetdir ("%{wks.location}/bin/" .. outputdir .. "/%{prj.name}")
	objdir ("%{wks.location}/intermediate/" .. outputdir .. "/%{prj.name}")

<<<<<<< HEAD
=======
	files
	{
		"source/**.h", 
		"source/**.c", 
		"source/**.hpp", 
		"srsourcec/**.cpp", 
	}

>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	links
	{
		"Almond"
	}

	defines 
	{
		"GLM_FORCE_DEPTH_ZERO_TO_ONE"
	}

<<<<<<< HEAD
	files
	{
		"source/**.h", 
		"source/**.c", 
		"source/**.hpp", 
		"source/**.cpp", 
	}

=======
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	includedirs
	{
		"source",
		"%{wks.location}/Almond/vendor/spdlog/include",
		"%{wks.location}/Almond/source",
		"%{wks.location}/Almond/vendor",
		"%{IncludeDir.yaml_cpp}",
		"%{IncludeDir.glm}",
		"%{IncludeDir.entt}",
		"%{IncludeDir.ImGui}",
		"%{IncludeDir.ImGuiNodeEditor}",
		"%{IncludeDir.PhysX}",
		"%{IncludeDir.PhysX}/PhysX",
		"%{IncludeDir.Vulkan}",
		"%{IncludeDir.miniaudio}",
		"%{IncludeDir.farbot}",
		"%{IncludeDir.choc}",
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

		includedirs
		{
			"%{IncludeDir.Optick}",
		}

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
		optimize "on"

		includedirs
		{
			"%{IncludeDir.Optick}",
		}

		defines
		{
			"AL_RELEASE",
			"AL_TRACK_MEMORY",
			"NDEBUG" -- PhysX Requires This
		}

		links
		{
			"%{Library.Assimp_Release}"
		}

		postbuildcommands 
		{
			'{COPY} "%{Binaries.Assimp_Release}" "%{cfg.targetdir}"',
		}

	filter "configurations:Dist"
		optimize "on"

		defines
		{
			"AL_DIST",
			"NDEBUG" -- PhysX Requires This
		}

		links
		{
			"%{Library.Assimp_Release}"
		}

		postbuildcommands 
		{
			'{COPY} "%{Binaries.Assimp_Release}" "%{cfg.targetdir}"',
		}
		