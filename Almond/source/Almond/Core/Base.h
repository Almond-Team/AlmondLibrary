#pragma once

#include <memory>
#include "Ref.h"

namespace Almond
{
	void InitializeCore();
	void ShutdownCore();
}

#ifndef AL_PLATFORM_WINDOWS
	#error Almond only supports Windows!
#endif

#define BIT(x) (1u << x)

#define AL_BIND_EVENT_FN(fn) std::bind(&##fn, this, std::placeholders::_1)

namespace Almond
{
	// Pointer wrappers
	template<typename T>
	using Scope = std::unique_ptr<T>;
	template<typename T, typename ... Args>
	constexpr Scope<T> CreateScope(Args&& ... args)
	{
		return std::make_unique<T>(std::forward<Args>(args)...);
	}

	using byte = uint8_t;

	// Decide if a template is complete type
	template <class T, std::size_t = sizeof(T)>
	std::true_type IsCompleteImpl(T*);
	std::false_type IsCompleteImpl(...);

	template <class T>
	using IsCompleteType = decltype(IsCompleteImpl(std::declval<T*>()));

	/** A simple wrapper for std::atomic_flag to avoid confusing
		function names usage. The object owning it can still be
		default copyable, but the copied flag is going to be reset.
	*/
	struct AtomicFlag
	{
		void SetDirty() { flag.clear(); }
		bool CheckAndResetIfDirty() { return !flag.test_and_set(); }

		explicit AtomicFlag() noexcept { flag.test_and_set(); }
		AtomicFlag(const AtomicFlag&) noexcept {}
		AtomicFlag& operator=(const AtomicFlag&) noexcept { return *this; }
		AtomicFlag(AtomicFlag&&) noexcept {};
		AtomicFlag& operator=(AtomicFlag&&) noexcept { return *this; }

	private:
		std::atomic_flag flag;
	};

	struct Flag
	{
		void SetDirty() noexcept { flag = true; }
		bool CheckAndResetIfDirty() noexcept
		{
			if (flag)	return !(flag = !flag);
			else		return false;
		}

		[[nodiscard]] bool IsDirty() const noexcept { return flag; }

	private:
		bool flag = false;
	};
}

#include "Almond/Core/Logger/Log.h"
#include "Almond/Core/Logger/Assert.h"
