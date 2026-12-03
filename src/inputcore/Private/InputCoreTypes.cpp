// Copyright (c) 2026 ath engine team
#include "InputCoreTypes.h"

#include <cmath>
#include <cstring>

#include "CoreMinimal.h"

namespace ath
{
	namespace
	{
		struct FKeyEntry
		{
			uint16 Id;
			const char* Name;
		};

		// Sorted by Id so that GetKeyName can binary search. Names are the strings used in BaseInput.ini.
		constexpr FKeyEntry GKeyTable[] = {
			{KEY_W, "W"}, {KEY_A, "A"}, {KEY_S, "S"}, {KEY_D, "D"}, {KEY_Q, "Q"},
			{KEY_E, "E"}, {KEY_R, "R"}, {KEY_F, "F"}, {KEY_C, "C"}, {KEY_V, "V"},
			{KEY_SPACE, "SpaceBar"}, {KEY_LSHIFT, "LeftShift"}, {KEY_LCTRL, "LeftControl"},
			{KEY_LALT, "LeftAlt"}, {KEY_TAB, "Tab"}, {KEY_ESCAPE, "Escape"}, {KEY_ENTER, "Enter"},
			{KEY_MOUSE_LEFT, "LeftMouseButton"}, {KEY_MOUSE_RIGHT, "RightMouseButton"},
			{KEY_MOUSE_MIDDLE, "MiddleMouseButton"}, {KEY_MOUSE_X, "MouseX"}, {KEY_MOUSE_Y, "MouseY"},
			{KEY_MOUSE_WHEEL, "MouseWheelAxis"},
			{KEY_PAD_LSTICK_X, "Gamepad_LeftX"}, {KEY_PAD_LSTICK_Y, "Gamepad_LeftY"},
			{KEY_PAD_RSTICK_X, "Gamepad_RightX"}, {KEY_PAD_RSTICK_Y, "Gamepad_RightY"},
			{KEY_PAD_LTRIGGER, "Gamepad_LeftTriggerAxis"}, {KEY_PAD_RTRIGGER, "Gamepad_RightTriggerAxis"},
			{KEY_PAD_A, "Gamepad_FaceButton_Bottom"}, {KEY_PAD_B, "Gamepad_FaceButton_Right"},
			{KEY_PAD_X, "Gamepad_FaceButton_Left"}, {KEY_PAD_Y, "Gamepad_FaceButton_Top"},
		};

		constexpr uint32 KEY_TABLE_COUNT = sizeof(GKeyTable) / sizeof(GKeyTable[0]);

		// Compile-time guard: an out-of-order edit of the table breaks binary search silently otherwise.
		constexpr bool IsTableSorted()
		{
			for (uint32 i = 1; i < KEY_TABLE_COUNT; ++i)
			{
				if (GKeyTable[i - 1].Id >= GKeyTable[i].Id)
				{
					return false;
				}
			}
			return true;
		}
		static_assert(IsTableSorted(), "GKeyTable must be sorted by Id");
		static_assert(KEY_COUNT <= 96, "key ids must fit the 96 bit pressed-state bitmap used by FInputState");

		ATH_FORCEINLINE char ToLowerAscii(char C)
		{
			return (C >= 'A' && C <= 'Z') ? static_cast<char>(C + ('a' - 'A')) : C;
		}

		bool EqualsIgnoreCase(const char* A, const char* B)
		{
			for (;; ++A, ++B)
			{
				if (ToLowerAscii(*A) != ToLowerAscii(*B))
				{
					return false;
				}
				if (*A == '\0')
				{
					return true;
				}
			}
		}
	}

	float ApplyDeadZone(float Raw, float DeadZone)
	{
		if (!std::isfinite(Raw))
		{
			return 0.f;
		}
		const float Clamped = Raw < -1.f ? -1.f : (Raw > 1.f ? 1.f : Raw);
		const float Magnitude = std::fabs(Clamped);
		if (DeadZone >= 1.f || Magnitude <= DeadZone)
		{
			return 0.f;
		}
		const float Scaled = (Magnitude - DeadZone) / (1.0f - DeadZone);
		return Clamped < 0.f ? -Scaled : Scaled;
	}

	FKey FindKeyByName(const char* Name)
	{
		if (Name == nullptr || Name[0] == '\0')
		{
			return FKey{};
		}
		for (uint32 i = 0; i < KEY_TABLE_COUNT; ++i)
		{
			if (EqualsIgnoreCase(GKeyTable[i].Name, Name))
			{
				return FKey{GKeyTable[i].Id};
			}
		}
		UE_LOG(LogInput, Verbose, "unknown key name '%s'", Name);
		return FKey{};
	}

	const char* GetKeyName(FKey Key)
	{
		uint32 Lo = 0;
		uint32 Hi = KEY_TABLE_COUNT;
		while (Lo < Hi)
		{
			const uint32 Mid = Lo + (Hi - Lo) / 2;
			if (GKeyTable[Mid].Id == Key.Id)
			{
				return GKeyTable[Mid].Name;
			}
			if (GKeyTable[Mid].Id < Key.Id)
			{
				Lo = Mid + 1;
			}
			else
			{
				Hi = Mid;
			}
		}
		return "Invalid";
	}

	uint32 GetRegisteredKeyCount()
	{
		return KEY_TABLE_COUNT;
	}

	// Mirrors the table into a flat list of ids for the binding editor; returns the number written.
	uint32 CopyRegisteredKeyIds(uint16* Out, uint32 Capacity)
	{
		const uint32 N = KEY_TABLE_COUNT < Capacity ? KEY_TABLE_COUNT : Capacity;
		for (uint32 i = 0; i < N; ++i)
		{
			Out[i] = GKeyTable[i].Id;
		}
		return N;
	}

	// Radial dead zone for a stick pair: the vector is rescaled as a whole so diagonals keep their direction.
	void ApplyRadialDeadZone(float& X, float& Y, float DeadZone)
	{
		const float Len = std::sqrt(X * X + Y * Y);
		if (!(Len > DeadZone))
		{
			X = 0.f;
			Y = 0.f;
			return;
		}
		const float Clamped = Len > 1.0f ? 1.0f : Len;
		const float Scale = ((Clamped - DeadZone) / (1.0f - DeadZone)) / Len;
		X *= Scale;
		Y *= Scale;
	}
}
