#include "alpch.h"
#include "AudioCommandRegistry.h"

#include <ranges>

#include "Almond/Audio/Editor/AudioEventsEditor.h"

#include "Almond/Utils/FileSystem.h"
#include "Almond/Asset/AssetManager.h"
<<<<<<< HEAD
#include "Almond/Library/Library.h"
=======
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

#include "yaml-cpp/yaml.h"
#include "Almond/Utils/SerializationMacros.h"

namespace Almond
{
	using namespace Audio;

	AudioCommandRegistry::Registry<TriggerCommand>		AudioCommandRegistry::s_Triggers;
	AudioCommandRegistry::Registry<SwitchCommand>		AudioCommandRegistry::s_Switches;
	AudioCommandRegistry::Registry<StateCommand>		AudioCommandRegistry::s_States;
	AudioCommandRegistry::Registry<ParameterCommand>	AudioCommandRegistry::s_Parameters;

	std::function<void()> AudioCommandRegistry::onRegistryChange = nullptr;


	void AudioCommandRegistry::Init()
	{
		LoadCommandRegistry();
		//WriteRegistryToFile();
	}

	void AudioCommandRegistry::Shutdown()
	{
		if (Library::GetActive())
		{
			WriteRegistryToFile(Library::GetAudioCommandsRegistryPath().string());
		}

		s_Triggers.clear();
		s_Switches.clear();
		s_States.clear();
		s_Parameters.clear();
	}


	bool AudioCommandRegistry::AddNewCommand(ECommandType type, const char* uniqueName)
	{
		CommandID id{ uniqueName };

<<<<<<< HEAD
		bool result = false;
=======
		bool result;
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

		switch (type)
		{
			case ECommandType::Trigger:
			{
				if (DoesCommandExist(type, id))	result = false;
				else
				{
					auto com = TriggerCommand();
					com.DebugName = uniqueName;
					s_Triggers.emplace(id, std::move(com));
					result = true;
				}
				break;
			}
			case ECommandType::Switch:
			{
				if (DoesCommandExist(type, id))	result = false;
				else
				{
					auto com = SwitchCommand();
					com.DebugName = uniqueName;
					s_Switches.emplace(id, std::move(com));
					result = true;
				}
				break;
			}
			case ECommandType::State:
			{
				if (DoesCommandExist(type, id))	result = false;
				else
				{
					auto com = StateCommand();
					com.DebugName = uniqueName;
					s_States.emplace(id, std::move(com));
					result = true;
				}
				break;
			}
			case ECommandType::Parameter:
			{
				if (DoesCommandExist(type, id))	result = false;
				else
				{
					auto com = ParameterCommand();
					com.DebugName = uniqueName;
					s_Parameters.emplace(id, std::move(com));
					result = true;
				}
				break;
			}
			default: result = false;
		}

<<<<<<< HEAD
		if (result)
=======
		if(result)
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		{
			OnRegistryChange();
		}

		return result;
	}

	bool AudioCommandRegistry::DoesCommandExist(ECommandType type, const CommandID& commandID)
	{
		auto isInRegistry = [](auto& registry, const CommandID& id) -> bool
		{
<<<<<<< HEAD
			if (registry.find(id) != registry.end())
			{
				return true;
			}

=======
			if (registry.find(id) != registry.end()) return true;
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			return false;
		};
		switch (type)
		{
			case ECommandType::Trigger: return isInRegistry(s_Triggers, commandID);
			case ECommandType::Switch: return isInRegistry(s_Switches, commandID);
			case ECommandType::State: return isInRegistry(s_States, commandID);
			case ECommandType::Parameter: return isInRegistry(s_Parameters, commandID);
<<<<<<< HEAD
		}
		return false;
=======
			default: return false;
		}
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	}

	void AudioCommandRegistry::LoadCommandRegistry()
	{
		const std::string& audioCommandsRegistryPath = Library::GetAudioCommandsRegistryPath().string();
		if (!FileSystem::Exists(audioCommandsRegistryPath) && !FileSystem::IsDirectory(audioCommandsRegistryPath)) return;
<<<<<<< HEAD

=======
		
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
		std::ifstream stream(audioCommandsRegistryPath);
		AL_CORE_ASSERT(stream);
		std::stringstream strStream;
		strStream << stream.rdbuf();

		std::vector<YAML::Node> documents = YAML::LoadAll(strStream.str());
		YAML::Node data = documents[0];

<<<<<<< HEAD
		auto triggers = data["Triggers"];
=======
		auto triggers	= data["Triggers"];
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

		/* TODO:
			auto switches		= data["Switches"];
			auto states		= data["States"];
			auto parameters	= data["Parameters"];
		*/

		if (!triggers)
		{
			AL_CORE_ERROR("CommandRegistry appears to be corrupted!");
			return;
		}

		s_Triggers.reserve(triggers.size());

		for (auto entry : triggers)
		{
			TriggerCommand trigger;

			AL_DESERIALIZE_PROPERTY(DebugName, trigger.DebugName, entry, std::string(""));
<<<<<<< HEAD

=======
			
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			if (trigger.DebugName.empty())
			{
				AL_CORE_ERROR("Tried to load invalid command. Command must have a DebugName, or an ID!");
				continue;
			}
<<<<<<< HEAD

=======
			
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
			auto actions = entry["Actions"];
			trigger.Actions.GetVector().reserve(actions.size());

			for (auto actionEntry : actions)
			{
				TriggerAction action;
				std::string type;
				std::string context;

				AL_DESERIALIZE_PROPERTY(Type, type, actionEntry, std::string(""));
				AL_DESERIALIZE_PROPERTY_ASSET(Target, action.Target, actionEntry, SoundConfig);
				AL_DESERIALIZE_PROPERTY(Context, context, actionEntry, std::string(""));

				action.Type = Utils::AudioActionTypeFromString(type);
				action.Context = Utils::AudioActionContextFromString(context);

				trigger.Actions.PushBack(action);
			}
			s_Triggers[CommandID(trigger.DebugName.c_str())] = trigger;
		}

		OnRegistryChange();

		AudioEventsEditor::DeserializeTree(documents);
	}

	void AudioCommandRegistry::WriteRegistryToFile(const std::string& filePath)
	{
		YAML::Emitter out;
		out << YAML::BeginMap;

		out << YAML::Key << "Triggers" << YAML::BeginSeq;

		std::map<Audio::CommandID, TriggerCommand> sortedTriggers;
		for (auto& [commandID, trigger] : s_Triggers)
<<<<<<< HEAD
			sortedTriggers[commandID] = trigger;
=======
		{
			sortedTriggers[commandID] = trigger;
		}
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

		for (auto& trigger : sortedTriggers | std::views::values)
		{
			out << YAML::BeginMap; // Trigger entry
			AL_SERIALIZE_PROPERTY(DebugName, trigger.DebugName, out);

			out << YAML::Key << "Actions" << YAML::BeginSeq;
			for (auto& action : trigger.Actions.GetVector())
			{
				out << YAML::BeginMap;
				AL_SERIALIZE_PROPERTY(Type, Utils::AudioActionTypeToString(action.Type), out);
				AL_SERIALIZE_PROPERTY_ASSET(Target, action.Target, out);
				AL_SERIALIZE_PROPERTY(Context, Utils::AudioActionContextToString(action.Context), out);
				out << YAML::EndMap;
			}
			out << YAML::EndSeq; // Actions
			out << YAML::EndMap; // Trigger entry
		}
		out << YAML::EndSeq;// Triggers
		out << YAML::EndMap;

		AudioEventsEditor::SerializeTree(out);

		// TODO: Switches, States, Parameters

		std::ofstream fout(filePath);
		fout << out.c_str();
	}

	void AudioCommandRegistry::OnRegistryChange()
	{
		if (onRegistryChange)
		{
			onRegistryChange();
		}
	}
}
