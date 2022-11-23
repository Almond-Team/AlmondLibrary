project "AlmondLibrary"
	kind "ConsoleApp"
	language "C++"
	cppdialect "C++20"
	staticruntime "off"

	targetdir ("%{wks.location}/bin/" .. outputdir .. "/%{prj.name}")
	objdir ("%{wks.location}/intermediate/" .. outputdir .. "/%{prj.name}")

	files
	{
		"source/**.h",
		"source/**.cpp"
	}

	includedirs
	{
		"%{wks.location}/Almond/vendor/spdlog/include",
		"%{wks.location}/Almond/source",
		"%{wks.location}/Almond/vendor",
		"%{IncludeDir.glm}",
	}

	links
	{
		"Almond"
	}

	filter "system:windows"
		systemversion "latest"

	filter "configurations:Debug"
		defines "AL_DEBUG"
		runtime "Debug"
		symbols "on"

	filter "configurations:Release"
		defines "AL_RELEASE"
		runtime "Release"
		optimize "on"

	filter "configurations:Dist"
		defines "AL_DIST"
		runtime "Release"
		optimize "on"