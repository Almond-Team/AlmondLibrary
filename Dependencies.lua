include "./vendor/premake/premake_customization/ordered_pairs.lua"

-- Almond Dependencies

-- Utility function for converting the first character to uppercase
function firstToUpper(str)
    return (str:gsub("^%l", string.upper))
end

VULKAN_SDK = os.getenv("VULKAN_SDK")

--[[
	If you're adding a new dependency all you have to do to get it linking
	and included is define it properly in the table below, here's some example usage:

	MyDepName = {
		LibName = "my_dep_name",
		LibDir = "some_path_to_dependency_lib_dir",
		IncludeDir = "my_include_dir",
		Windows = { DebugLibName = "my_dep_name_debug" },
		Configurations = "Debug,Release"
	}

	MyDepName - This is just for organizational purposes, it doesn't actually matter for the build process
	LibName - This is the name of the .lib file that you want e.g Almondnut to link against (you shouldn't include the .lib extension since Linux uses .a)
	LibDir - Indicates which directory the lib file is located in, this can include "%{cfg.buildcfg}" if you have a dedicated Debug / Release directory
	IncludeDir - Pretty self explanatory, the filepath that will be included in externalincludedirs
	Windows - This defines a platform-specific scope for this dependency, anything defined in that scope will only apply for Windows, you can also add one for Linux
	DebugLibName - Use this if the .lib file has a different name in Debug builds (e.g "shaderc_sharedd" vs "shaderc_shared")
	Configurations - Defines a list of configurations that this dependency should be used in, if no Configurations is specified all configs will link and include this dependency (which is what we want in most cases)

	Most of the properties I've listed can be used in either the "global" dependency scope OR in a specific platform scope,
	the only property that doesn't support that is "Configurations" which HAS to be defined in the global scope.

	Of course you can put only SOME properties in a platform scope, and others in the global scope if you want to.

	Naturally I suggest taking a look at existing dependency definitions when adding a new dependency.

	Remember that in most cases you only need to update this list, no need to manually add dependencies to the "links" list or "includedirs" list

	HEADER-ONLY LIBRARIES: If your dependency is header-only you shouldn't specify e.g LibName, just add IncludeDir and it'll be treated like a header-only library

]]--

--IncludeDir = {}
--LibraryDir = {}
--Library = {}
--Binaries = {}
--
--function populate_dependencies()
--    local is_windows = os.istarget('windows')
--
--    IncludeDir["Assimp"] = "%{wks.location}/Almond/vendor/Assimp/include"
--    IncludeDir["stb"] = "%{wks.location}/Almond/vendor/stb_image"
--    IncludeDir["yaml_cpp"] = "%{wks.location}/Almond/vendor/yaml-cpp/include"
--    IncludeDir["GLFW"] = "%{wks.location}/Almond/vendor/GLFW/include"
--    IncludeDir["ImGui"] = "%{wks.location}/Almond/vendor/imgui"
--    IncludeDir["ImGuiNodeEditor"] = "%{wks.location}/Almond/vendor/imgui-node-editor"
--    IncludeDir["glm"] = "%{wks.location}/Almond/vendor/glm"
--    IncludeDir["entt"] = "%{wks.location}/Almond/vendor/entt/include"
--    IncludeDir["FastNoise"] = "%{wks.location}/Almond/vendor/FastNoise"
--    IncludeDir["NFD_Extended"] = "%{wks.location}/Almond/vendor/NFD-Extended/NFD-Extended/src/include"
--    IncludeDir["PhysX"] = "%{wks.location}/Almond/vendor/PhysX/include"
--    IncludeDir["shaderc_util"] = "%{wks.location}/Almond/vendor/shaderc/libshaderc_util/include"
--    IncludeDir["shaderc_glslc"] = "%{wks.location}/Almond/vendor/shaderc/glslc"
--    IncludeDir["SPIRV_Cross"] = "%{wks.location}/Almond/vendor/SPIRV-Cross"
--    IncludeDir["NvidiaAftermath"] = "%{wks.location}/Almond/vendor/NvidiaAftermath/include"
--    IncludeDir["miniaudio"] = "%{wks.location}/Almond/vendor/miniaudio/include"
--    IncludeDir["farbot"] = "%{wks.location}/Almond/vendor/farbot/include"
--    IncludeDir["Optick"] = "%{wks.location}/Almond/vendor/Optick/src"
--    IncludeDir["msdf_atlas_gen"] = "%{wks.location}/Almond/vendor/msdf-atlas-gen/msdf-atlas-gen"
--    IncludeDir["msdfgen"] = "%{wks.location}/Almond/vendor/msdf-atlas-gen/msdfgen"
--    IncludeDir["choc"] = "%{wks.location}/Almond/vendor/choc"
--    IncludeDir["JoltPhysics"] = "%{wks.location}/Almond/vendor/JoltPhysics/JoltPhysics"
--    IncludeDir["magic_enum"] = "%{wks.location}/Almond/vendor/magic_enum/include"
--
--    if is_windows then
--        IncludeDir["VulkanSDK"] = "%{VULKAN_SDK}/Include"
--        IncludeDir["VulkanSDK_LocalInclude"] = "%{wks.location}/Almond/vendor/VulkanSDK/Include"
--
--        LibraryDir["VulkanSDK"] = "%{VULKAN_SDK}/Lib"
--        LibraryDir["NvidiaAftermath"] = "%{wks.location}/Almond/vendor/NvidiaAftermath/lib/x64"
--
--        Library["Assimp_Debug"] = "%{wks.location}/Almond/vendor/assimp/bin/Debug/assimp-vc143-mtd.lib"
--        Library["Assimp_Release"] = "%{wks.location}/Almond/vendor/assimp/bin/Release/assimp-vc143-mt.lib"
--        Library["Vulkan"] = "%{LibraryDir.VulkanSDK}/vulkan-1.lib"
--        Library["VulkanUtils"] = "%{LibraryDir.VulkanSDK}/VkLayer_utils.lib"
--        Library["NvidiaAftermath"] = "%{LibraryDir.NvidiaAftermath}/GFSDK_Aftermath_Lib.x64.lib"
--        Library["dxc"] = "%{LibraryDir.VulkanSDK}/dxcompiler.lib"
--
--        Library["ShaderC_Debug"] = "%{LibraryDir.VulkanSDK}/shaderc_sharedd.lib"
--        Library["ShaderC_Utils_Debug"] = "%{LibraryDir.VulkanSDK}/shaderc_utild.lib"
--        Library["SPIRV_Cross_Debug"] = "%{LibraryDir.VulkanSDK}/spirv-cross-cored.lib"
--        Library["SPIRV_Cross_GLSL_Debug"] = "%{LibraryDir.VulkanSDK}/spirv-cross-glsld.lib"
--        Library["SPIRV_Tools_Debug"] = "%{LibraryDir.VulkanSDK}/SPIRV-Toolsd.lib"
--
--        Library["ShaderC_Release"] = "%{LibraryDir.VulkanSDK}/shaderc_shared.lib"
--        Library["ShaderC_Utils_Release"] = "%{LibraryDir.VulkanSDK}/shaderc_util.lib"
--        Library["SPIRV_Cross_Release"] = "%{LibraryDir.VulkanSDK}/spirv-cross-core.lib"
--        Library["SPIRV_Cross_GLSL_Release"] = "%{LibraryDir.VulkanSDK}/spirv-cross-glsl.lib"
--
--        -- Temporarily use our own SPIRV-Cross binaries
--        -- Vulkan SDK 1.3.204.1 (currently latest) shipped with a critical bug for us (see https://github.com/KhronosGroup/SPIRV-Cross/issues/1879)
--        Library["SPIRV_Cross_Debug"] = "%{wks.location}/Almond/vendor/SPIRV-Cross/lib/spirv-cross-cored.lib"
--        Library["SPIRV_Cross_Release"] = "%{wks.location}/Almond/vendor/SPIRV-Cross/lib/spirv-cross-core.lib"
--        Library["SPIRV_Cross_GLSL_Debug"] = "%{wks.location}/Almond/vendor/SPIRV-Cross/lib/spirv-cross-glsld.lib"
--        Library["SPIRV_Cross_GLSL_Release"] = "%{wks.location}/Almond/vendor/SPIRV-Cross/lib/spirv-cross-glsl.lib"
--
--        Binaries["Assimp_Debug"] = "%{wks.location}/Almond/vendor/assimp/bin/Debug/assimp-vc143-mtd.dll"
--        Binaries["Assimp_Release"] = "%{wks.location}/Almond/vendor/assimp/bin/Release/assimp-vc143-mt.dll"
--    end
--end





Dependencies = {
    Vulkan = {
        LibName = "vulkan-1",
        IncludeDir = "%{VULKAN_SDK}/Include/",
        LibDir = "%{VULKAN_SDK}/Lib/",
    },
    VulkanUtils = {
        LibName = "VkLayer_utils",
    },
    DirectXCompiler = {
        LibName = "dxcompiler",
    },
    NvidiaAftermath = {
        LibName = "GFSDK_Aftermath_Lib.x64",
        IncludeDir = "%{wks.location}/Almond/vendor/NvidiaAftermath/include",
        LibDir = "%{wks.location}/Almond/vendor/NvidiaAftermath/lib/x64/"
    },
    Assimp = {
        IncludeDir = "%{wks.location}/Almond/vendor/assimp/include",
        LibName = "assimp-vc143-mt",
        DebugLibName = "assimp-vc143-mtd",
        LibDir = "%{wks.location}/Almond/vendor/assimp/bin/%{cfg.buildcfg}/",
        Configurations = "Debug,Release"
    },
    ShaderC = {
        LibName = "shaderc_shared",
        DebugLibName = "shaderc_sharedd",
        IncludeDir = "%{wks.location}/Almond/vendor/shaderc/include",
        Configurations = "Debug,Release"
    },
    ShaderCUtil = {
        LibName = "shaderc_util",
        DebugLibName = "shaderc_utild",
        IncludeDir = "%{wks.location}/Almond/vendor/shaderc/libshaderc_util/include",
        Configurations = "Debug,Release"
    },
    SPIRVCrossCore = {
        LibName = "spirv-cross-core",
        DebugLibName = "spirv-cross-cored",
        Configurations = "Debug,Release"
    },
    SPIRVCrossGLSL = {
        LibName = "spirv-cross-glsl",
        DebugLibName = "spirv-cross-glsld",
        Configurations = "Debug,Release"
    },
    SPIRVTools = {
        LibName = "SPIRV-Tools",
        DebugLibName = "SPIRV-Toolsd",
        Configurations = "Debug,Release"
    },
    GLFW = {
        -- No need to specify LibDir for GLFW since it's automatically handled by premake
        LibName = "GLFW",
        IncludeDir = "%{wks.location}/Almond/vendor/GLFW/include",
    },
    GLM = {
        IncludeDir = "%{wks.location}/Almond/vendor/glm",
    },
    EnTT = {
        IncludeDir = "%{wks.location}/Almond/vendor/entt/include",
    },
    ImGui = {
        LibName = "ImGui",
        IncludeDir = "%{wks.location}/Almond/vendor/imgui",
    },
    ImGuiNodeEditor = {
        IncludeDir = "%{wks.location}/Almond/vendor/imgui-node-editor",
    },
    NFDExtended = {
        LibName = "NFD-Extended",
        IncludeDir = "%{wks.location}/Almond/vendor/NFD-Extended/NFD-Extended/src/include"
    },
    FastNoise = {
        IncludeDir = "%{wks.location}/Almond/vendor/FastNoise",
    },
    MiniAudio = {
        IncludeDir = "%{wks.location}/Almond/vendor/miniaudio/include",
    },
    Farbot = {
        IncludeDir = "%{wks.location}/Almond/vendor/farbot/include",
    },
    Choc = {
        IncludeDir = "%{wks.location}/Almond/vendor/choc",
    },
    MagicEnum = {
        IncludeDir = "%{wks.location}/Almond/vendor/magic_enum/include",
    },
    Optick = {
        LibName = "Optick",
        IncludeDir = "%{wks.location}/Almond/vendor/Optick/src",
    },
    JoltPhysics = {
        LibName = "JoltPhysics",
        IncludeDir = "%{wks.location}/Almond/vendor/JoltPhysics/JoltPhysics",
    },
    MSDFAtlasGen = {
        LibName = "msdf-atlas-gen",
        IncludeDir = "%{wks.location}/Almond/vendor/msdf-atlas-gen/msdf-atlas-gen",
    },
    MSDFGen = {
        LibName = "msdfgen",
        IncludeDir = "%{wks.location}/Almond/vendor/msdf-atlas-gen/msdfgen",
    },
    Freetype = {
        LibName = "freetype"
    },
    STB = {
        IncludeDir = "%{wks.location}/Almond/vendor/stb_image/include",
    },
    YAML_CPP = {
        IncludeDir = "%{wks.location}/Almond/vendor/yaml-cpp/include",
    },
}

-- NOTE(Peter): Probably don't touch these functions unless you know what you're doing (or just ask me if you need help extending them)

function LinkDependency(table, is_debug, target)

    -- Setup library directory
    if table.LibDir ~= nil then
        libdirs { table.LibDir }
    end

    -- Try linking
    local libraryName = nil
    if table.LibName ~= nil then
        libraryName = table.LibName
    end

    if table.DebugLibName ~= nil and is_debug and target == "Windows" then
        libraryName = table.DebugLibName
    end

    if libraryName ~= nil then
        links { libraryName }
        return true
    end

    return false
end

function AddDependencyIncludes(table)
    if table.IncludeDir ~= nil then
        externalincludedirs { table.IncludeDir }
    end
end

function ProcessDependencies(config_name)
    local target = firstToUpper(os.target())

    for key, libraryData in orderedPairs(Dependencies) do

        -- Always match config_name if no Configurations list is specified
        local matchesConfiguration = true

        if config_name ~= nil and libraryData.Configurations ~= nil then
            matchesConfiguration = string.find(libraryData.Configurations, config_name)
        end

        local isDebug = config_name == "Debug"

        if matchesConfiguration then
            local continueLink = true

            -- Process Platform Scope
            if libraryData[target] ~= nil then
                continueLink = not LinkDependency(libraryData[target], isDebug, target)
                AddDependencyIncludes(libraryData[target])
            end

            -- Process Global Scope
            if continueLink then
                LinkDependency(libraryData, isDebug, target)
            end

            AddDependencyIncludes(libraryData)
        end

    end
end

function IncludeDependencies(config_name)
    local target = firstToUpper(os.target())

    for key, libraryData in orderedPairs(Dependencies) do

        -- Always match config_name if no Configurations list is specified
        local matchesConfiguration = true

        if config_name ~= nil and libraryData.Configurations ~= nil then
            matchesConfiguration = string.find(libraryData.Configurations, config_name)
        end

        if matchesConfiguration then
            -- Process Global Scope
            AddDependencyIncludes(libraryData)

            -- Process Platform Scope
            if libraryData[target] ~= nil then
                AddDependencyIncludes(libraryData[target])
            end
        end

    end
end


