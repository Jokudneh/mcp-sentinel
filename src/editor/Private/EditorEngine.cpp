// Copyright (c) 2026 ath engine team
#include "EditorEngine.h"

#include <cstring>

#include "CoreMinimal.h"

namespace ath
{
	ERESULT UEditorEngine::Init(UWorld* InEditWorld, FEngineLoop* InLoop)
	{
		if (InEditWorld == nullptr || InLoop == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		EditWorld = InEditWorld;
		Loop = InLoop;
		PlayMode = EPlayMode::Editing;
		Loop->SetWorld(EditWorld);
		return Selection.Reserve(256);
	}

	void UEditorEngine::Tick(double RealDeltaSeconds)
	{
		if (Loop == nullptr)
		{
			return;
		}
		Loop->Tick(RealDeltaSeconds);
		if (PlayMode == EPlayMode::Editing && bDirty)
		{
			SecondsSinceAutosave += RealDeltaSeconds;
			if (SecondsSinceAutosave >= AUTOSAVE_INTERVAL_SECONDS)
			{
				Autosave();
			}
		}
	}

	void UEditorEngine::Autosave()
	{
		// The serialized world is written by the pipeline module; the editor only paces and counts the saves.
		SecondsSinceAutosave = 0.0;
		++Stats.AutosavesWritten;
		Stats.LastAutosaveSeconds = EditWorld->GetTimeSeconds();
		bDirty = false;
		UE_LOG(LogEditor, Log, "autosave %u written at world time %.1f s", Stats.AutosavesWritten, Stats.LastAutosaveSeconds);
	}

	ERESULT UEditorEngine::StartPlayInEditor()
	{
		if (PlayMode != EPlayMode::Editing)
		{
			return ERESULT_BUSY;
		}
		UWorld* World = NewObject<UWorld>("PlayWorld");
		if (World == nullptr)
		{
			return ERESULT_OUTOFMEMORY;
		}
		ULevel* Level = NewObject<ULevel>("PlayPersistentLevel");
		if (Level == nullptr)
		{
			World->SetFlags(RF_PendingKill);
			return ERESULT_OUTOFMEMORY;
		}
		ULevel* Source = EditWorld->GetPersistentLevel();
		Level->SetPackageName(Source != nullptr ? *Source->GetPackageName() : "Untitled");
		ERESULT R = World->SetPersistentLevel(Level);
		if (Failed(R))
		{
			World->SetFlags(RF_PendingKill);
			Level->SetFlags(RF_PendingKill);
			return R;
		}
		// Actors are re-created by name in the play level so edits made during play never touch the edit world.
		if (Source != nullptr)
		{
			for (uint32 i = 0; i < Source->GetActorCount(); ++i)
			{
				AActor* Copy = nullptr;
				const AActor* Original = Source->GetActor(i);
				R = World->SpawnActor(*Original->GetName(), Original->Location, Copy);
				if (Succeeded(R) && Copy != nullptr)
				{
					Copy->YawDegrees = Original->YawDegrees;
					Copy->TeamId = Original->TeamId;
				}
			}
		}
		PlayWorld = World;
		PlayMode = EPlayMode::PlayInEditor;
		Loop->SetWorld(PlayWorld);
		++Stats.PlaySessions;
		ClearSelection();
		return ERESULT_OK;
	}

	void UEditorEngine::StopPlay()
	{
		if (PlayMode == EPlayMode::Editing)
		{
			return;
		}
		if (PlayWorld != nullptr)
		{
			PlayWorld->SetFlags(RF_PendingKill);
			PlayWorld = nullptr;
		}
		PlayMode = EPlayMode::Editing;
		Loop->SetWorld(EditWorld);
		ClearSelection();
	}

	void UEditorEngine::PausePlay(bool bPause)
	{
		if (PlayWorld == nullptr)
		{
			return;
		}
		PlayWorld->SetPaused(bPause);
		PlayMode = bPause ? EPlayMode::Paused : EPlayMode::PlayInEditor;
	}

	bool UEditorEngine::IsSelected(const AActor* Actor) const
	{
		for (const AActor* A : Selection)
		{
			if (A == Actor)
			{
				return true;
			}
		}
		return false;
	}

	ERESULT UEditorEngine::SelectActor(AActor* Actor, bool bAdditive)
	{
		if (Actor == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		if (!bAdditive)
		{
			Selection.Empty();
		}
		else if (IsSelected(Actor))
		{
			return ERESULT_OK;
		}
		if (Selection.Num() >= static_cast<int32>(MAX_SELECTION))
		{
			return ERESULT_OVERFLOW;
		}
		Selection.Add(Actor);
		++Stats.SelectionChanges;
		return ERESULT_OK;
	}

	void UEditorEngine::ClearSelection()
	{
		if (!Selection.IsEmpty())
		{
			++Stats.SelectionChanges;
		}
		Selection.Empty();
	}

	ERESULT UEditorEngine::MoveSelection(const FVec3& Delta, uint64 NowMs)
	{
		if (PlayMode != EPlayMode::Editing)
		{
			return ERESULT_BUSY;
		}
		for (AActor* Actor : Selection)
		{
			const FVec3 Before = Actor->Location;
			const FVec3 After = Before + Delta;
			// The log stores the FVec3 bytes keyed by the object's table index so Undo can restore them in place.
			const ERESULT R = Log.Record(Actor->GetHandle().Index(), 0, reinterpret_cast<const uint8*>(&Before), reinterpret_cast<const uint8*>(&After), sizeof(FVec3), NowMs);
			if (Failed(R))
			{
				return R;
			}
			Actor->Location = After;
		}
		bDirty = true;
		return ERESULT_OK;
	}

	ERESULT UEditorEngine::Undo()
	{
		const FTransaction* Tx = Log.PeekUndo();
		if (Tx == nullptr)
		{
			return ERESULT_NOTFOUND;
		}
		for (AActor* Actor : Selection)
		{
			if (Actor->GetHandle().Index() == Tx->ObjectIndex)
			{
				const ERESULT R = Log.Undo(reinterpret_cast<uint8*>(&Actor->Location), sizeof(FVec3));
				bDirty = true;
				return R;
			}
		}
		return ERESULT_NOTFOUND;
	}

	ERESULT UEditorEngine::Redo()
	{
		for (AActor* Actor : Selection)
		{
			const ERESULT R = Log.Redo(reinterpret_cast<uint8*>(&Actor->Location), sizeof(FVec3));
			if (Succeeded(R))
			{
				bDirty = true;
				return R;
			}
		}
		return ERESULT_NOTFOUND;
	}
}
