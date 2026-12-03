// Copyright (c) 2026 ath engine team
#include "Widgets/SWindow.h"

#include "CoreMinimal.h"

namespace ath
{
	namespace
	{
		constexpr float MIN_DPI = 0.5f;
		constexpr float MAX_DPI = 4.0f;
		constexpr float MAX_WINDOW_DIM = 16384.f;
	}

	void SWindow::Initialize(const char* InTitle, const FRect& InRect, float InDpiScale)
	{
		Title = FString(InTitle != nullptr ? InTitle : "");
		Rect = InRect;
		Rect.W = Rect.W < MIN_WIDTH ? MIN_WIDTH : (Rect.W > MAX_WINDOW_DIM ? MAX_WINDOW_DIM : Rect.W);
		Rect.H = Rect.H < MIN_HEIGHT ? MIN_HEIGHT : (Rect.H > MAX_WINDOW_DIM ? MAX_WINDOW_DIM : Rect.H);
		RestoreRect = Rect;
		DpiScale = InDpiScale < MIN_DPI ? MIN_DPI : (InDpiScale > MAX_DPI ? MAX_DPI : InDpiScale);

		Layout.ClearSlots();
		Layout.SetAvailable(Rect.H);
		FSlot TitleSlot;
		TitleSlot.Desired = TITLE_BAR_HEIGHT;
		FSlot ClientSlot;
		ClientSlot.FillWeight = 1.0f;
		ClientSlot.MinSize = 0.f;
		(void)Layout.AddSlot(TitleSlot);
		(void)Layout.AddSlot(ClientSlot);
		Layout.Arrange(EOrientation::Vertical);
		InvalidateRect(Rect);
	}

	ERESULT SWindow::AddChild(IWindowChild* Child)
	{
		if (Child == nullptr)
		{
			return ERESULT_INVALIDARG;
		}
		if (Children.Num() >= static_cast<int32>(MAX_CHILDREN))
		{
			UE_LOG(LogSlate, Warning, "window '%s' child cap %u reached", *Title, MAX_CHILDREN);
			return ERESULT_OVERFLOW;
		}
		for (IWindowChild* Existing : Children)
		{
			if (Existing == Child)
			{
				return ERESULT_BUSY;
			}
		}
		Children.Add(Child);
		InvalidateRect(Child->GetRect());
		return ERESULT_OK;
	}

	void SWindow::RemoveChild(IWindowChild* Child)
	{
		for (int32 i = 0; i < Children.Num(); ++i)
		{
			if (Children[i] == Child)
			{
				InvalidateRect(Child->GetRect());
				Children.RemoveAt(i);
				break;
			}
		}
		if (Captured == Child)
		{
			Captured = nullptr;
		}
	}

	void SWindow::InvalidateRect(const FRect& R)
	{
		Dirty = bHasDirty ? Dirty.Union(R) : R;
		bHasDirty = true;
	}

	bool SWindow::ConsumeDirtyRect(FRect& OutRect)
	{
		if (!bHasDirty)
		{
			return false;
		}
		OutRect = Dirty;
		bHasDirty = false;
		return true;
	}

	void SWindow::Resize(float NewWidth, float NewHeight)
	{
		if (Mode == EWindowMode::Minimized)
		{
			return;
		}
		const float W = NewWidth < MIN_WIDTH ? MIN_WIDTH : (NewWidth > MAX_WINDOW_DIM ? MAX_WINDOW_DIM : NewWidth);
		const float H = NewHeight < MIN_HEIGHT ? MIN_HEIGHT : (NewHeight > MAX_WINDOW_DIM ? MAX_WINDOW_DIM : NewHeight);
		if (W == Rect.W && H == Rect.H)
		{
			return;
		}
		Rect.W = W;
		Rect.H = H;
		Layout.SetAvailable(H);
		Layout.Arrange(EOrientation::Vertical);
		InvalidateRect(Rect);
	}

	void SWindow::SetMode(EWindowMode NewMode)
	{
		if (NewMode == Mode)
		{
			return;
		}
		// Only the windowed rect is worth restoring; leaving maximized or fullscreen returns to it.
		if (Mode == EWindowMode::Windowed)
		{
			RestoreRect = Rect;
		}
		if (NewMode == EWindowMode::Windowed)
		{
			Rect = RestoreRect;
		}
		Mode = NewMode;
		if (NewMode == EWindowMode::Minimized)
		{
			bFocused = false;
			Captured = nullptr;
		}
		InvalidateRect(Rect);
	}

	void SWindow::SetFocused(bool bInFocused)
	{
		if (bFocused == bInFocused)
		{
			return;
		}
		bFocused = bInFocused;
		if (!bFocused)
		{
			Captured = nullptr;
		}
		InvalidateRect(FRect{Rect.X, Rect.Y, Rect.W, TITLE_BAR_HEIGHT});
	}

	bool SWindow::RouteInput(const FInputEvent& Event, float X, float Y)
	{
		if (Mode == EWindowMode::Minimized)
		{
			return false;
		}
		const bool bPointer = Event.Key.IsMouse();
		// A widget that captured the mouse on press keeps receiving events until release, even outside its rect.
		if (Captured != nullptr)
		{
			const FRect R = Captured->GetRect();
			const bool bConsumed = Captured->OnInput(Event, X - R.X, Y - R.Y);
			if (Event.Type == EInputEventType::Released)
			{
				Captured = nullptr;
			}
			return bConsumed;
		}
		if (bPointer && !Rect.Contains(X, Y))
		{
			return false;
		}
		for (int32 i = Children.Num() - 1; i >= 0; --i)
		{
			IWindowChild* Child = Children[i];
			const FRect R = Child->GetRect();
			if (bPointer && !R.Contains(X, Y))
			{
				continue;
			}
			if (Child->OnInput(Event, X - R.X, Y - R.Y))
			{
				if (bPointer && Event.Type == EInputEventType::Pressed)
				{
					Captured = Child;
					// Raise the clicked child to the top of the z-order.
					Children.RemoveAt(i);
					Children.Add(Child);
				}
				return true;
			}
		}
		if (bPointer && Event.Type == EInputEventType::Pressed && Event.Key.Id == KEY_MOUSE_LEFT && Y < Rect.Y + TITLE_BAR_HEIGHT)
		{
			const bool bDouble = Event.TimestampMs - LastClickMs <= DOUBLE_CLICK_MS;
			LastClickMs = Event.TimestampMs;
			if (bDouble)
			{
				SetMode(Mode == EWindowMode::Maximized ? EWindowMode::Windowed : EWindowMode::Maximized);
			}
			return true;
		}
		return false;
	}
}
