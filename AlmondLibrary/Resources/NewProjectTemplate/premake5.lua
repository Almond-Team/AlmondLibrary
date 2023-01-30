HazelRootDirectory = os.getenv("HAZEL_DIR")

workspace "$PROJECT_NAME$"
	targetdir "build"
	startproject "$PROJECT_NAME$"
	
	configurations 
	{ 
		"Debug", 
		"Release",
		"Dist"
	}

group "Hazel"
project "Hazel-ScriptCore"
	location "%{HazelRootDirectory}/Hazel-ScriptCore"
	kind "SharedLib"
	language "C#"
	dotnetframework "4.7.2"

	targetdir ("%{HazelRootDirectory}/Hazelnut/Resources/Scripts")
	objdir ("%{HazelRootDirectory}/Hazelnut/Resources/Scripts/Intermediates")

	files
	{
		"%{HazelRootDirectory}/Hazel-ScriptCore/Source/**.cs"
	}

group ""

project "$PROJECT_NAME$"
	location "Assets/Scripts"
	kind "SharedLib"
	language "C#"
	dotnetframework "4.7.2"

	targetdir ("%{prj.location}/Binaries")
	objdir ("%{prj.location}/Intermediates")

	files 
	{
		"Assets/Scripts/Source/**.cs", 
	}

	links
	{
		"Hazel-ScriptCore"
	}
