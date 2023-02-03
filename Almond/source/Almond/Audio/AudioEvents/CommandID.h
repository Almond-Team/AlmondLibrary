#pragma once

#include "Almond/Core/Hash.h"

<<<<<<< HEAD
namespace Almond
{
	namespace Audio
	{
		class CommandID
		{
		private:
			uint32_t ID;

		private:

			friend struct std::hash<CommandID>;
			[[nodiscard]] uint32_t GetID() const noexcept { return ID; }

		public:
			CommandID() : CommandID("") {}
			explicit CommandID(const char* str) { ID = Hash::CRC32(str); }
			static CommandID FromString(const char* sourceString) { return CommandID(sourceString); }

			bool operator==(const CommandID& other) const { return ID == other.ID; }
			bool operator!=(const CommandID& other) const { return !(*this == other); }
			operator uint32_t() const { return GetID(); }

			static CommandID FromUnsignedInt(uint32_t ID)
			{
				CommandID commandID;
				commandID.ID = ID;
				return commandID;
			}

			static CommandID InvalidID()
			{
				return CommandID("");
			}
		};
	}
}

namespace std
{
	template<>
	struct hash<Almond::Audio::CommandID>
	{
		size_t operator()(const Almond::Audio::CommandID& comm) const noexcept
		{
			static_assert(noexcept(hash<uint32_t>()(comm.GetID())), "hash function should not throw");
			return hash<uint32_t>()(comm.GetID());
		}
	};
=======
namespace Almond::Audio
{
    class CommandID
    {
    private:
        uint32_t ID;

    private:
        friend struct std::hash<CommandID>;
        [[nodiscard]] uint32_t GetID() const noexcept { return ID; };

    public:
        CommandID() : CommandID("") {}
        explicit CommandID(const char* str) { ID = Hash::CRC32(str); }
        static CommandID FromString(const char* sourceString) { return CommandID(sourceString); }

        bool operator==(const CommandID& other) const { return ID == other.ID; }
        bool operator!=(const CommandID& other) const { return !(*this == other); }
        operator uint32_t() const { return GetID(); }

        static CommandID FromUnsignedInt(uint32_t ID)
        {
            CommandID commandID; 
            commandID.ID = ID; 
            return commandID;
        }

        static CommandID InvalidID()
        { 
            return CommandID("");
        }
    };
} // namespace Hazel::Audio

namespace std
{
    template<>
    struct hash<Almond::Audio::CommandID>
    {
        size_t operator()(const Almond::Audio::CommandID& comm) const noexcept
        {
            static_assert(noexcept(hash<uint32_t>()(comm.GetID())), "hash function should not throw");
            return hash<uint32_t>()(comm.GetID());
        }
    };
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
}
