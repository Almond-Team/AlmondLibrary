HazelRootDirectory = os.getenv("ALMOND_DIR")

workspace "$LIBRARY_NAME$"
	targetdir "build"
	startproject "$LIBRARY_NAME$"
	
	configurations 
	{ 
		"Debug", 
		"Release",
		"Dist"
	}
