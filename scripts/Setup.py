import os
import subprocess

import colorama
from colorama import Back
from colorama import Style

import CheckPython
import Vulkan

# Make sure everything we need is installed
CheckPython.ValidatePackages()

colorama.init()

# Change from Scripts directory to root
os.chdir('../')

# Set ALMOND_DIR environment variable to current Almond root directory
# TODO: Set to installed dir path
print(f"{Style.BRIGHT}{Back.GREEN}Setting ALMOND_DIR to {os.getcwd()}{Style.RESET_ALL}")
subprocess.call(["setx", "ALMOND_DIR", os.getcwd()])
os.environ['ALMOND_DIR'] = os.getcwd()

if not Vulkan.CheckVulkanSDK():
    print("Vulkan SDK not installed.")
    exit()

if Vulkan.CheckVulkanSDKDebugLibs():
    print(f"{Style.BRIGHT}{Back.GREEN}Vulkan SDK debug libs located.{Style.RESET_ALL}")

subprocess.call(["git", "lfs", "pull"])
subprocess.call(["git", "submodule", "update", "--init", "--recursive"])

print(f"{Style.BRIGHT}{Back.GREEN}Generating Visual Studio 2022 solution.{Style.RESET_ALL}")
subprocess.call(["vendor/premake/premake5.exe", "vs2022"])
