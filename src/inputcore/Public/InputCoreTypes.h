// Copyright (c) 2026 ath engine team
#pragma once

#include "HAL/Platform.h"

namespace ath
{
	// Stable numeric ids: they are stored in input binding files and in replay streams, so values are never reused.
	enum EKeyId : uint16
	{
		KEY_NONE = 0,
		KEY_W = 1, KEY_A, KEY_S, KEY_D, KEY_Q, KEY_E, KEY_R, KEY_F, KEY_C, KEY_V,
		KEY_SPACE = 20, KEY_LSHIFT, KEY_LCTRL, KEY_LALT, KEY_TAB, KEY_ESCAPE, KEY_ENTER,
		KEY_MOUSE_LEFT = 40, KEY_MOUSE_RIGHT, KEY_MOUSE_MIDDLE, KEY_MOUSE_X, KEY_MOUSE_Y, KEY_MOUSE_WHEEL,
		KEY_PAD_LSTICK_X = 60, KEY_PAD_LSTICK_Y, KEY_PAD_RSTICK_X, KEY_PAD_RSTICK_Y, KEY_PAD_LTRIGGER, KEY_PAD_RTRIGGER,
		KEY_PAD_A = 70, KEY_PAD_B, KEY_PAD_X, KEY_PAD_Y,
		KEY_COUNT = 96,
	};

	struct FKey
	{
		uint16 Id = KEY_NONE;

		[[nodiscard]] bool IsValid() const { return Id != KEY_NONE && Id < KEY_COUNT; }
		[[nodiscard]] bool IsAxis() const { return (Id >= KEY_MOUSE_X && Id <= KEY_MOUSE_WHEEL) || (Id >= KEY_PAD_LSTICK_X && Id <= KEY_PAD_RTRIGGER); }
		[[nodiscard]] bool IsMouse() const { return Id >= KEY_MOUSE_LEFT && Id <= KEY_MOUSE_WHEEL; }
		[[nodiscard]] bool IsGamepad() const { return Id >= KEY_PAD_LSTICK_X && Id <= KEY_PAD_Y; }
		friend bool operator==(FKey A, FKey B) { return A.Id == B.Id; }
	};

	enum class EInputEventType : uint8
	{
		Pressed,
		Released,
		Repeat,
		Axis,
	};

	struct FInputEvent
	{
		FKey Key;
		EInputEventType Type = EInputEventType::Pressed;
		float Value = 0.f;
		uint64 TimestampMs = 0;
		uint8 ControllerId = 0;
	};

	// Gamepad stick values inside the dead zone are reported as exactly zero; outside it the remaining
	// range is rescaled so that the output still spans [0, 1].
	[[nodiscard]] float ApplyDeadZone(float Raw, float DeadZone);

	[[nodiscard]] FKey FindKeyByName(const char* Name);
	[[nodiscard]] const char* GetKeyName(FKey Key);
	[[nodiscard]] uint32 GetRegisteredKeyCount();

	// Copies registered ids (ascending) into Out and returns how many fit; used by the binding editor.
	[[nodiscard]] uint32 CopyRegisteredKeyIds(uint16* Out, uint32 Capacity);

	// Radial variant for stick pairs: rescales the vector as a whole so diagonals keep their direction.
	void ApplyRadialDeadZone(float& X, float& Y, float DeadZone);
}
