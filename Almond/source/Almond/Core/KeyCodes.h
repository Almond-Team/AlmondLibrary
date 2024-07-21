#pragma once

#include <ostream>

namespace Almond
{
	typedef enum class KeyCode : uint16_t
	{
		// From glfw3.h
		Space = 32,
		Apostrophe = 39, /* ' */
		Comma = 44, /* , */
		Minus = 45, /* - */
		Period = 46, /* . */
		Slash = 47, /* / */

		D0 = 48, /* 0 */
		D1 = 49, /* 1 */
		D2 = 50, /* 2 */
		D3 = 51, /* 3 */
		D4 = 52, /* 4 */
		D5 = 53, /* 5 */
		D6 = 54, /* 6 */
		D7 = 55, /* 7 */
		D8 = 56, /* 8 */
		D9 = 57, /* 9 */

		Semicolon = 59, /* ; */
		Equal = 61, /* = */

		A = 65,
		B = 66,
		C = 67,
		D = 68,
		E = 69,
		F = 70,
		G = 71,
		H = 72,
		I = 73,
		J = 74,
		K = 75,
		L = 76,
		M = 77,
		N = 78,
		O = 79,
		P = 80,
		Q = 81,
		R = 82,
		S = 83,
		T = 84,
		U = 85,
		V = 86,
		W = 87,
		X = 88,
		Y = 89,
		Z = 90,

		LeftBracket = 91,  /* [ */
		Backslash = 92,  /* \ */
		RightBracket = 93,  /* ] */
		GraveAccent = 96,  /* ` */

		World1 = 161, /* non-US #1 */
		World2 = 162, /* non-US #2 */

		/* Function keys */
		Escape = 256,
		Enter = 257,
		Tab = 258,
		Backspace = 259,
		Insert = 260,
		Delete = 261,
		Right = 262,
		Left = 263,
		Down = 264,
		Up = 265,
		PageUp = 266,
		PageDown = 267,
		Home = 268,
		End = 269,
		CapsLock = 280,
		ScrollLock = 281,
		NumLock = 282,
		PrintScreen = 283,
		Pause = 284,
		F1 = 290,
		F2 = 291,
		F3 = 292,
		F4 = 293,
		F5 = 294,
		F6 = 295,
		F7 = 296,
		F8 = 297,
		F9 = 298,
		F10 = 299,
		F11 = 300,
		F12 = 301,
		F13 = 302,
		F14 = 303,
		F15 = 304,
		F16 = 305,
		F17 = 306,
		F18 = 307,
		F19 = 308,
		F20 = 309,
		F21 = 310,
		F22 = 311,
		F23 = 312,
		F24 = 313,
		F25 = 314,

		/* Keypad */
		KP0 = 320,
		KP1 = 321,
		KP2 = 322,
		KP3 = 323,
		KP4 = 324,
		KP5 = 325,
		KP6 = 326,
		KP7 = 327,
		KP8 = 328,
		KP9 = 329,
		KPDecimal = 330,
		KPDivide = 331,
		KPMultiply = 332,
		KPSubtract = 333,
		KPAdd = 334,
		KPEnter = 335,
		KPEqual = 336,

		LeftShift = 340,
		LeftControl = 341,
		LeftAlt = 342,
		LeftSuper = 343,
		RightShift = 344,
		RightControl = 345,
		RightAlt = 346,
		RightSuper = 347,
		Menu = 348
	} Key;

	enum class KeyState
	{
		None = -1,
		Pressed,
		Held,
		Released
	};

	enum class CursorMode
	{
		Normal = 0,
		Hidden = 1,
		Locked = 2
	};

	typedef enum class MouseButton : uint16_t
	{
		Button0 = 0,
		Button1 = 1,
		Button2 = 2,
		Button3 = 3,
		Button4 = 4,
		Button5 = 5,
		Left = Button0,
		Right = Button1,
		Middle = Button2
	} Button;


	inline std::ostream& operator<<(std::ostream& os, KeyCode keyCode)
	{
		os << static_cast<int32_t>(keyCode);
		return os;
	}

	inline std::ostream& operator<<(std::ostream& os, MouseButton button)
	{
		os << static_cast<int32_t>(button);
		return os;
	}
}

// From glfw3.h
#define AL_KEY_SPACE           ::Almond::Key::Space
#define AL_KEY_APOSTROPHE      ::Almond::Key::Apostrophe    /* ' */
#define AL_KEY_COMMA           ::Almond::Key::Comma         /* , */
#define AL_KEY_MINUS           ::Almond::Key::Minus         /* - */
#define AL_KEY_PERIOD          ::Almond::Key::Period        /* . */
#define AL_KEY_SLASH           ::Almond::Key::Slash         /* / */
#define AL_KEY_0               ::Almond::Key::D0
#define AL_KEY_1               ::Almond::Key::D1
#define AL_KEY_2               ::Almond::Key::D2
#define AL_KEY_3               ::Almond::Key::D3
#define AL_KEY_4               ::Almond::Key::D4
#define AL_KEY_5               ::Almond::Key::D5
#define AL_KEY_6               ::Almond::Key::D6
#define AL_KEY_7               ::Almond::Key::D7
#define AL_KEY_8               ::Almond::Key::D8
#define AL_KEY_9               ::Almond::Key::D9
#define AL_KEY_SEMICOLON       ::Almond::Key::Semicolon     /* ; */
#define AL_KEY_EQUAL           ::Almond::Key::Equal         /* = */
#define AL_KEY_A               ::Almond::Key::A
#define AL_KEY_B               ::Almond::Key::B
#define AL_KEY_C               ::Almond::Key::C
#define AL_KEY_D               ::Almond::Key::D
#define AL_KEY_E               ::Almond::Key::E
#define AL_KEY_F               ::Almond::Key::F
#define AL_KEY_G               ::Almond::Key::G
#define AL_KEY_H               ::Almond::Key::H
#define AL_KEY_I               ::Almond::Key::I
#define AL_KEY_J               ::Almond::Key::J
#define AL_KEY_K               ::Almond::Key::K
#define AL_KEY_L               ::Almond::Key::L
#define AL_KEY_M               ::Almond::Key::M
#define AL_KEY_N               ::Almond::Key::N
#define AL_KEY_O               ::Almond::Key::O
#define AL_KEY_P               ::Almond::Key::P
#define AL_KEY_Q               ::Almond::Key::Q
#define AL_KEY_R               ::Almond::Key::R
#define AL_KEY_S               ::Almond::Key::S
#define AL_KEY_T               ::Almond::Key::T
#define AL_KEY_U               ::Almond::Key::U
#define AL_KEY_V               ::Almond::Key::V
#define AL_KEY_W               ::Almond::Key::W
#define AL_KEY_X               ::Almond::Key::X
#define AL_KEY_Y               ::Almond::Key::Y
#define AL_KEY_Z               ::Almond::Key::Z
#define AL_KEY_LEFT_BRACKET    ::Almond::Key::LeftBracket   /* [ */
#define AL_KEY_BACKSLASH       ::Almond::Key::Backslash     /* \ */
#define AL_KEY_RIGHT_BRACKET   ::Almond::Key::RightBracket  /* ] */
#define AL_KEY_GRAVE_ACCENT    ::Almond::Key::GraveAccent   /* ` */
#define AL_KEY_WORLD_1         ::Almond::Key::World1        /* non-US #1 */
#define AL_KEY_WORLD_2         ::Almond::Key::World2        /* non-US #2 */

/* Function keys */
#define AL_KEY_ESCAPE          ::Almond::Key::Escape
#define AL_KEY_ENTER           ::Almond::Key::Enter
#define AL_KEY_TAB             ::Almond::Key::Tab
#define AL_KEY_BACKSPACE       ::Almond::Key::Backspace
#define AL_KEY_INSERT          ::Almond::Key::Insert
#define AL_KEY_DELETE          ::Almond::Key::Delete
#define AL_KEY_RIGHT           ::Almond::Key::Right
#define AL_KEY_LEFT            ::Almond::Key::Left
#define AL_KEY_DOWN            ::Almond::Key::Down
#define AL_KEY_UP              ::Almond::Key::Up
#define AL_KEY_PAGE_UP         ::Almond::Key::PageUp
#define AL_KEY_PAGE_DOWN       ::Almond::Key::PageDown
#define AL_KEY_HOME            ::Almond::Key::Home
#define AL_KEY_END             ::Almond::Key::End
#define AL_KEY_CAPS_LOCK       ::Almond::Key::CapsLock
#define AL_KEY_SCROLL_LOCK     ::Almond::Key::ScrollLock
#define AL_KEY_NUM_LOCK        ::Almond::Key::NumLock
#define AL_KEY_PRINT_SCREEN    ::Almond::Key::PrintScreen
#define AL_KEY_PAUSE           ::Almond::Key::Pause
#define AL_KEY_F1              ::Almond::Key::F1
#define AL_KEY_F2              ::Almond::Key::F2
#define AL_KEY_F3              ::Almond::Key::F3
#define AL_KEY_F4              ::Almond::Key::F4
#define AL_KEY_F5              ::Almond::Key::F5
#define AL_KEY_F6              ::Almond::Key::F6
#define AL_KEY_F7              ::Almond::Key::F7
#define AL_KEY_F8              ::Almond::Key::F8
#define AL_KEY_F9              ::Almond::Key::F9
#define AL_KEY_F10             ::Almond::Key::F10
#define AL_KEY_F11             ::Almond::Key::F11
#define AL_KEY_F12             ::Almond::Key::F12
#define AL_KEY_F13             ::Almond::Key::F13
#define AL_KEY_F14             ::Almond::Key::F14
#define AL_KEY_F15             ::Almond::Key::F15
#define AL_KEY_F16             ::Almond::Key::F16
#define AL_KEY_F17             ::Almond::Key::F17
#define AL_KEY_F18             ::Almond::Key::F18
#define AL_KEY_F19             ::Almond::Key::F19
#define AL_KEY_F20             ::Almond::Key::F20
#define AL_KEY_F21             ::Almond::Key::F21
#define AL_KEY_F22             ::Almond::Key::F22
#define AL_KEY_F23             ::Almond::Key::F23
#define AL_KEY_F24             ::Almond::Key::F24
#define AL_KEY_F25             ::Almond::Key::F25

/* Keypad */
#define AL_KEY_KP_0            ::Almond::Key::KP0
#define AL_KEY_KP_1            ::Almond::Key::KP1
#define AL_KEY_KP_2            ::Almond::Key::KP2
#define AL_KEY_KP_3            ::Almond::Key::KP3
#define AL_KEY_KP_4            ::Almond::Key::KP4
#define AL_KEY_KP_5            ::Almond::Key::KP5
#define AL_KEY_KP_6            ::Almond::Key::KP6
#define AL_KEY_KP_7            ::Almond::Key::KP7
#define AL_KEY_KP_8            ::Almond::Key::KP8
#define AL_KEY_KP_9            ::Almond::Key::KP9
#define AL_KEY_KP_DECIMAL      ::Almond::Key::KPDecimal
#define AL_KEY_KP_DIVIDE       ::Almond::Key::KPDivide
#define AL_KEY_KP_MULTIPLY     ::Almond::Key::KPMultiply
#define AL_KEY_KP_SUBTRACT     ::Almond::Key::KPSubtract
#define AL_KEY_KP_ADD          ::Almond::Key::KPAdd
#define AL_KEY_KP_ENTER        ::Almond::Key::KPEnter
#define AL_KEY_KP_EQUAL        ::Almond::Key::KPEqual

#define AL_KEY_LEFT_SHIFT      ::Almond::Key::LeftShift
#define AL_KEY_LEFT_CONTROL    ::Almond::Key::LeftControl
#define AL_KEY_LEFT_ALT        ::Almond::Key::LeftAlt
#define AL_KEY_LEFT_SUPER      ::Almond::Key::LeftSuper
#define AL_KEY_RIGHT_SHIFT     ::Almond::Key::RightShift
#define AL_KEY_RIGHT_CONTROL   ::Almond::Key::RightControl
#define AL_KEY_RIGHT_ALT       ::Almond::Key::RightAlt
#define AL_KEY_RIGHT_SUPER     ::Almond::Key::RightSuper
#define AL_KEY_MENU            ::Almond::Key::Menu

// Mouse
#define AL_MOUSE_BUTTON_LEFT    ::Almond::Button::Left
#define AL_MOUSE_BUTTON_RIGHT   ::Almond::Button::Right
#define AL_MOUSE_BUTTON_MIDDLE  ::Almond::Button::Middle
