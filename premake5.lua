include "./vendor/premake/premake_customization/solution_items.lua"
include "Dependencies.lua"

workspace "AlmondLibrary"
	configurations { "Debug", "Release", "Dist" }
	targetdir "build"
	startproject "AlmondLibrary"
	conformancemode "On"

	language "C++"
	cppdialect "C++20"
	staticruntime "Off"

	solution_items
	{
		".editorconfig"
	}

	configurations
	{ 
		"Debug", 
		"Release",
		"Dist"
	}

	flags
	{
		"MultiProcessorCompile"
	}

	-- NOTE(Peter): Don't remove this. Please never use Annex K functions ("secure", e.g _s) functions.
	defines { "_CRT_SECURE_NO_WARNINGS", "_SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING" }

	filter "action:vs*"
		linkoptions { "/ignore:4099" } -- NOTE(Peter): Disable no PDB found warning
	
	filter "toolset:clang"
		defines { "AL_COMPILER_CLANG" }
	
	filter "toolset:msc"
		defines { "AL_COMPILER_MSVC" }
	
	filter "language:C++ or language:C"
		architecture "x86_64"
	
	filter "configurations:Debug"
		optimize "Off"
		symbols "On"
	
	filter "configurations:Release"
		optimize "On"
		symbols "Default"
	
	filter "configurations:Dist"
		optimize "Full"
		symbols "Off"

outputdir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"

group "Dependencies"
	include "Almond/vendor/GLFW"
	include "Almond/vendor/imgui"
	include "Almond/vendor/Optick"
	include "Almond/vendor/JoltPhysics/JoltPhysicsPremake.lua"
	include "Almond/vendor/NFD-Extended"
group "Dependencies/msdf"
	include "Almond/vendor/msdf-atlas-gen"
group ""

include "Almond"
include "AlmondLibrary"
include "AlmondLauncher"