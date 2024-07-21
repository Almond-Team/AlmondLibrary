AlmondRootDirectory = os.getenv("ALMOND_DIR")

workspace "$LIBRARY_NAME$"
	targetdir "build"
	startproject "$LIBRARY_NAME$"

	targetname "$PROJECT_NAME$"
	targetdir "%{prj.location}/Assets/Scripts/Binaries"
	objdir "%{prj.location}/Intermediates"

	propertytags {
		{ "AppendTargetFrameworkToOutputPath", "false" },
		{ "Nullable", "enable" },
	}
	
	configurations 
	{ 
		"Debug", 
		"Release",
		"Dist"
	}

	filter "configurations:Debug"
		optimize "Off"
		symbols "Default"
	
	filter "configurations:Release"
		optimize "On"
		symbols "Default"
	
	filter "configurations:Dist"
		optimize "Full"
		symbols "Off"
