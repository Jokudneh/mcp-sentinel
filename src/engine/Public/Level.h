// Copyright (c) 2026 ath engine team
#pragma once

#include "UObject/Object.h"
#include "PhysicsTypes.h"

namespace ath
{
	class ULevel;

	// Base of everything placed in a level. Location and Velocity are authoritative on the server and
	// interpolated on clients by the replication layer. Tick is skipped while bTickEnabled is false.
	class AActor : public UObject
	{
	public:
		FVec3 Location;
		FVec3 Velocity;
		float YawDegrees = 0.f;
		uint32 TeamId = 0xFFu;
		uint32 PhysBodyIndex = 0xFFFFFFFFu;
		bool bReplicates = false;
		bool bTickEnabled = true;

		virtual void BeginPlay() {}
		virtual void Tick(float DeltaSeconds) { (void)DeltaSeconds; }
		virtual void EndPlay() {}

		[[nodiscard]] ULevel* GetLevel() const { return OwningLevel; }
		[[nodiscard]] bool HasBegunPlay() const { return bBegunPlay; }
		[[nodiscard]] float DistanceSquaredTo(const FVec3& P) const { return (Location - P).LengthSquared(); }

	private:
		friend class ULevel;
		ULevel* OwningLevel = nullptr;
		bool bBegunPlay = false;
	};

	enum class ELevelState : uint8
	{
		Unloaded,
		Loading,
		Loaded,
		Visible,
	};

	// A level owns raw pointers to actors registered in GObjectTable; the table, not the level, controls
	// lifetime, so a level reports its actors through AddReferencedObjects to keep them reachable.
	// Transitions: Unloaded -> Loading -> Loaded -> Visible, and back down one step at a time.
	class ULevel : public UObject
	{
	public:
		static constexpr uint32 MAX_ACTORS = 65536;
		static constexpr uint32 TICK_ACTORS_PER_SLICE = 8192;

		[[nodiscard]] ERESULT AddActor(AActor* Actor);
		[[nodiscard]] ERESULT RemoveActor(AActor* Actor);
		[[nodiscard]] AActor* FindActorByName(const char* Name) const;
		[[nodiscard]] uint32 GetActorsInRadius(const FVec3& Center, float Radius, AActor** Out, uint32 MaxResults) const;

		[[nodiscard]] ERESULT SetState(ELevelState NewState);
		[[nodiscard]] ELevelState GetState() const { return State; }
		[[nodiscard]] bool IsVisible() const { return State == ELevelState::Visible; }

		void TickActors(float DeltaSeconds);
		[[nodiscard]] FAabb ComputeBounds() const;
		[[nodiscard]] uint32 GetActorCount() const { return static_cast<uint32>(Actors.Num()); }
		[[nodiscard]] AActor* GetActor(uint32 Index) const { return Index < GetActorCount() ? Actors[static_cast<int32>(Index)] : nullptr; }
		[[nodiscard]] const FString& GetPackageName() const { return PackageName; }
		void SetPackageName(const char* Name) { PackageName = FString(Name); }

		void AddReferencedObjects(TArray<UObject*>& OutRefs) const override;
		void BeginDestroy() override;

	private:
		TArray<AActor*> Actors;
		FString PackageName;
		ELevelState State = ELevelState::Unloaded;
		uint32 TickCursor = 0;
		uint32 PendingBeginPlay = 0;
	};
}
