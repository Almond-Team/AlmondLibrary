import os
from pathlib import Path

import colorama
from colorama import Back
from colorama import Style

import Utils

VULKAN_SDK = os.environ.get('VULKAN_SDK')
ALMOND_VULKAN_VERSION = '1.3.216.0'
VULKAN_SDK_INSTALLER_URL = f'https://sdk.lunarg.com/sdk/download/{ALMOND_VULKAN_VERSION}/windows/VulkanSDK-{ALMOND_VULKAN_VERSION}-Installer.exe'
VULKAN_SDK_LOCAL_PATH = 'Almond/vendor/VulkanSDK'
VULKAN_SDK_EXE_PATH = f'{VULKAN_SDK_LOCAL_PATH}/VulkanSDK.exe'

colorama.init()


def InstallVulkanSDK():
    Path(VULKAN_SDK_LOCAL_PATH).mkdir(parents=True, exist_ok=True)
    print('Downloading {} to {}'.format(VULKAN_SDK_INSTALLER_URL, VULKAN_SDK_EXE_PATH))
    Utils.DownloadFile(VULKAN_SDK_INSTALLER_URL, VULKAN_SDK_EXE_PATH)
    print("Running Vulkan SDK installer...")
    print(f"{Style.BRIGHT}{Back.YELLOW}Make sure to install shader debug libs if you want to build in Debug!")
    print(f"Follow instructions on https://docs.hazelengine.com/GettingStarted#vulkan{Style.RESET_ALL}")
    os.startfile(os.path.abspath(VULKAN_SDK_EXE_PATH))
    print(f"{Style.BRIGHT}{Back.RED}Re-run this script after installation{Style.RESET_ALL}")


def InstallVulkanPrompt():
    print("Would you like to install the Vulkan SDK?")
    install = Utils.YesOrNo()
    if install:
        InstallVulkanSDK()
        quit()


def CheckVulkanSDK():
    if VULKAN_SDK is None:
        print(f"{Style.BRIGHT}{Back.RED}You don't have the Vulkan SDK installed!{Style.RESET_ALL}")
        InstallVulkanPrompt()
        return False
    else:
        current_version = VULKAN_SDK_INSTALLER_URL.split('/')[-1]
        if ALMOND_VULKAN_VERSION > current_version:
            print(
                f"VulkanSDK must be installed in the same path: '**\\VulkanSDK\\*version*' (for example: C:\\VulkanSDK\\{ALMOND_VULKAN_VERSION})")
            print(f"Located Vulkan SDK at {VULKAN_SDK}")
            print(
                f"{Style.BRIGHT}{Back.RED}You don't have the correct Vulkan SDK version! (Almond requires {ALMOND_VULKAN_VERSION}){Style.RESET_ALL}")
            InstallVulkanPrompt()
            return False

    print(f"{Style.BRIGHT}{Back.GREEN}Correct Vulkan SDK located at {VULKAN_SDK}{Style.RESET_ALL}")
    return True


def CheckVulkanSDKDebugLibs():
    shadercd_lib = Path(f"{VULKAN_SDK}/Lib/shaderc_sharedd.lib")
    if not shadercd_lib.exists():
        print(f"{Style.BRIGHT}{Back.YELLOW}Warning: No Vulkan SDK debug libs found. (Checked {shadercd_lib})")
        print(f"{Back.RED}Debug builds are not possible.{Style.RESET_ALL}")
        print("Please install Vulkan SDK debug libs as shown in https://docs.hazelengine.com/GettingStarted#vulkan")
        return False

    return True
