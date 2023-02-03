#pragma once

#include "Almond/Audio/AudioCallback.h"
#include "Almond/Core/Identifier.h"
#include "Almond/Core/UUID.h"
#include "containers/choc_Value.h"

#include <string>
#include <functional>
#include <complex>
#include <type_traits>

#define LOG_DBG_MESSAGES 0

#if LOG_DBG_MESSAGES
#define DBG(...) AL_CORE_WARN(__VA_ARGS__)
#else
#define DBG(...)
#endif

namespace Almond::SoundGraph
{
	struct StreamWriter;

	//==============================================================================
	/// NodeProcessor
	struct NodeProcessor
	{
		explicit NodeProcessor(const char* dbgName, UUID id) noexcept
			: dbgName(dbgName), ID(id)
		{
		}

		// Factory method
		virtual NodeProcessor* MakeEmptyCopy() { return new NodeProcessor(dbgName.c_str(), ID); }

		std::string dbgName;
		UUID ID;

		struct Input
		{
			Input() { throw std::invalid_argument("Must not construct Input using default constructor"); }
			explicit Input(NodeProcessor& owner) noexcept : node(&owner) {}
			NodeProcessor* node = nullptr;
		};

		struct Output
		{
			Output() { throw std::invalid_argument("Must not construct Output using default constructor"); }
			Output(NodeProcessor& owner) noexcept : node(&owner) {}
			NodeProcessor* node = nullptr;
		};

		struct InputEvent : Input
		{
			using TEvent = std::function<void(float)>;

			explicit InputEvent(NodeProcessor& owner, TEvent ev) noexcept
				: Input(owner), Event(std::move(ev))
			{
			}

			virtual void operator<<(float value) noexcept // TODO: value type?
			{
				Event(value);
			}

			// Should be bound to NodeProcessor member method
			TEvent Event;
		};

		struct DummyInputEvent : InputEvent
		{
			explicit DummyInputEvent(NodeProcessor& owner) noexcept
				: InputEvent(owner, nullptr)
			{
			}
			void operator<<(float value) noexcept final {}
		};

		struct OutputEvent : Output
		{
			explicit OutputEvent(NodeProcessor& owner, InputEvent* dest) noexcept
				: Output(owner)
			{
				dest ? Destination = std::make_shared<InputEvent>(*dest)
					: Destination = std::make_shared<DummyInputEvent>(owner);
			}

			inline void operator<<(float value) const noexcept
			{
				(*Destination) << value;
			}

			// OutputEvent should always have destination Input to call
			std::shared_ptr<InputEvent> Destination; // TODO: should be replaced by reference?
		};


		InputEvent& AddInEvent( /* Type */ Identifier id, InputEvent::TEvent function = nullptr)
		{
			const auto& [element, inserted] = InEvs.try_emplace(id, *this, function);
			AL_CORE_ASSERT(inserted);
			return element->second;
		}

		OutputEvent& AddOutEvent(/* Type */ Identifier id, InputEvent* destination = nullptr)
		{
			const auto& [element, inserted] = OutEvs.try_emplace(id, *this, destination);
			AL_CORE_ASSERT(inserted);
			return element->second;
		}

		choc::value::ValueView& AddInStream(/* Type */Identifier id, const choc::value::ValueView* source = nullptr)
		{
			const auto& [element, inserted] = Ins.try_emplace(id);
			if (source)
				element->second = *source;

			AL_CORE_ASSERT(inserted);
			return element->second;
		}

		template<typename T>
		choc::value::ValueView& AddOutStream(/* Type */ Identifier id, T& memberVariable)
		{
			// TODO: add overload to refer to "external" value (node's member variable)
			const auto& [element, inserted] = Outs.try_emplace(id, choc::value::ValueView(choc::value::Type::createPrimitive<T>(), &memberVariable, nullptr));
			
			AL_CORE_ASSERT(inserted);
			return element->second;
		}

		virtual void Init() {}
		virtual void Process() {}

		std::unordered_map<Identifier, InputEvent> InEvs;
		std::unordered_map<Identifier, OutputEvent> OutEvs;

		std::unordered_map<Identifier, choc::value::ValueView> Ins;
		std::unordered_map<Identifier, choc::value::ValueView> Outs;

		//? TEMP. If nothing is connected to an input, need to initialize it with owned default value,
		//?		 storing them like this for now
		std::vector<std::shared_ptr<StreamWriter>> DefaultValuePlugs;


		choc::value::ValueView& InValue(const Identifier& id) { return Ins.at(id); }
		choc::value::ValueView& OutValue(const Identifier& id) { return Outs.at(id); }
		InputEvent& InEvent(const Identifier& id) { return InEvs.at(id); }
		OutputEvent& OutEvent(const Identifier& id) { return OutEvs.at(id); }
	};

	//==============================================================================
	/// StreamWriter
	struct StreamWriter : public NodeProcessor
	{
		template<typename T>
		explicit StreamWriter(choc::value::ValueView& destination, T&& externalObjectOrDefaultValue, Identifier destinationID, UUID id = UUID()) noexcept
			: NodeProcessor("Stream Writer", id)
			, DestinationID(destinationID)
			, outV(std::move(externalObjectOrDefaultValue))
			, DestinationV(destination)
		{
			DestinationV = outV;
		}

		NodeProcessor* MakeEmptyCopy() override { AL_CORE_ASSERT(false, "Must not create copies of StreamWriter"); return nullptr; }

		void operator<<(float value) noexcept
		{
			*static_cast<float*>(outV.getRawData()) = value;
		}

		template<typename T>
		void operator<<(T value) noexcept
		{
			*(T*)outV.getRawData() = value;
		}

		template<>
		void operator<<(const choc::value::ValueView& value) noexcept
		{
			outV = value;
		}

		template<>
		void operator<<(const choc::value::ValueView value) noexcept
		{
			outV = value;
		}

		// TODO: Stream Writer if used to write from Graph's Input can refer to an external variable.
		//		This would be useful to have a direct connection between the Graph and a wrapper object.
		//		Also passing Graph Input Arrays and other heavy types by copy is not very efficient
		//std::shared_ptr<OutputValue> out;

		Identifier DestinationID;
		choc::value::Value outV;
		choc::value::ValueView& DestinationV;
	};

<<<<<<< HEAD
}
=======
} // namespace Hazel::SoundGraph
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

#undef LOG_DBG_MESSAGES
#undef DBG
