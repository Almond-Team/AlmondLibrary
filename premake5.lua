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
	include "Almond/vendor/GLFW"
	include "Almond/vendor/imgui"
	include "Almond/vendor/Optick"
group "Dependencies/msdf"
	include "Almond/vendor/msdf-atlas-gen"
group ""

include "Almond"
include "AlmondLibrary"
include "AlmondLauncher"