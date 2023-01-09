#include <Almond.h>
#include <Almond/Core/EntryPoint.h>

#include "LibraryLayer.h"

namespace Almond {

	class AlmondLibrary : public Application
	{
	public:
		AlmondLibrary(const ApplicationSpecification& spec)
			: Application(spec)
		{
			PushLayer(new LibraryLayer());
		}
	};

	Application* CreateApplication(ApplicationCommandLineArgs args)
	{
		ApplicationSpecification spec;
		spec.Name = "Almond Library";
		spec.CommandLineArgs = args;

		return new AlmondLibrary(spec);
	}

}