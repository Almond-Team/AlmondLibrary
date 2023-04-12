HazelRootDirectory = os.getenv("ALMOND_DIR")

workspace "NewLibrary"
	targetdir "build"
	startproject "NewLibrary"
	
	configurations 
	{ 
		"Debug", 
		"Release",
		"Dist"
	}
