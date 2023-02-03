#pragma once

#include "CommandID.h"
#include "AudioCommands.h"

namespace Almond
{
	class AudioCommandRegistry
	{
	public:
		template<typename Type>
		using Registry = std::unordered_map<Audio::CommandID, Type>;

		static void Init();
		static void Shutdown();

		template <class Type>
		static bool AddNewCommand(const char* uniqueName) = delete;
<<<<<<< HEAD
		template<> static bool AddNewCommand<Audio::TriggerCommand>(const char* uniqueName) { return AddNewCommand(Audio::ECommandType::Trigger, uniqueName); }
		template<> static bool AddNewCommand<Audio::SwitchCommand>(const char* uniqueName) { return AddNewCommand(Audio::ECommandType::Switch, uniqueName); }
		template<> static bool AddNewCommand<Audio::StateCommand>(const char* uniqueName) { return AddNewCommand(Audio::ECommandType::State, uniqueName); }
		template<> static bool AddNewCommand<Audio::ParameterCommand>(const char* uniqueName) { return AddNewCommand(Audio::ECommandType::Parameter, uniqueName); }

		template <class Type>
		static bool DoesCommandExist(const Audio::CommandID& commandID) = delete;
		template<> static bool DoesCommandExist<Audio::TriggerCommand>(const Audio::CommandID& commandID) { return DoesCommandExist(Audio::ECommandType::Trigger, commandID); }
		template<> static bool DoesCommandExist<Audio::SwitchCommand>(const Audio::CommandID& commandID) { return DoesCommandExist(Audio::ECommandType::Switch, commandID); }
		template<> static bool DoesCommandExist<Audio::StateCommand>(const Audio::CommandID& commandID) { return DoesCommandExist(Audio::ECommandType::State, commandID); }
		template<> static bool DoesCommandExist<Audio::ParameterCommand>(const Audio::CommandID& commandID) { return DoesCommandExist(Audio::ECommandType::Parameter, commandID); }

		template <class Type>
		static bool RemoveCommand(const Audio::CommandID& ID) = delete;
		template<> static bool RemoveCommand<Audio::TriggerCommand>(const Audio::CommandID& ID) { const bool result = s_Triggers.erase(ID);		OnRegistryChange(); return result; }
		template<> static bool RemoveCommand<Audio::SwitchCommand>(const Audio::CommandID& ID) { const bool result = s_Switches.erase(ID);		OnRegistryChange(); return result; }
		template<> static bool RemoveCommand<Audio::StateCommand>(const Audio::CommandID& ID) { const bool result = s_States.erase(ID);		OnRegistryChange(); return result; }
		template<> static bool RemoveCommand<Audio::ParameterCommand>(const Audio::CommandID& ID) { const bool result = s_Parameters.erase(ID);	OnRegistryChange(); return result; }

		template <class Type>
		static Type& GetCommand(const Audio::CommandID& ID) = delete;
		template<> static Audio::TriggerCommand& GetCommand<Audio::TriggerCommand>(const Audio::CommandID& ID) { return s_Triggers.at(ID); }
		template<> static Audio::SwitchCommand& GetCommand<Audio::SwitchCommand>(const Audio::CommandID& ID) { return s_Switches.at(ID); }
		template<> static Audio::StateCommand& GetCommand<Audio::StateCommand>(const Audio::CommandID& ID) { return s_States.at(ID); }
		template<> static Audio::ParameterCommand& GetCommand<Audio::ParameterCommand>(const Audio::CommandID& ID) { return s_Parameters.at(ID); }

		template <class Type>
		static const Registry<Type>& GetRegistry() {}
		template<> static const Registry<Audio::TriggerCommand>& GetRegistry<Audio::TriggerCommand>() { return s_Triggers; }
		template<> static const Registry<Audio::SwitchCommand>& GetRegistry<Audio::SwitchCommand>() { return s_Switches; }
		template<> static const Registry<Audio::StateCommand>& GetRegistry<Audio::StateCommand>() { return s_States; }
		template<> static const Registry<Audio::ParameterCommand>& GetRegistry<Audio::ParameterCommand>() { return s_Parameters; }


		static void WriteRegistryToFile(const std::string& filePath);
=======
		template<> static bool AddNewCommand<Audio::TriggerCommand>		(const char* uniqueName) { return AddNewCommand(Audio::ECommandType::Trigger, uniqueName);}
		template<> static bool AddNewCommand<Audio::SwitchCommand>		(const char* uniqueName) { return AddNewCommand(Audio::ECommandType::Switch, uniqueName);}
		template<> static bool AddNewCommand<Audio::StateCommand>		(const char* uniqueName) { return AddNewCommand(Audio::ECommandType::State, uniqueName);}
		template<> static bool AddNewCommand<Audio::ParameterCommand>	(const char* uniqueName) { return AddNewCommand(Audio::ECommandType::Parameter, uniqueName);}

		template <class Type>
		static bool DoesCommandExist(const Audio::CommandID& commandID) = delete;
		template<> static bool DoesCommandExist<Audio::TriggerCommand>		(const Audio::CommandID& commandID) { return DoesCommandExist(Audio::ECommandType::Trigger, commandID); }
		template<> static bool DoesCommandExist<Audio::SwitchCommand>		(const Audio::CommandID& commandID) { return DoesCommandExist(Audio::ECommandType::Switch, commandID); }
		template<> static bool DoesCommandExist<Audio::StateCommand>		(const Audio::CommandID& commandID) { return DoesCommandExist(Audio::ECommandType::State, commandID); }
		template<> static bool DoesCommandExist<Audio::ParameterCommand>	(const Audio::CommandID& commandID) { return DoesCommandExist(Audio::ECommandType::Parameter, commandID); }

		template <class Type>
		static bool RemoveCommand(const Audio::CommandID& ID) = delete;
		template<> static bool RemoveCommand<Audio::TriggerCommand>		(const Audio::CommandID& ID) { const bool result = s_Triggers.erase(ID);	OnRegistryChange(); return result;}
		template<> static bool RemoveCommand<Audio::SwitchCommand>		(const Audio::CommandID& ID) { const bool result = s_Switches.erase(ID);	OnRegistryChange(); return result;}
		template<> static bool RemoveCommand<Audio::StateCommand>		(const Audio::CommandID& ID) { const bool result = s_States.erase(ID);		OnRegistryChange(); return result;}
		template<> static bool RemoveCommand<Audio::ParameterCommand>	(const Audio::CommandID& ID) { const bool result = s_Parameters.erase(ID);	OnRegistryChange(); return result;}

		template <class Type>
		static Type& GetCommand(const Audio::CommandID& ID) = delete;
		template<> static Audio::TriggerCommand&	GetCommand<Audio::TriggerCommand>		(const Audio::CommandID& ID) { return s_Triggers.at(ID);}
		template<> static Audio::SwitchCommand&		GetCommand<Audio::SwitchCommand>		(const Audio::CommandID& ID) { return s_Switches.at(ID);}
		template<> static Audio::StateCommand&		GetCommand<Audio::StateCommand>			(const Audio::CommandID& ID) { return s_States.at(ID);}
		template<> static Audio::ParameterCommand&	GetCommand<Audio::ParameterCommand>		(const Audio::CommandID& ID) { return s_Parameters.at(ID);}

		template <class Type>
		static const Registry<Type>& GetRegistry() {}
		template<> static const Registry<Audio::TriggerCommand>&	GetRegistry<Audio::TriggerCommand>()	{ return s_Triggers; }
		template<> static const Registry<Audio::SwitchCommand>&		GetRegistry<Audio::SwitchCommand>()		{ return s_Switches; }
		template<> static const Registry<Audio::StateCommand>&		GetRegistry<Audio::StateCommand>()		{ return s_States; }
		template<> static const Registry<Audio::ParameterCommand>&	GetRegistry<Audio::ParameterCommand>()	{ return s_Parameters; }


		static void WriteRegistryToFile(const std::string& filePath);
		
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	private:
		static bool DoesCommandExist(Audio::ECommandType type, const Audio::CommandID& commandID);
		static bool AddNewCommand(Audio::ECommandType type, const char* uniqueName);

		friend class AudioEventsEditor;
		static void LoadCommandRegistry();

		static void OnRegistryChange();

	public:
		static std::function<void()> onRegistryChange;

	private:
		static Registry<Audio::TriggerCommand> s_Triggers;
		static Registry<Audio::SwitchCommand> s_Switches;
		static Registry<Audio::StateCommand> s_States;
		static Registry<Audio::ParameterCommand> s_Parameters;
	};

<<<<<<< HEAD
}
=======
} // namespace Hazel
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5


