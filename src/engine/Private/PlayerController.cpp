// Copyright (c) 2026 ath engine team
#include "PlayerController.h"

#include <cmath>

#include "CoreMinimal.h"
#include "Misc/AssertionMacros.h"

namespace ath
{
	namespace
	{
		constexpr float DEG_TO_RAD = 0.01745329252f;
		constexpr float TWO_PI_DEG = 360.0f;

		ATH_FORCEINLINE float WrapDegrees(float D)
		{
			D = std::fmod(D, TWO_PI_DEG);
			return D < 0.f ? D + TWO_PI_DEG : D;
		}
	}

	ERESULT APlayerController::AddBinding(const FInputBinding& Binding)
	{
		if (!Binding.Key.IsValid())
		{
			return ERESULT_INVALIDARG;
		}
		if (Bindings.Num() >= static_cast<int32>(MAX_BINDINGS))
		{
			return ERESULT_OVERFLOW;
		}
		for (const FInputBinding& Existing : Bindings)
		{
			if (Existing.Key == Binding.Key && Existing.Action == Binding.Action)
			{
				return ERESULT_BUSY;
			}
		}
		Bindings.Add(Binding);
		return ERESULT_OK;
	}

	uint32 APlayerController::RemoveBindingsForKey(FKey Key)
	{
		uint32 Removed = 0;
		for (int32 i = Bindings.Num() - 1; i >= 0; --i)
		{
			if (Bindings[i].Key == Key)
			{
				// Release any level the removed binding was holding, otherwise a held key would stay stuck.
				ActionValue[static_cast<uint8>(Bindings[i].Action)] = 0.f;
				Bindings.RemoveAt(i);
				++Removed;
			}
		}
		if (Removed != 0)
		{
			UE_LOG(LogInput, Verbose, "controller %u dropped %u bindings for key %s", PlayerId, Removed, GetKeyName(Key));
		}
		return Removed;
	}

	void APlayerController::LoadDefaultBindings()
	{
		struct FDefault { EKeyId Key; EInputAction Action; float Scale; };
		static constexpr FDefault Defaults[] = {
			{KEY_W, EInputAction::MoveForward, 1.f}, {KEY_S, EInputAction::MoveForward, -1.f},
			{KEY_D, EInputAction::MoveRight, 1.f}, {KEY_A, EInputAction::MoveRight, -1.f},
			{KEY_MOUSE_X, EInputAction::LookYaw, 1.f}, {KEY_MOUSE_Y, EInputAction::LookPitch, -1.f},
			{KEY_PAD_RSTICK_X, EInputAction::LookYaw, 3.2f}, {KEY_PAD_RSTICK_Y, EInputAction::LookPitch, -2.4f},
			{KEY_PAD_LSTICK_Y, EInputAction::MoveForward, 1.f}, {KEY_PAD_LSTICK_X, EInputAction::MoveRight, 1.f},
			{KEY_SPACE, EInputAction::Jump, 1.f}, {KEY_PAD_A, EInputAction::Jump, 1.f},
			{KEY_LCTRL, EInputAction::Crouch, 1.f}, {KEY_MOUSE_LEFT, EInputAction::Fire, 1.f},
			{KEY_PAD_RTRIGGER, EInputAction::Fire, 1.f}, {KEY_E, EInputAction::Interact, 1.f},
		};
		Bindings.Empty();
		for (const FDefault& D : Defaults)
		{
			verify(Succeeded(AddBinding(FInputBinding{FKey{D.Key}, D.Action, D.Scale})));
		}
	}

	void APlayerController::Possess(AActor* InPawn, UCharacterMovementComponent* InMovement)
	{
		check(InPawn != nullptr && InMovement != nullptr);
		Unpossess();
		Pawn = InPawn;
		Movement = InMovement;
		ViewYaw = InPawn->YawDegrees;
		ViewPitch = 0.f;
		UE_LOG(LogInput, Log, "controller %u possessed %s", PlayerId, *InPawn->GetName());
	}

	void APlayerController::Unpossess()
	{
		for (float& V : ActionValue)
		{
			V = 0.f;
		}
		Pawn = nullptr;
		Movement = nullptr;
	}

	void APlayerController::ApplyAction(EInputAction Action, float Value)
	{
		ActionValue[static_cast<uint8>(Action)] = Value;
	}

	void APlayerController::ProcessInput(const FInputEvent& Event)
	{
		for (const FInputBinding& B : Bindings)
		{
			if (!(B.Key == Event.Key))
			{
				continue;
			}
			float Raw = 0.f;
			switch (Event.Type)
			{
			case EInputEventType::Pressed:
			case EInputEventType::Repeat:
				Raw = 1.f;
				break;
			case EInputEventType::Released:
				Raw = 0.f;
				break;
			case EInputEventType::Axis:
				Raw = Event.Key.IsGamepad() ? ApplyDeadZone(Event.Value, DeadZone) : Event.Value;
				break;
			}
			// Mouse axes are deltas and accumulate until the next Tick consumes them; everything else is a level.
			if (Event.Key.Id == KEY_MOUSE_X || Event.Key.Id == KEY_MOUSE_Y)
			{
				ActionValue[static_cast<uint8>(B.Action)] += Raw * B.Scale;
			}
			else
			{
				ApplyAction(B.Action, Raw * B.Scale);
			}
		}
	}

	void APlayerController::Tick(float DeltaSeconds)
	{
		if (Pawn == nullptr || Movement == nullptr)
		{
			return;
		}
		const float YawDelta = ActionValue[static_cast<uint8>(EInputAction::LookYaw)] * Sensitivity;
		const float PitchDelta = ActionValue[static_cast<uint8>(EInputAction::LookPitch)] * Sensitivity;
		ViewYaw = WrapDegrees(ViewYaw + YawDelta);
		ViewPitch += PitchDelta;
		ViewPitch = ViewPitch > MAX_PITCH_DEGREES ? MAX_PITCH_DEGREES : (ViewPitch < -MAX_PITCH_DEGREES ? -MAX_PITCH_DEGREES : ViewPitch);
		// Mouse look is per-event delta, so consume it; stick look is continuous and is scaled by the frame time.
		ActionValue[static_cast<uint8>(EInputAction::LookYaw)] = 0.f;
		ActionValue[static_cast<uint8>(EInputAction::LookPitch)] = 0.f;
		(void)DeltaSeconds;

		Pawn->YawDegrees = ViewYaw;
		const float Yaw = ViewYaw * DEG_TO_RAD;
		const FVec3 Forward{std::sin(Yaw), 0.f, std::cos(Yaw), 0.f};
		const FVec3 Right{std::cos(Yaw), 0.f, -std::sin(Yaw), 0.f};
		const float Fwd = ActionValue[static_cast<uint8>(EInputAction::MoveForward)];
		const float Rgt = ActionValue[static_cast<uint8>(EInputAction::MoveRight)];
		Movement->AddInputVector(Forward, Fwd);
		Movement->AddInputVector(Right, Rgt);

		if (ActionValue[static_cast<uint8>(EInputAction::Jump)] > 0.f)
		{
			Movement->Jump();
		}
		else
		{
			Movement->StopJumping();
		}
	}
}
