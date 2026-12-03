// Copyright (c) 2026 ath engine team
#pragma once

#include "BoxLayout.h"
#include "Containers/String.h"
#include "InputCoreTypes.h"
#include "UObject/Object.h"

namespace ath
{
	enum class EWindowMode : uint8
	{
		Windowed,
		Maximized,
		Minimized,
		Fullscreen,
	};

	struct FRect
	{
		float X = 0.f, Y = 0.f, W = 0.f, H = 0.f;

		[[nodiscard]] bool Contains(float Px, float Py) const { return Px >= X && Py >= Y && Px < X + W && Py < Y + H; }
		[[nodiscard]] FRect Union(const FRect& O) const
		{
			const float X0 = X < O.X ? X : O.X;
			const float Y0 = Y < O.Y ? Y : O.Y;
			const float X1 = (X + W) > (O.X + O.W) ? (X + W) : (O.X + O.W);
			const float Y1 = (Y + H) > (O.Y + O.H) ? (Y + H) : (O.Y + O.H);
			return FRect{X0, Y0, X1 - X0, Y1 - Y0};
		}
	};

	// Receives events routed by the window. Return true to consume; the window then stops bubbling.
	class IWindowChild
	{
	public:
		virtual ~IWindowChild() = default;
		virtual bool OnInput(const FInputEvent& Event, float LocalX, float LocalY) = 0;
		[[nodiscard]] virtual FRect GetRect() const = 0;
	};

	// Top-level window. Owns a vertical box layout for its title bar and client area and a list of child
	// widgets in z-order (last is topmost). Coordinates are in device-independent pixels; DpiScale converts.
	class SWindow : public UObject
	{
	public:
		static constexpr float MIN_WIDTH = 160.f;
		static constexpr float MIN_HEIGHT = 120.f;
		static constexpr float TITLE_BAR_HEIGHT = 32.f;
		static constexpr uint32 MAX_CHILDREN = 512;
		static constexpr uint32 DOUBLE_CLICK_MS = 350;

		void Initialize(const char* InTitle, const FRect& InRect, float InDpiScale);
		[[nodiscard]] ERESULT AddChild(IWindowChild* Child);
		void RemoveChild(IWindowChild* Child);

		[[nodiscard]] bool RouteInput(const FInputEvent& Event, float X, float Y);
		void Resize(float NewWidth, float NewHeight);
		void SetMode(EWindowMode NewMode);
		void SetFocused(bool bInFocused);
		void InvalidateRect(const FRect& Rect);
		[[nodiscard]] bool ConsumeDirtyRect(FRect& OutRect);

		[[nodiscard]] const FString& GetTitle() const { return Title; }
		[[nodiscard]] const FRect& GetRect() const { return Rect; }
		[[nodiscard]] EWindowMode GetMode() const { return Mode; }
		[[nodiscard]] bool IsFocused() const { return bFocused; }
		[[nodiscard]] float GetDpiScale() const { return DpiScale; }
		[[nodiscard]] FRect GetClientRect() const { return FRect{Rect.X, Rect.Y + TITLE_BAR_HEIGHT, Rect.W, Rect.H - TITLE_BAR_HEIGHT}; }

	private:
		FString Title;
		FRect Rect;
		FRect RestoreRect;
		FRect Dirty;
		TArray<IWindowChild*> Children;
		IWindowChild* Captured = nullptr;
		FBoxLayout Layout;
		EWindowMode Mode = EWindowMode::Windowed;
		float DpiScale = 1.0f;
		uint64 LastClickMs = 0;
		bool bFocused = false;
		bool bHasDirty = false;
	};
}
