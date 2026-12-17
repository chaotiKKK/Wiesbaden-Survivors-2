#include "SWS2FocusButton.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"

int32 SWS2FocusButton::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry,
	const FSlateRect& CullingRect, FSlateWindowElementList& Elements, int32 LayerId,
	const FWidgetStyle& WidgetStyle, bool bParentEnabled) const
{
	const int32 ContentLayer = SButton::OnPaint(Args, Geometry, CullingRect, Elements,
		LayerId, WidgetStyle, bParentEnabled);
	if (!IsEnabled() || !HasAnyUserFocus().IsSet()) { return ContentLayer; }

	// This is painted explicitly, since Android disables Slate's default focus
	// outlines even when a physical controller is connected.
	static const FSlateRoundedBoxBrush FocusBrush(
		FLinearColor(.93f, .80f, .56f, .10f), 9.f,
		FLinearColor(.95f, .82f, .56f, .95f), 2.6f);
	FSlateDrawElement::MakeBox(Elements, ContentLayer + 1, Geometry.ToPaintGeometry(),
		&FocusBrush, ESlateDrawEffect::None,
		FocusBrush.GetTint(WidgetStyle) * WidgetStyle.GetColorAndOpacityTint());
	return ContentLayer + 1;
}

FReply SWS2FocusButton::OnFocusReceived(const FGeometry& Geometry, const FFocusEvent& FocusEvent)
{
	const FReply Result = SButton::OnFocusReceived(Geometry, FocusEvent);
	Invalidate(EInvalidateWidgetReason::Paint);
	return Result;
}

void SWS2FocusButton::OnFocusLost(const FFocusEvent& FocusEvent)
{
	SButton::OnFocusLost(FocusEvent);
	Invalidate(EInvalidateWidgetReason::Paint);
}
