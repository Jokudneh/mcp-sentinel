// Copyright (c) 2026 ath engine team
#pragma once

#include "EngineLoop.h"
#include "TransactionLog.h"
#include "World.h"

namespace ath
{
	enum class EPlayMode : uint8
	{
		Editing,
		PlayInEditor,
		Simulating,
		Paused,
	};

	struct FEditorStats
	{
		uint32 AutosavesWritten = 0;
		uint32 PlaySessions = 0;
		uint32 SelectionChanges = 0;
		double LastAutosaveSeconds = 0.0;
	};

	// Editor-side owner of the edit world and the play-in-editor world. The edit world is never ticked while
	// a play session runs; stopping the session discards the play world and restores the previous selection.
	class UEditorEngine : public UObject
	{
	public:
		static constexpr uint32 MAX_SELECTION = 4096;
		static constexpr double AUTOSAVE_INTERVAL_SECONDS = 300.0;

		[[nodiscard]] ERESULT Init(UWorld* InEditWorld, FEngineLoop* InLoop);
		void Tick(double RealDeltaSeconds);

		[[nodiscard]] ERESULT StartPlayInEditor();
		void StopPlay();
		void PausePlay(bool bPause);

		[[nodiscard]] ERESULT SelectActor(AActor* Actor, bool bAdditive);
		void ClearSelection();
		[[nodiscard]] bool IsSelected(const AActor* Actor) const;
		[[nodiscard]] uint32 GetSelectionCount() const { return static_cast<uint32>(Selection.Num()); }

		[[nodiscard]] ERESULT MoveSelection(const FVec3& Delta, uint64 NowMs);
		[[nodiscard]] ERESULT Undo();
		[[nodiscard]] ERESULT Redo();

		[[nodiscard]] EPlayMode GetPlayMode() const { return PlayMode; }
		[[nodiscard]] UWorld* GetActiveWorld() const { return PlayMode == EPlayMode::Editing ? EditWorld : PlayWorld; }
		[[nodiscard]] const FEditorStats& GetStats() const { return Stats; }
		[[nodiscard]] bool IsDirty() const { return bDirty; }
		void MarkDirty() { bDirty = true; }

	private:
		void Autosave();

		UWorld* EditWorld = nullptr;
		UWorld* PlayWorld = nullptr;
		FEngineLoop* Loop = nullptr;
		TArray<AActor*> Selection;
		FTransactionLog Log;
		FEditorStats Stats;
		EPlayMode PlayMode = EPlayMode::Editing;
		double SecondsSinceAutosave = 0.0;
		bool bDirty = false;
	};
}
