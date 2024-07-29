project "AlmondLauncher"
filter "not system:windows"
	kind "StaticLib"
filter "system:windows"
	kind "ConsoleApp"
	language "C++"
	cppdialect "C++20"
	staticruntime "off"
	targetname "SavingCaptainCoffeeLauncher"

	targetdir ("%{wks.location}/bin/" .. outputdir .. "/%{prj.name}")
	objdir ("%{wks.location}/intermediate/" .. outputdir .. "/%{prj.name}")

	defines { "GLM_FORCE_DEPTH_ZERO_TO_ONE" }

	files 
	{ 
		"source/**.h", 
		"source/**.c", 
		"source/**.hpp", 
		"source/**.cpp",

		"../Almond/vendor/yaml-cpp/src/**.cpp",
		"../Almond/vendor/yaml-cpp/src/**.h",
		"../Almond/vendor/yaml-cpp/include/**.h",

		-- Include tiering serialization
		"../Almond/source/Almond/Tiering/TieringSerializer.h",
		"../Almond/source/Almond/Tiering/TieringSerializer.cpp",
		"../Almond/source/Almond/Core/ApplicationSettings.h",
		"../Almond/source/Almond/Core/ApplicationSettings.cpp",
	}

	includedirs 
	{
		"source",
		"%{wks.location}/Almond/source",
		"%{wks.location}/Almond/vendor",
		"%{wks.location}/Almond/vendor/yaml-cpp/include/",
		"%{Dependencies.ImGui.IncludeDir}",
		"%{Dependencies.Vulkan.IncludeDir}",
		"%{Dependencies.GLFW.IncludeDir}",
		"%{Dependencies.STB.IncludeDir}",
		"%{Dependencies.GLM.IncludeDir}",
	}

	links
	{
		"GLFW",
		"ImGui",
	
		"%{Dependencies.Vulkan.LibDir}%{Dependencies.Vulkan.LibName}"
	}

	filter "system:windows"
		systemversion "latest"
		defines { 
			"AL_PLATFORM_WINDOWS",
			"WL_PLATFORM_WINDOWS"
		}

	filter "system:linux"
		defines { "AL_PLATFORM_LINUX", "__EMULATE_UUID", "BACKWARD_HAS_DW", "BACKWARD_HAS_LIBUNWIND" }
		links { "dw", "dl", "unwind", "pthread" }
		
		result, err = os.outputof("pkg-config --libs gtk+-3.0")
		linkoptions { result }

	filter "configurations:Debug or configurations:Debug-AS"
		symbols "on"
		defines
		{
			"AL_DEBUG",
			"WL_DEBUG"
		}

	filter "configurations:Release"
		optimize "On"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
		
		defines
		{
			"AL_RELEASE",
			"WL_RELEASE"
		}


	filter "configurations:Dist"
		kind "WindowedApp"
		optimize "On"
		symbols "Off"
		vectorextensions "AVX2"
		isaextensions { "BMI", "POPCNT", "LZCNT", "F16C" }
		defines { "AL_DIST" }
		
		defines
		{
			"AL_DIST",
			"WL_DIST"
		}