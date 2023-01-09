#pragma once

#include <string>

namespace Almond {

	class FileDialogs
	{
	public:
		// These return empty strings if cancelled
		static std::string OpenFile(const char* filter);
		static std::string SaveFile(const char* filter);

        static bool SelectFolder(std::string& returnedPath);

        static const char* GetImageFilter()
        {
            return
        		"All Files (*.*)\0*.*\0"
                "All Pictures (*.emf;*.wmf;*.jpg;*.jpeg;*.jfif;*.jpe;*.png;*.bmp;*.dib;*.rle;*.gif;*.emz;*.wmz;*.tif;*.tiff;*.svg;*.ico)\0"
                "*.emf;*.wmf;*.jpg;*.jpeg;*.jfif;*.jpe;*.png;*.bmp;*.dib;*.rle;*.gif;*.emz;*.wmz;*.tif;*.tiff;*.svg;*.ico\0"
                "Windows Enhanced Metafile (*.emf)\0*.emf\0"
                "Windows Metafile (*.wmf)\0*.wmf\0"
                "JPEG File Interchange Format (*.jpg;*.jpeg;*.jfif;*.jpe)\0*.jpg;*.jpeg;*.jfif;*.jpe\0"
                "Portable Network Graphics (*.png)\0*.png\0"
                "Bitmap Image File (*.bmp;*.dib;*.rle)\0*.bmp;*.dib;*.rle\0"
                "Compressed Windows Enhanced Metafile (*.emz)\0*.emz\0"
                "Compressed Windows MetaFile (*.wmz)\0*.wmz\0"
                "Tag Image File Format (*.tif;*.tiff)\0*.tif;*.tiff\0"
                "Scalable Vector Graphics (*.svg)\0*.svg\0"
                "Icon (*.ico)\0*.ico\0";
        }
	};

	class Time
	{
	public:
		static float GetTime();
	};

}
