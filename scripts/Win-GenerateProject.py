import os
import subprocess

import colorama
from colorama import Back
from colorama import Style

import CheckPython

# Make sure everything we need is installed
CheckPython.ValidatePackages()

colorama.init()

# Change from Scripts directory to root
os.chdir('../')

print(f"{Style.BRIGHT}{Back.GREEN}Generating Visual Studio 2022 solution.{Style.RESET_ALL}")
subprocess.call(["vendor/premake/premake5.exe", "vs2022"])
