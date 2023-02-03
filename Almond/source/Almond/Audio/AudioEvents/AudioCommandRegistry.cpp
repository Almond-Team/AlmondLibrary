#include "alpch.h"
#include "AudioCommandRegistry.h"

#include <ranges>

#include "Almond/Audio/Editor/AudioEventsEditor.h"

#include "Almond/Utils/FileSystem.h"
#include "Almond/Asset/AssetManager.h"
#include "Almond/Library/Library.h"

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

		bool result = false;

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

		if (result)
		{
			OnRegistryChange();
		}

		return result;
	}

	bool AudioCommandRegistry::DoesCommandExist(ECommandType type, const CommandID& commandID)
	{
		auto isInRegistry = [](auto& registry, const CommandID& id) -> bool
		{
			if (registry.find(id) != registry.end())
			{
				return true;
			}

			return false;
		};
		switch (type)
		{
			case ECommandType::Trigger: return isInRegistry(s_Triggers, commandID);
			case ECommandType::Switch: return isInRegistry(s_Switches, commandID);
			case ECommandType::State: return isInRegistry(s_States, commandID);
			case ECommandType::Parameter: return isInRegistry(s_Parameters, commandID);
		}
		return false;
	}

	void AudioCommandRegistry::LoadCommandRegistry()
	{
		const std::string& audioCommandsRegistryPath = Library::GetAudioCommandsRegistryPath().string();
		if (!FileSystem::Exists(audioCommandsRegistryPath) && !FileSystem::IsDirectory(audioCommandsRegistryPath)) return;
		std::ifstream stream(audioCommandsRegistryPath);
		AL_CORE_ASSERT(stream);
		std::stringstream strStream;
		strStream << stream.rdbuf();

		std::vector<YAML::Node> documents = YAML::LoadAll(strStream.str());
		YAML::Node data = documents[0];

		auto triggers = data["Triggers"];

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
			if (trigger.DebugName.empty())
			{
				AL_CORE_ERROR("Tried to load invalid command. Command must have a DebugName, or an ID!");
				continue;
			}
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
		{
			sortedTriggers[commandID] = trigger;
		}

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
