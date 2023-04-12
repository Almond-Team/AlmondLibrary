#pragma once

#include <stdint.h>
#include <type_traits>

// NOTE(Peter): This is template magic that allows us to simply add an enum value called "ScopedBitmaskMark" to a scoped enum
//				or a value called "BitmaskMark" to an unscoped enum in order to add support for bit manipulation operations.
//				This was directly inspired by EnTT's "_entt_enum_as_bitmask" system, but I added support for scoped enums myself.
//				I initially wrote this for Fusion, and I'll update this system in Hazel as I make improvements to it in Fusion.
//				
//				You can see an example usage below:
/*

enum class EMyEnum
{
	A = BIT(0),
	B = BIT(1),
	C = BIT(2),
	ScopedBitmaskMark
};

EMyEnum Value = EMyEnum::A | EMyEnum::B;

*/

// One flaw with this system is the fact that we can't check for a flag being set like this: if (Value & EMyEnum::C)
// Instead we have to do: if ((Value & EMyEnum::C) != 0) explicitly. I'll try to work out this issue at some point.

namespace Hazel {

	template<typename TEnum>
	inline constexpr bool IsScopedEnumV = std::conjunction_v<std::is_enum<TEnum>, std::negation<std::is_convertible<TEnum, int>>>;

	template <typename TEnum>
	struct IsScopedEnum : std::bool_constant<IsScopedEnumV<TEnum>> {};

	template<typename TEnum, typename = void>
	struct ScopedEnumBitmask : std::false_type {};

	template<typename TEnum>
	struct ScopedEnumBitmask<TEnum, std::void_t<decltype(TEnum::ScopedBitmaskMark)>> : IsScopedEnum<TEnum> {};

	template<typename TEnum>
	inline constexpr bool ScopedEnumBitmaskV = ScopedEnumBitmask<TEnum>::value;

	template<typename TEnum, typename = void>
	struct EnumBitmask : std::false_type {};

	template<typename TEnum>
	struct EnumBitmask<TEnum, std::void_t<decltype(TEnum::BitmaskMark)>> : std::is_enum<TEnum> {};

	template <typename TEnum>
	inline constexpr bool EnumBitmaskV = EnumBitmask<TEnum>::value;

	template<typename TEnum>
	inline constexpr bool EnumBitmaskEnabled = ScopedEnumBitmaskV<TEnum> || EnumBitmaskV<TEnum>;
}

template<typename TEnum>
constexpr std::enable_if_t<Hazel::EnumBitmaskEnabled<TEnum>, TEnum> operator|(const TEnum InLHS, const TEnum InRHS) noexcept
{
	return static_cast<TEnum>(static_cast<std::underlying_type_t<TEnum>>(InLHS) | static_cast<std::underlying_type_t<TEnum>>(InRHS));
}

template <typename TEnum>
constexpr std::enable_if_t<Hazel::EnumBitmaskEnabled<TEnum>, TEnum> operator&(const TEnum InLHS, const TEnum InRHS) noexcept
{
	return static_cast<TEnum>(static_cast<std::underlying_type_t<TEnum>>(InLHS) & static_cast<std::underlying_type_t<TEnum>>(InRHS));
}

template <typename TEnum>
constexpr std::enable_if_t<Hazel::EnumBitmaskEnabled<TEnum>, bool> operator!=(const TEnum InLHS, const std::underlying_type_t<TEnum> InRHS) noexcept
{
	return static_cast<std::underlying_type_t<TEnum>>(InLHS) != InRHS;
}

template <typename TEnum>
constexpr std::enable_if_t<Hazel::EnumBitmaskEnabled<TEnum>, TEnum> operator^(const TEnum InLHS, const TEnum InRHS) noexcept
{
	return static_cast<TEnum>(static_cast<std::underlying_type_t<TEnum>>(InLHS) ^ static_cast<std::underlying_type_t<TEnum>>(InRHS));
}

template <typename TEnum>
constexpr std::enable_if_t<Hazel::EnumBitmaskEnabled<TEnum>, TEnum> operator~(const TEnum InValue) noexcept
{
	return static_cast<TEnum>(~static_cast<std::underlying_type_t<TEnum>>(InValue));
}

template <typename TEnum>
constexpr std::enable_if_t<Hazel::EnumBitmaskEnabled<TEnum>, bool> operator!(const TEnum InValue) noexcept
{
	return !static_cast<std::underlying_type_t<TEnum>>(InValue);
}

template <typename TEnum>
constexpr std::enable_if_t<Hazel::EnumBitmaskEnabled<TEnum>, TEnum&> operator|=(TEnum& InLHS, const TEnum& InRHS) noexcept
{
	InLHS = InLHS | InRHS;
	return InLHS;
}

template <typename TEnum>
constexpr std::enable_if_t<Hazel::EnumBitmaskEnabled<TEnum>, TEnum&> operator&=(TEnum& InLHS, const TEnum& InRHS) noexcept
{
	InLHS = InLHS & InRHS;
	return InLHS;
}

template <typename TEnum>
constexpr std::enable_if_t<Hazel::EnumBitmaskEnabled<TEnum>, TEnum&> operator^=(TEnum& InLHS, const TEnum& InRHS) noexcept
{
	InLHS = InLHS ^ InRHS;
	return InLHS;
}
