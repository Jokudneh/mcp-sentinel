// Copyright (c) 2026 ath engine team
#pragma once

#include "CharacterMovementComponent.h"
#include "Level.h"
#include "PhysScene.h"

namespace ath
{
	class AGameMode;

	// Tick groups run in this order every frame. Anything that reads physics results belongs in PostPhysics.
	enum class ETickGroup : uint8
	{
		PrePhysics,
		DuringPhysics,
		PostPhysics,
		PostUpdateWork,
		Count,
	};

	struct FWorldStats
	{
		uint64 FramesTicked = 0;
		uint32 ActorsSpawned = 0;
		uint32 ActorsDestroyed = 0;
		uint32 LevelsLoaded = 0;
		double LastTickMs = 0.0;
	};

	// Owns levels and the physics scene. Spawn/destroy requests made during a tick are queued and applied
	// between frames so iteration over a level's actor list is never invalidated.
	class UWorld : public UObject
	{
	public:
		static constexpr uint32 MAX_STREAMING_LEVELS = 64;
		static constexpr float MAX_TIME_DILATION = 20.0f;
		static constexpr float MIN_TIME_DILATION = 0.0001f;

		UWorld();
		~UWorld() override;

		[[nodiscard]] ERESULT SetPersistentLevel(ULevel* Level);
		[[nodiscard]] ERESULT AddStreamingLevel(ULevel* Level);
		[[nodiscard]] ULevel* GetPersistentLevel() const { return Persistent; }
		[[nodiscard]] uint32 GetStreamingLevelCount() const { return static_cast<uint32>(Streaming.Num()); }

		[[nodiscard]] ERESULT SpawnActor(const char* Name, const FVec3& Location, AActor*& OutActor);
		void DestroyActor(AActor* Actor);

		void Tick(float DeltaSeconds);
		void SetTimeDilation(float Dilation);
		void SetPaused(bool bInPaused) { bPaused = bInPaused; }

		// Replaces the reference scene; the world takes ownership and deletes the previous one.
		void SetPhysicsScene(IPhysScene* Scene);
		[[nodiscard]] IPhysScene* GetPhysicsScene() const { return Physics; }

		void SetGameMode(AGameMode* Mode) { GameMode = Mode; }
		[[nodiscard]] AGameMode* GetGameMode() const { return GameMode; }

		[[nodiscard]] double GetTimeSeconds() const { return TimeSeconds; }
		[[nodiscard]] double GetUnpausedTimeSeconds() const { return UnpausedSeconds; }
		[[nodiscard]] float GetTimeDilation() const { return TimeDilation; }
		[[nodiscard]] bool IsPaused() const { return bPaused; }
		[[nodiscard]] const FWorldStats& GetStats() const { return Stats; }

		void AddReferencedObjects(TArray<UObject*>& OutRefs) const override;

	private:
		void FlushPendingDestroys();
		void TickLevels(float Dt);

		ULevel* Persistent = nullptr;
		TArray<ULevel*> Streaming;
		TArray<AActor*> PendingDestroy;
		IPhysScene* Physics = nullptr;
		AGameMode* GameMode = nullptr;
		FWorldStats Stats;
		double TimeSeconds = 0.0;
		double UnpausedSeconds = 0.0;
		float TimeDilation = 1.0f;
		bool bPaused = false;
		bool bTicking = false;
	};
}
