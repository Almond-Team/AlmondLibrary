include "./vendor/premake/premake_customization/solution_items.lua"
include "Dependencies.lua"

workspace "AlmondLibrary"
	configurations { "Debug", "Release", "Dist" }
	targetdir "build"
	architecture "x86_64"
	startproject "AlmondLibrary"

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

outputdir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"

group "Dependencies"
	include "vendor/premake"
	include "Almond/vendor/GLFW"
	include "Almond/vendor/Glad"
	include "Almond/vendor/imgui"
	include "Almond/vendor/yaml-cpp"
group ""

include "Almond"
include "AlmondLibrary"