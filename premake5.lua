include "./vendor/premake/premake_customization/solution_items.lua"
include "Dependencies.lua"

workspace "AlmondLibrary"
	architecture "x86_64"
	startproject "AlmondLibrary"

	configurations
	{
		"Debug",
		"Release",
		"Dist"
	}

	solution_items
	{
		".editorconfig"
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
group ""

include "Almond"
include "AlmondLibrary"