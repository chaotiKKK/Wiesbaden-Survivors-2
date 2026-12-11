#pragma once

#include "Widgets/Input/SButton.h"

/** Game button with a platform-independent keyboard/controller focus indication. */
class WS2UI_API SWS2FocusButton : public SButton
{
public:
	using FArguments = SButton::FArguments;
	SWS2FocusButton() = default;

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FReply OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& FocusEvent) override;
	virtual void OnFocusLost(const FFocusEvent& FocusEvent) override;
};
