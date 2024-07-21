import subprocess
import sys

if sys.version_info >= (3, 8):
    from importlib import metadata as metadata
else:
    import importlib_metadata as metadata


def InstallPackage(package):
    print(f"Installing {package} module...")
    subprocess.check_call(['python', '-m', 'pip', 'install', package])


# Mandatory
# NOTE(Yan): pkg_resources is deprecated as an API. See https://setuptools.pypa.io/en/latest/pkg_resources.html
InstallPackage('setuptools')


def ValidatePackage(package):
    required = {package}
    installed = {pkg for pkg in metadata.packages_distributions()}
    missing = required - installed

    if missing:
        InstallPackage(package)


def ValidatePackages():
    ValidatePackage('requests')
    ValidatePackage('fake-useragent')
    ValidatePackage('colorama')
