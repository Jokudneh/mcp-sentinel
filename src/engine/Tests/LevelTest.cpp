// Copyright (c) 2026 ath engine team
#include "TestAssert.h"

#include "CoreMinimal.h"
#include "EngineLoop.h"
#include "GameMode.h"
#include "Level.h"
#include "PlayerController.h"
#include "World.h"

using namespace ath;

namespace
{
	AActor* MakeActor(const char* Name, float X, float Y, float Z)
	{
		AActor* A = NewObject<AActor>(Name);
		A->Location = FVec3{X, Y, Z, 0.f};
		return A;
	}

	struct FCountingActor : public AActor
	{
		int BeginCount = 0;
		int EndCount = 0;
		int TickCount = 0;
		float LastDelta = 0.f;
		void BeginPlay() override { ++BeginCount; }
		void EndPlay() override { ++EndCount; }
		void Tick(float Dt) override { ++TickCount; LastDelta = Dt; }
	};

	void TestLevelStateMachine()
	{
		ULevel* Level = NewObject<ULevel>("L0");
		EXPECT_EQ(Level->GetState(), ELevelState::Unloaded);
		EXPECT_EQ(Level->SetState(ELevelState::Visible), ERESULT_INVALIDARG);
		EXPECT_EQ(Level->SetState(ELevelState::Loading), ERESULT_OK);
		EXPECT_EQ(Level->SetState(ELevelState::Loaded), ERESULT_OK);
		EXPECT_FALSE(Level->IsVisible());
		EXPECT_EQ(Level->SetState(ELevelState::Visible), ERESULT_OK);
		EXPECT_TRUE(Level->IsVisible());
		EXPECT_EQ(Level->SetState(ELevelState::Visible), ERESULT_OK);
		EXPECT_EQ(Level->SetState(ELevelState::Unloaded), ERESULT_INVALIDARG);
	}

	void TestAddRemoveActors()
	{
		ULevel* Level = NewObject<ULevel>("L1");
		AActor* A = MakeActor("a", 0, 0, 0);
		AActor* B = MakeActor("b", 100, 0, 0);
		EXPECT_EQ(Level->AddActor(A), ERESULT_OK);
		EXPECT_EQ(Level->AddActor(B), ERESULT_OK);
		EXPECT_EQ(Level->AddActor(A), ERESULT_BUSY);
		EXPECT_EQ(Level->AddActor(nullptr), ERESULT_INVALIDARG);
		EXPECT_EQ(Level->GetActorCount(), 2u);
		EXPECT_TRUE(Level->FindActorByName("b") == B);
		EXPECT_TRUE(Level->FindActorByName("zzz") == nullptr);
		EXPECT_EQ(Level->RemoveActor(A), ERESULT_OK);
		EXPECT_EQ(Level->RemoveActor(A), ERESULT_NOTFOUND);
		EXPECT_EQ(Level->GetActorCount(), 1u);
		EXPECT_TRUE(A->GetLevel() == nullptr);
	}

	void TestBeginPlayAndTick()
	{
		ULevel* Level = NewObject<ULevel>("L2");
		FCountingActor* A = NewObject<FCountingActor>("counter");
		EXPECT_EQ(Level->AddActor(A), ERESULT_OK);
		Level->TickActors(0.016f);
		EXPECT_EQ(A->TickCount, 0);
		EXPECT_EQ(Level->SetState(ELevelState::Loading), ERESULT_OK);
		EXPECT_EQ(Level->SetState(ELevelState::Loaded), ERESULT_OK);
		EXPECT_EQ(Level->SetState(ELevelState::Visible), ERESULT_OK);
		Level->TickActors(0.016f);
		EXPECT_EQ(A->BeginCount, 1);
		EXPECT_EQ(A->TickCount, 1);
		EXPECT_NEAR(A->LastDelta, 0.016f, 1e-6);
		A->bTickEnabled = false;
		Level->TickActors(0.016f);
		EXPECT_EQ(A->TickCount, 1);
		EXPECT_EQ(Level->SetState(ELevelState::Loaded), ERESULT_OK);
		EXPECT_EQ(A->EndCount, 1);
	}

	void TestRadiusQueryAndBounds()
	{
		ULevel* Level = NewObject<ULevel>("L3");
		EXPECT_EQ(Level->AddActor(MakeActor("n", 0, 0, 0)), ERESULT_OK);
		EXPECT_EQ(Level->AddActor(MakeActor("m", 300, 0, 0)), ERESULT_OK);
		EXPECT_EQ(Level->AddActor(MakeActor("f", 5000, 200, -50)), ERESULT_OK);
		AActor* Out[8];
		EXPECT_EQ(Level->GetActorsInRadius(FVec3{}, 400.f, Out, 8), 2u);
		EXPECT_EQ(Level->GetActorsInRadius(FVec3{}, 400.f, Out, 1), 1u);
		const FAabb Box = Level->ComputeBounds();
		EXPECT_NEAR(Box.Min.Z, -50.0, 1e-6);
		EXPECT_NEAR(Box.Max.X, 5000.0, 1e-6);
	}

	void TestWorldSpawnAndDestroy()
	{
		UWorld* World = NewObject<UWorld>("W0");
		AActor* Orphan = nullptr;
		EXPECT_EQ(World->SpawnActor("x", FVec3{}, Orphan), ERESULT_NOTFOUND);
		ULevel* Persistent = NewObject<ULevel>("P0");
		EXPECT_EQ(World->SetPersistentLevel(Persistent), ERESULT_OK);
		EXPECT_EQ(World->SetPersistentLevel(Persistent), ERESULT_BUSY);
		AActor* A = nullptr;
		EXPECT_EQ(World->SpawnActor("hero", FVec3{1, 2, 3, 0}, A), ERESULT_OK);
		EXPECT_TRUE(A != nullptr);
		EXPECT_EQ(Persistent->GetActorCount(), 1u);
		World->DestroyActor(A);
		EXPECT_EQ(Persistent->GetActorCount(), 1u);
		World->Tick(0.016f);
		EXPECT_EQ(Persistent->GetActorCount(), 0u);
		EXPECT_EQ(World->GetStats().ActorsDestroyed, 1u);
	}

	void TestWorldTimeDilationAndPause()
	{
		UWorld* World = NewObject<UWorld>("W1");
		ULevel* Persistent = NewObject<ULevel>("P1");
		EXPECT_EQ(World->SetPersistentLevel(Persistent), ERESULT_OK);
		World->SetTimeDilation(0.5f);
		World->Tick(0.02f);
		EXPECT_NEAR(World->GetTimeSeconds(), 0.01, 1e-6);
		EXPECT_NEAR(World->GetUnpausedTimeSeconds(), 0.02, 1e-6);
		World->SetPaused(true);
		World->Tick(0.02f);
		EXPECT_NEAR(World->GetTimeSeconds(), 0.01, 1e-6);
		World->SetTimeDilation(1000.f);
		EXPECT_NEAR(World->GetTimeDilation(), UWorld::MAX_TIME_DILATION, 1e-6);
		World->SetTimeDilation(-1.f);
		EXPECT_TRUE(World->GetTimeDilation() > 0.f);
	}

	void TestGameModeFlow()
	{
		FMatchRules Rules;
		Rules.MinPlayersToStart = 2;
		Rules.WarmupSeconds = 1.f;
		Rules.CountdownSeconds = 1.f;
		Rules.MatchLengthSeconds = 2.f;
		Rules.OvertimeSeconds = 0.f;
		AGameMode* Mode = NewObject<AGameMode>("GM");
		AGameMode Local(Rules);
		Local.BeginPlay();
		EXPECT_EQ(Local.GetState(), EMatchState::WaitingToStart);
		APlayerController* P1 = NewObject<APlayerController>("p1");
		APlayerController* P2 = NewObject<APlayerController>("p2");
		EXPECT_EQ(Local.RegisterPlayer(P1), ERESULT_OK);
		EXPECT_EQ(Local.RegisterPlayer(P1), ERESULT_BUSY);
		for (int i = 0; i < 70; ++i) { Local.Tick(0.016f); }
		EXPECT_EQ(Local.GetState(), EMatchState::WaitingToStart);
		EXPECT_EQ(Local.RegisterPlayer(P2), ERESULT_OK);
		for (int i = 0; i < 5; ++i) { Local.Tick(0.016f); }
		EXPECT_EQ(Local.GetState(), EMatchState::Countdown);
		for (int i = 0; i < 70; ++i) { Local.Tick(0.016f); }
		EXPECT_EQ(Local.GetState(), EMatchState::InProgress);
		for (int i = 0; i < 130; ++i) { Local.Tick(0.016f); }
		EXPECT_EQ(Local.GetState(), EMatchState::Ended);
		EXPECT_TRUE(Mode != nullptr);
	}

	void TestEngineLoopHitches()
	{
		FEngineLoop Loop;
		EXPECT_EQ(Loop.Init(5), ERESULT_INVALIDARG);
		EXPECT_EQ(Loop.Init(1000), ERESULT_INVALIDARG);
		EXPECT_EQ(Loop.Init(60), ERESULT_OK);
		Loop.Tick(1.0 / 60.0);
		EXPECT_EQ(Loop.GetHitchCount(), 0u);
		Loop.Tick(0.2);
		EXPECT_EQ(Loop.GetHitchCount(), 1u);
		EXPECT_EQ(Loop.GetFrameIndex(), 2u);
		EXPECT_TRUE(Loop.ComputeSleepMs(0.0) > 14.0);
		EXPECT_NEAR(Loop.ComputeSleepMs(100.0), 0.0, 1e-9);
	}
}

int RunLevelTests()
{
	RUN_SUITE(TestLevelStateMachine);
	RUN_SUITE(TestAddRemoveActors);
	RUN_SUITE(TestBeginPlayAndTick);
	RUN_SUITE(TestRadiusQueryAndBounds);
	RUN_SUITE(TestWorldSpawnAndDestroy);
	RUN_SUITE(TestWorldTimeDilationAndPause);
	RUN_SUITE(TestGameModeFlow);
	RUN_SUITE(TestEngineLoopHitches);
	return ath::test::GFailures;
}
