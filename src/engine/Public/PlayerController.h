// Copyright (c) 2026 ath engine team
#pragma once

#include "CharacterMovementComponent.h"
#include "InputCoreTypes.h"
#include "Level.h"

namespace ath
{
	enum class EInputAction : uint8
	{
		MoveForward,
		MoveRight,
		LookYaw,
		LookPitch,
		Jump,
		Crouch,
		Fire,
		Interact,
		Count,
	};

	struct FInputBinding
	{
		FKey Key;
		EInputAction Action = EInputAction::MoveForward;
		float Scale = 1.0f;
	};

	// Translates raw input events into character movement and view rotation. One controller per local
	// player; remote players are driven by replicated input packets that arrive as the same FInputEvent.
	class APlayerController : public AActor
	{
	public:
		static constexpr uint32 MAX_BINDINGS = 128;
		static constexpr float DEFAULT_SENSITIVITY = 0.12f;
		static constexpr float MAX_PITCH_DEGREES = 89.0f;

		[[nodiscard]] ERESULT AddBinding(const FInputBinding& Binding);
		void ClearBindings() { Bindings.Empty(); }
		// Removes every binding of the key and returns how many were dropped; used when the user rebinds a key.
		uint32 RemoveBindingsForKey(FKey Key);
		[[nodiscard]] uint32 GetBindingCount() const { return static_cast<uint32>(Bindings.Num()); }
		void LoadDefaultBindings();

		void Possess(AActor* Pawn, UCharacterMovementComponent* Movement);
		void Unpossess();
		void ProcessInput(const FInputEvent& Event);
		void Tick(float DeltaSeconds) override;

		[[nodiscard]] AActor* GetPawn() const { return Pawn; }
		[[nodiscard]] float GetViewYaw() const { return ViewYaw; }
		[[nodiscard]] float GetViewPitch() const { return ViewPitch; }
		[[nodiscard]] bool IsActionDown(EInputAction Action) const { return ActionValue[static_cast<uint8>(Action)] != 0.f; }
		[[nodiscard]] uint32 GetPlayerId() const { return PlayerId; }
		void SetPlayerId(uint32 Id) { PlayerId = Id; }
		void SetSensitivity(float S) { Sensitivity = S; }
		[[nodiscard]] float GetDeadZone() const { return DeadZone; }

	private:
		void ApplyAction(EInputAction Action, float Value);

		TArray<FInputBinding> Bindings;
		AActor* Pawn = nullptr;
		UCharacterMovementComponent* Movement = nullptr;
		float ActionValue[static_cast<uint8>(EInputAction::Count)] = {};
		float ViewYaw = 0.f;
		float ViewPitch = 0.f;
		float Sensitivity = DEFAULT_SENSITIVITY;
		float DeadZone = 0.18f;
		uint32 PlayerId = 0;
	};
}
