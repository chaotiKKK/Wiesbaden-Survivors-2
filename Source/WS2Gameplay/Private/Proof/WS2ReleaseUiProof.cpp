#include "WS2PlayerController.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ShaderCompiler.h"
#include "SWS2FocusButton.h"
#include "UnrealClient.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"
#include "WS2Arena.h"
#include "WS2ArenaCamera.h"
#include "WS2CombatCameraFraming.h"
#include "WS2Crowd.h"
#include "WS2DailyShare.h"
#include "WS2GameMode.h"
#include "WS2GameState.h"
#include "WS2Hud.h"
#include "WS2HudLayout.h"
#include "WS2InterfaceStyle.h"
#include "WS2NetRelay.h"
#include "Layout/Clipping.h"
#include "Misc/FileHelper.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"
#include "WS2ProofCompat.h"
#include "WS2RunState.h"
#include "WS2Settings.h"
#include "WS2StageOneFeel.h"
#include "WS2WaveDirector.h"
#include "WS2WhatsNew.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2ReleaseUiProof, Log, All);

namespace
{
	void ReleaseUiTrace(const FString& Line)
	{
		UE_LOG(LogWS2ReleaseUiProof, Display, TEXT("%s"), *Line);
		WS2PackageTrace::Write(Line);
	}

	const FString& ReleaseUiMode()
	{
		static const FString Mode = []()
		{
			FString Value;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2proof="), Value))
			{
				return Value;
			}
			return FString();
		}();
		return Mode;
	}

	FString ReleaseShotPath(const FString& Name)
	{
		static const FString Dir = []()
		{
			FString Value;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2proofdir="), Value) && !Value.IsEmpty())
			{
				return FPaths::ConvertRelativePathToFull(Value);
			}
			return FString();
		}();
		return Dir.IsEmpty() ? FString() : FPaths::Combine(Dir, Name);
	}

	bool RequestReleaseShot(const FString& Path, const TCHAR* Tag)
	{
		if (Path.IsEmpty())
		{
			return false;
		}
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
		FScreenshotRequest::RequestScreenshot(Path, true, false);
		ReleaseUiTrace(FString::Printf(TEXT("UI PROOF SHOT tag=%s path=%s"), Tag, *Path));
		return true;
	}

	FVector2D ReleaseViewportSize()
	{
		FVector2D Size(0.0, 0.0);
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->GetViewportSize(Size);
		}
		return Size;
	}

	void CollectReleaseTexts(const TSharedRef<SWidget>& Widget, TArray<FString>& Out)
	{
		if (Widget->GetType() == FName(TEXT("STextBlock")))
		{
			const FString Text = StaticCastSharedRef<STextBlock>(Widget)->GetText().ToString().TrimStartAndEnd();
			if (!Text.IsEmpty())
			{
				Out.Add(Text);
			}
		}
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				CollectReleaseTexts(Children->GetChildAt(Index), Out);
			}
		}
	}

	void CollectReleaseButtons(const TSharedRef<SWidget>& Widget, TArray<TSharedPtr<SButton>>& Out)
	{
		if (!Widget->GetVisibility().IsVisible())
		{
			return;
		}
		const FName Type = Widget->GetType();
		if (Type == FName(TEXT("SButton")) || Type == FName(TEXT("SWS2FocusButton")))
		{
			TSharedRef<SButton> Button = StaticCastSharedRef<SButton>(Widget);
			const FVector2D Size = Button->GetTickSpaceGeometry().GetAbsoluteSize();
			if (Size.X > 1.0 && Size.Y > 1.0)
			{
				Out.Add(Button);
			}
		}
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				CollectReleaseButtons(Children->GetChildAt(Index), Out);
			}
		}
	}

	FString ReleaseButtonText(const TSharedPtr<SButton>& Button)
	{
		if (!Button.IsValid())
		{
			return FString();
		}
		TArray<FString> Texts;
		CollectReleaseTexts(Button.ToSharedRef(), Texts);
		return FString::Join(Texts, TEXT(" | "));
	}

	FString ReleaseContractLabel(WS2StageOne::EWaveContract Contract)
	{
		FString Label = WS2StageOne::ContractName(Contract);
		if (FParse::Param(FCommandLine::Get(), TEXT("ws2mobilehudproof")))
		{
			// Touch buttons use the compact two-line label.
			Label += TEXT(" · ") + WS2StageOne::ContractRewardText(Contract);
			Label += TEXT("\n") + WS2StageOne::ContractDescription(Contract);
			return Label;
		}
		Label += TEXT("\n") + WS2StageOne::ContractDescription(Contract);
		Label += TEXT("\n") + WS2StageOne::ContractRewardText(Contract);
		return Label;
	}

	bool ReleaseButtonTextMatches(const TSharedPtr<SButton>& Button, const FString& Expected)
	{
		return Button.IsValid() && ReleaseButtonText(Button).TrimStartAndEnd().Equals(Expected.TrimStartAndEnd());
	}

	TSharedPtr<SButton> FindReleaseButton(const TSharedPtr<SWidget>& Root, const FString& Label, bool bContains = false)
	{
		if (!Root.IsValid())
		{
			return nullptr;
		}
		TArray<TSharedPtr<SButton>> Buttons;
		CollectReleaseButtons(Root.ToSharedRef(), Buttons);
		for (const TSharedPtr<SButton>& Button : Buttons)
		{
			TArray<FString> Texts;
			CollectReleaseTexts(Button.ToSharedRef(), Texts);
			for (const FString& Text : Texts)
			{
				if (bContains ? Text.Contains(Label, ESearchCase::IgnoreCase) : Text.Equals(Label, ESearchCase::IgnoreCase))
				{
					return Button;
				}
			}
		}
		return nullptr;
	}

	void CollectReleaseTextBlocks(const TSharedRef<SWidget>& Widget, TArray<TSharedPtr<STextBlock>>& Out)
	{
		if (!Widget->GetVisibility().IsVisible())
		{
			return;
		}
		if (Widget->GetType() == FName(TEXT("STextBlock")))
		{
			TSharedPtr<STextBlock> Block = StaticCastSharedRef<STextBlock>(Widget);
			if (!Block->GetText().ToString().TrimStartAndEnd().IsEmpty())
			{
				Out.Add(Block);
			}
		}
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				CollectReleaseTextBlocks(Children->GetChildAt(Index), Out);
			}
		}
	}

	TSharedPtr<STextBlock> FindReleaseTextBlock(const TSharedPtr<SWidget>& Root, const FString& Needle)
	{
		if (!Root.IsValid())
		{
			return nullptr;
		}
		TArray<TSharedPtr<STextBlock>> Blocks;
		CollectReleaseTextBlocks(Root.ToSharedRef(), Blocks);
		for (const TSharedPtr<STextBlock>& Block : Blocks)
		{
			if (Block->GetText().ToString().Contains(Needle, ESearchCase::IgnoreCase))
			{
				return Block;
			}
		}
		return nullptr;
	}

	TSharedPtr<SEditableTextBox> FindReleaseEditableTextBox(const TSharedPtr<SWidget>& Root)
	{
		if (!Root.IsValid())
		{
			return nullptr;
		}
		TArray<TSharedPtr<SEditableTextBox>> Boxes;
		TFunction<void(const TSharedRef<SWidget>&)> Walk = [&Walk, &Boxes](const TSharedRef<SWidget>& Widget)
		{
			if (Widget->GetType() == FName(TEXT("SEditableTextBox")))
			{
				Boxes.Add(StaticCastSharedRef<SEditableTextBox>(Widget));
			}
			if (FChildren* Children = Widget->GetChildren())
			{
				for (int32 Index = 0; Index < Children->Num(); ++Index)
				{
					Walk(Children->GetChildAt(Index));
				}
			}
		};
		Walk(Root.ToSharedRef());
		return Boxes.Num() > 0 ? Boxes[0] : nullptr;
	}

	TSharedPtr<SButton> FindReleaseButtonForTextBlock(const TSharedPtr<STextBlock>& Block)
	{
		TSharedPtr<SWidget> Widget = Block.IsValid() ? Block->GetParentWidget() : nullptr;
		while (Widget.IsValid())
		{
			const FName Type = Widget->GetType();
			if (Type == FName(TEXT("SButton")) || Type == FName(TEXT("SWS2FocusButton")))
			{
				return StaticCastSharedRef<SButton>(Widget.ToSharedRef());
			}
			Widget = Widget->GetParentWidget();
		}
		return nullptr;
	}

	// Finds an option row by its text, ignoring Slate tick geometry: rows far
	// down a scroll box can be missing or stale in GetTickSpaceGeometry().
	TSharedPtr<SButton> FindReleaseSettingRow(const TSharedPtr<SWidget>& Root, const FString& Needle)
	{
		if (!Root.IsValid())
		{
			return nullptr;
		}
		TArray<TSharedPtr<STextBlock>> Blocks;
		CollectReleaseTextBlocks(Root.ToSharedRef(), Blocks);
		for (const TSharedPtr<STextBlock>& Block : Blocks)
		{
			if (Block->GetText().ToString().Contains(Needle, ESearchCase::IgnoreCase))
			{
				if (TSharedPtr<SButton> Button = FindReleaseButtonForTextBlock(Block))
				{
					return Button;
				}
			}
		}
		return nullptr;
	}

	TSharedPtr<SScrollBox> FindReleaseScrollBox(const TSharedRef<SWidget>& Widget)
	{
		if (Widget->GetType() == FName(TEXT("SScrollBox")))
		{
			return StaticCastSharedRef<SScrollBox>(Widget);
		}
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				if (TSharedPtr<SScrollBox> Found = FindReleaseScrollBox(Children->GetChildAt(Index)))
				{
					return Found;
				}
			}
		}
		return nullptr;
	}

	/** True when every visible text block of the button stays inside its bounds. */
	bool ReleaseButtonTextInside(const TSharedPtr<SButton>& Button)
	{
		if (!Button.IsValid())
		{
			return false;
		}
		const FGeometry Geometry = Button->GetTickSpaceGeometry();
		const FVector2D Pos = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
		const FVector2D Size = Geometry.GetAbsoluteSize();
		if (Size.X <= 1.0 || Size.Y <= 1.0)
		{
			return false;
		}
		TArray<TSharedPtr<STextBlock>> Blocks;
		CollectReleaseTextBlocks(Button.ToSharedRef(), Blocks);
		if (Blocks.Num() == 0)
		{
			return false;
		}
		for (const TSharedPtr<STextBlock>& Block : Blocks)
		{
			const FGeometry TextGeo = Block->GetTickSpaceGeometry();
			const FVector2D TextPos = TextGeo.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
			const FVector2D TextSize = TextGeo.GetAbsoluteSize();
			if (TextPos.X < Pos.X - 1.0 || TextPos.Y < Pos.Y - 1.0
				|| TextPos.X + TextSize.X > Pos.X + Size.X + 1.0
				|| TextPos.Y + TextSize.Y > Pos.Y + Size.Y + 1.0)
			{
				return false;
			}
		}
		return true;
	}

	/** 2 px tolerance absorbs sub-pixel text-wrap rounding; larger overflow is clipping. */
	bool ReleaseDesiredFits(const FVector2D& Size, const FVector2D& Desired)
	{
		return Size.X > 1.0 && Size.Y > 1.0
			&& Desired.X <= Size.X + 2.0 && Desired.Y <= Size.Y + 2.0;
	}

	/** True when every visible text block's desired size fits its rendered box (no clipping). */
	bool ReleaseButtonTextFits(const TSharedPtr<SButton>& Button)
	{
		if (!Button.IsValid() || !Button->GetVisibility().IsVisible())
		{
			return false;
		}
		TArray<TSharedPtr<STextBlock>> Blocks;
		CollectReleaseTextBlocks(Button.ToSharedRef(), Blocks);
		if (Blocks.Num() == 0)
		{
			return false;
		}
		for (const TSharedPtr<STextBlock>& Block : Blocks)
		{
			if (!Block.IsValid() || !Block->GetVisibility().IsVisible()
				|| Block->GetText().ToString().TrimStartAndEnd().IsEmpty())
			{
				return false;
			}
			const FGeometry TextGeo = Block->GetTickSpaceGeometry();
			const FVector2D TextSize = TextGeo.GetAbsoluteSize();
			const FVector2D Desired = Block->GetDesiredSize() * TextGeo.GetAccumulatedLayoutTransform().GetScale();
			if (!ReleaseDesiredFits(TextSize, Desired))
			{
				return false;
			}
		}
		return true;
	}

	void LogReleaseButton(const TCHAR* Tag, const TSharedPtr<SButton>& Button)
	{
		if (!Button.IsValid())
		{
			ReleaseUiTrace(FString::Printf(TEXT("UI PROOF BUTTON tag=%s found=0"), Tag));
			return;
		}
		const FGeometry Geometry = Button->GetTickSpaceGeometry();
		const FVector2D Pos = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
		const FVector2D Size = Geometry.GetAbsoluteSize();
		const FVector2D View = ReleaseViewportSize();
		const bool bInside = Pos.X >= -1.0 && Pos.Y >= -1.0 && Pos.X + Size.X <= View.X + 1.0 && Pos.Y + Size.Y <= View.Y + 1.0;
		const bool bTextInside = ReleaseButtonTextInside(Button);
		const bool bTextFits = ReleaseButtonTextFits(Button);
		ReleaseUiTrace(FString::Printf(
			TEXT("UI PROOF BUTTON tag=%s found=1 text=\"%s\" pos=(%.1f,%.1f) size=(%.1f,%.1f) viewport=%.0fx%.0f inside=%d textInside=%d textFits=%d enabled=%d"),
			Tag, *ReleaseButtonText(Button).ReplaceCharWithEscapedChar(), Pos.X, Pos.Y, Size.X, Size.Y, View.X, View.Y, bInside ? 1 : 0,
			bTextInside ? 1 : 0, bTextFits ? 1 : 0, Button->IsEnabled() ? 1 : 0));
		TArray<TSharedPtr<STextBlock>> Blocks;
		CollectReleaseTextBlocks(Button.ToSharedRef(), Blocks);
		for (int32 Index = 0; Index < Blocks.Num(); ++Index)
		{
			const TSharedPtr<STextBlock>& Block = Blocks[Index];
			const FGeometry TextGeo = Block->GetTickSpaceGeometry();
			const FVector2D TextPos = TextGeo.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
			const FVector2D TextSize = TextGeo.GetAbsoluteSize();
			const FVector2D Desired = Block->GetDesiredSize() * TextGeo.GetAccumulatedLayoutTransform().GetScale();
			const bool bBlockInside = TextPos.X >= Pos.X - 1.0 && TextPos.Y >= Pos.Y - 1.0
				&& TextPos.X + TextSize.X <= Pos.X + Size.X + 1.0 && TextPos.Y + TextSize.Y <= Pos.Y + Size.Y + 1.0;
			const bool bBlockFits = ReleaseDesiredFits(TextSize, Desired);
			ReleaseUiTrace(FString::Printf(
				TEXT("UI PROOF BUTTON TEXT tag=%s index=%d text=\"%s\" pos=(%.1f,%.1f) size=(%.1f,%.1f) desired=(%.1f,%.1f) insideButton=%d fits=%d"),
				Tag, Index, *Block->GetText().ToString().TrimStartAndEnd().ReplaceCharWithEscapedChar(), TextPos.X, TextPos.Y,
				TextSize.X, TextSize.Y, Desired.X, Desired.Y, bBlockInside ? 1 : 0, bBlockFits ? 1 : 0));
		}
	}

	void LogReleaseTextBlock(const TCHAR* Tag, const TSharedPtr<STextBlock>& Block)
	{
		if (!Block.IsValid())
		{
			ReleaseUiTrace(FString::Printf(TEXT("UI PROOF TEXT tag=%s found=0"), Tag));
			return;
		}
		const FGeometry Geometry = Block->GetTickSpaceGeometry();
		const FVector2D Pos = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
		const FVector2D Size = Geometry.GetAbsoluteSize();
		const FVector2D View = ReleaseViewportSize();
		const bool bInside = Pos.X >= -1.0 && Pos.Y >= -1.0 && Pos.X + Size.X <= View.X + 1.0 && Pos.Y + Size.Y <= View.Y + 1.0;
		ReleaseUiTrace(FString::Printf(TEXT("UI PROOF TEXT tag=%s found=1 text=\"%s\" pos=(%.1f,%.1f) size=(%.1f,%.1f) viewport=%.0fx%.0f inside=%d"),
			Tag, *Block->GetText().ToString().TrimStartAndEnd(), Pos.X, Pos.Y, Size.X, Size.Y, View.X, View.Y, bInside ? 1 : 0));
	}

	void CollectVisibleReleaseTextBlocks(const TSharedRef<SWidget>& Widget, TArray<TSharedPtr<STextBlock>>& Out)
	{
		if (!Widget->GetVisibility().IsVisible())
		{
			return;
		}
		if (Widget->GetType() == FName(TEXT("STextBlock")))
		{
			Out.Add(StaticCastSharedRef<STextBlock>(Widget));
		}
		if (const FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				CollectVisibleReleaseTextBlocks(ConstCastSharedRef<SWidget>(Children->GetChildAt(Index)), Out);
			}
		}
	}

	TSharedPtr<STextBlock> FindReleaseTextBlockExact(const TSharedPtr<SWidget>& Root, const FString& Text)
	{
		if (!Root.IsValid())
		{
			return nullptr;
		}
		// Collapsed panels (shop preview, result overlay) keep stale child
		// geometry. Only visible descendants can be the rendered instance.
		TArray<TSharedPtr<STextBlock>> Blocks;
		CollectVisibleReleaseTextBlocks(Root.ToSharedRef(), Blocks);
		for (const TSharedPtr<STextBlock>& Block : Blocks)
		{
			if (Block->GetText().ToString().TrimStartAndEnd().Equals(Text, ESearchCase::CaseSensitive))
			{
				return Block;
			}
		}
		return nullptr;
	}

	bool ReleaseTextInside(const TSharedPtr<STextBlock>& Block)
	{
		if (!Block.IsValid())
		{
			return false;
		}
		const FGeometry Geometry = Block->GetTickSpaceGeometry();
		const FVector2D Pos = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
		const FVector2D Size = Geometry.GetAbsoluteSize();
		const FVector2D View = ReleaseViewportSize();
		return Size.X > 1.0 && Size.Y > 1.0 && Pos.X >= -1.0 && Pos.Y >= -1.0
			&& Pos.X + Size.X <= View.X + 1.0 && Pos.Y + Size.Y <= View.Y + 1.0;
	}

	bool ReleaseTextFits(const TSharedPtr<STextBlock>& Block)
	{
		if (!Block.IsValid())
		{
			return false;
		}
		const FGeometry Geometry = Block->GetTickSpaceGeometry();
		const FVector2D Size = Geometry.GetAbsoluteSize();
		const float LayoutScale = Geometry.GetAccumulatedLayoutTransform().GetScale();
		const FVector2D Desired = Block->GetDesiredSize() * LayoutScale;
		return Size.X > 1.0 && Size.Y > 1.0 && Desired.X <= Size.X + 2.0 && Desired.Y <= Size.Y + 2.0;
	}

	bool ReleaseWidgetInCard(const TSharedPtr<SWidget>& Widget, const TSharedPtr<SWidget>& Card)
	{
		if (!Widget.IsValid() || !Card.IsValid() || !Widget->GetVisibility().IsVisible() || !Card->GetVisibility().IsVisible())
		{
			return false;
		}
		const FGeometry WidgetGeometry = Widget->GetTickSpaceGeometry();
		const FGeometry CardGeometry = Card->GetTickSpaceGeometry();
		const FVector2D Pos = WidgetGeometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
		const FVector2D Size = WidgetGeometry.GetAbsoluteSize();
		const FVector2D CardPos = CardGeometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
		const FVector2D CardSize = CardGeometry.GetAbsoluteSize();
		return Size.X > 1.0 && Size.Y > 1.0 && CardSize.X > 1.0 && CardSize.Y > 1.0
			&& Pos.X >= CardPos.X - 1.0 && Pos.Y >= CardPos.Y - 1.0
			&& Pos.X + Size.X <= CardPos.X + CardSize.X + 1.0 && Pos.Y + Size.Y <= CardPos.Y + CardSize.Y + 1.0;
	}

	bool ReleaseTextInCard(const TSharedPtr<STextBlock>& Block, const TSharedPtr<SWidget>& Card)
	{
		return Block.IsValid() && ReleaseWidgetInCard(StaticCastSharedPtr<SWidget>(Block), Card);
	}

	bool ReleaseButtonInCard(const TSharedPtr<SButton>& Button, const TSharedPtr<SWidget>& Card)
	{
		return Button.IsValid() && ReleaseWidgetInCard(StaticCastSharedPtr<SWidget>(Button), Card);
	}

	TSharedPtr<SWidget> ReleasePreviewCard(const TSharedPtr<SWS2Hud>& Hud)
	{
#if !UE_BUILD_SHIPPING
		return Hud.IsValid() ? Hud->GetPreviewCard() : nullptr;
#else
		return nullptr;
#endif
	}

	bool ReleaseButtonInside(const TSharedPtr<SButton>& Button)
	{
		if (!Button.IsValid())
		{
			return false;
		}
		const FGeometry Geometry = Button->GetTickSpaceGeometry();
		const FVector2D Pos = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
		const FVector2D Size = Geometry.GetAbsoluteSize();
		const FVector2D View = ReleaseViewportSize();
		return Size.X > 1.0 && Size.Y > 1.0 && Pos.X >= -1.0 && Pos.Y >= -1.0
			&& Pos.X + Size.X <= View.X + 1.0 && Pos.Y + Size.Y <= View.Y + 1.0;
	}

	void LogStageOneText(const TCHAR* Tag, const TSharedPtr<STextBlock>& Block, const TSharedPtr<SWidget>& Card = nullptr)
	{
		if (!Block.IsValid())
		{
			ReleaseUiTrace(FString::Printf(TEXT("STAGEONE TEXT tag=%s found=0"), Tag));
			return;
		}
		const FGeometry Geometry = Block->GetTickSpaceGeometry();
		const FVector2D Pos = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
		const FVector2D Size = Geometry.GetAbsoluteSize();
		const float LayoutScale = Geometry.GetAccumulatedLayoutTransform().GetScale();
		const FVector2D Desired = Block->GetDesiredSize() * LayoutScale;
		const FVector2D View = ReleaseViewportSize();
		const bool bInside = Pos.X >= -1.0 && Pos.Y >= -1.0 && Pos.X + Size.X <= View.X + 1.0 && Pos.Y + Size.Y <= View.Y + 1.0;
		const bool bFits = Size.X > 1.0 && Size.Y > 1.0 && Desired.X <= Size.X + 2.0 && Desired.Y <= Size.Y + 2.0;
		FString CardTrace;
		if (Card.IsValid())
		{
			const FGeometry CardGeometry = Card->GetTickSpaceGeometry();
			const FVector2D CardPos = CardGeometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
			const FVector2D CardSize = CardGeometry.GetAbsoluteSize();
			CardTrace = FString::Printf(TEXT(" card=(%.1f,%.1f,%.1f,%.1f) inCard=%d"),
				CardPos.X, CardPos.Y, CardSize.X, CardSize.Y, ReleaseTextInCard(Block, Card) ? 1 : 0);
		}
		ReleaseUiTrace(FString::Printf(
			TEXT("STAGEONE TEXT tag=%s found=1 text=\"%s\" pos=(%.1f,%.1f) size=(%.1f,%.1f) desired=(%.1f,%.1f) viewport=%.0fx%.0f inside=%d fits=%d%s"),
			Tag, *Block->GetText().ToString().TrimStartAndEnd().ReplaceCharWithEscapedChar(), Pos.X, Pos.Y, Size.X, Size.Y,
			Desired.X, Desired.Y, View.X, View.Y, bInside ? 1 : 0, bFits ? 1 : 0, *CardTrace));
	}

	bool ClickReleaseButton(const TSharedPtr<SButton>& Button, const TCHAR* Tag)
	{
		if (!Button.IsValid())
		{
			ReleaseUiTrace(FString::Printf(TEXT("UI PROOF CLICK tag=%s found=0"), Tag));
			return false;
		}
		const FGeometry Geometry = Button->GetTickSpaceGeometry();
		const FVector2D Center = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.5, 0.5));
		const FVector2D Size = Geometry.GetAbsoluteSize();
		const FVector2D View = ReleaseViewportSize();
		const bool bInside = Center.X >= 0.0 && Center.Y >= 0.0 && Center.X <= View.X && Center.Y <= View.Y;
		FPointerEvent MoveEvent(0, Center, Center, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		FSlateApplication::Get().ProcessMouseMoveEvent(MoveEvent, true);
		Button->OnMouseEnter(Geometry, MoveEvent);
		TSharedPtr<SWindow> Window = FSlateApplication::Get().FindWidgetWindow(Button.ToSharedRef());
		TSharedPtr<FGenericWindow> PlatformWindow = Window.IsValid() ? Window->GetNativeWindow() : nullptr;
		TSet<FKey> Pressed;
		Pressed.Add(EKeys::LeftMouseButton);
		FPointerEvent DownEvent(0, Center, Center, Pressed, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		const bool bDown = FSlateApplication::Get().ProcessMouseButtonDownEvent(PlatformWindow, DownEvent);
		FPointerEvent UpEvent(0, Center, Center, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		const bool bUp = FSlateApplication::Get().ProcessMouseButtonUpEvent(UpEvent);
		ReleaseUiTrace(FString::Printf(
			TEXT("UI PROOF CLICK tag=%s found=1 text=\"%s\" center=(%.1f,%.1f) size=(%.1f,%.1f) viewport=%.0fx%.0f inside=%d down=%d up=%d"),
			Tag, *ReleaseButtonText(Button), Center.X, Center.Y, Size.X, Size.Y, View.X, View.Y, bInside ? 1 : 0, bDown ? 1 : 0, bUp ? 1 : 0));
		return bDown && bUp && bInside;
	}

	bool FindReleaseWidgetBounds(const TSharedRef<SWidget>& Widget, const FName Type, FVector2D& OutPos, FVector2D& OutSize)
	{
		if (Widget->GetType() == Type)
		{
			const FGeometry Geometry = Widget->GetTickSpaceGeometry();
			OutPos = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
			OutSize = Geometry.GetAbsoluteSize();
			return true;
		}
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				if (FindReleaseWidgetBounds(Children->GetChildAt(Index), Type, OutPos, OutSize))
				{
					return true;
				}
			}
		}
		return false;
	}

	TSharedPtr<SWidget> FindReleaseWidgetOfType(const TSharedRef<SWidget>& Widget, const FName Type)
	{
		if (Widget->GetType() == Type)
		{
			return Widget;
		}
		if (FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				if (TSharedPtr<SWidget> Found = FindReleaseWidgetOfType(Children->GetChildAt(Index), Type))
				{
					return Found;
				}
			}
		}
		return nullptr;
	}

	bool ClickReleaseAt(const TSharedPtr<SWidget>& Root, const FVector2D& Point, const TCHAR* Tag)
	{
		const FVector2D View = ReleaseViewportSize();
		const bool bInside = Point.X >= 0.0 && Point.Y >= 0.0 && Point.X <= View.X && Point.Y <= View.Y;
		FPointerEvent MoveEvent(0, Point, Point, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		FSlateApplication::Get().ProcessMouseMoveEvent(MoveEvent, true);
		TSharedPtr<SWindow> Window = Root.IsValid() ? FSlateApplication::Get().FindWidgetWindow(Root.ToSharedRef())
			: FSlateApplication::Get().GetActiveTopLevelWindow();
		TSharedPtr<FGenericWindow> PlatformWindow = Window.IsValid() ? Window->GetNativeWindow() : nullptr;
		TSet<FKey> Pressed;
		Pressed.Add(EKeys::LeftMouseButton);
		FPointerEvent DownEvent(0, Point, Point, Pressed, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		const bool bDown = FSlateApplication::Get().ProcessMouseButtonDownEvent(PlatformWindow, DownEvent);
		FPointerEvent UpEvent(0, Point, Point, TSet<FKey>(), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
		const bool bUp = FSlateApplication::Get().ProcessMouseButtonUpEvent(UpEvent);
		ReleaseUiTrace(FString::Printf(
			TEXT("UI PROOF CLICK tag=%s point=(%.1f,%.1f) viewport=%.0fx%.0f inside=%d down=%d up=%d"),
			Tag, Point.X, Point.Y, View.X, View.Y, bInside ? 1 : 0, bDown ? 1 : 0, bUp ? 1 : 0));
		return bDown && bUp && bInside;
	}

	void CollectStatusTexts(const TSharedPtr<SWidget>& Root, const TCHAR* Tag)
	{
		if (!Root.IsValid())
		{
			return;
		}
		TArray<TSharedPtr<STextBlock>> Blocks;
		CollectReleaseTextBlocks(Root.ToSharedRef(), Blocks);
		const FVector2D View = ReleaseViewportSize();
		int32 Matches = 0;
		for (const TSharedPtr<STextBlock>& Block : Blocks)
		{
			const FString Text = Block->GetText().ToString().TrimStartAndEnd();
			if (!(Text.Contains(TEXT("Update")) || Text.Contains(TEXT("Version")) || Text.Contains(TEXT("aktuell"))
				|| Text.Contains(TEXT("fehlgeschlagen"))) || Text.Equals(TEXT("Nach Update suchen"), ESearchCase::IgnoreCase))
			{
				continue;
			}
			const FGeometry Geometry = Block->GetTickSpaceGeometry();
			const FVector2D Pos = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
			const FVector2D Size = Geometry.GetAbsoluteSize();
			if (Size.X < 1.0 || Size.Y < 1.0)
			{
				continue;
			}
			const bool bInside = Pos.X >= -1.0 && Pos.Y >= -1.0 && Pos.X + Size.X <= View.X + 1.0 && Pos.Y + Size.Y <= View.Y + 1.0;
			ReleaseUiTrace(FString::Printf(TEXT("UI PROOF STATUS tag=%s index=%d text=\"%s\" pos=(%.1f,%.1f) size=(%.1f,%.1f) viewport=%.0fx%.0f inside=%d"),
				Tag, Matches, *Text, Pos.X, Pos.Y, Size.X, Size.Y, View.X, View.Y, bInside ? 1 : 0));
			++Matches;
		}
		ReleaseUiTrace(FString::Printf(TEXT("UI PROOF STATUS tag=%s matches=%d"), Tag, Matches));
	}
#if !UE_BUILD_SHIPPING
	// Mobile state proof helpers: clip-aware collection so buttons scrolled out
	// of the recipe strip are not reported as off-screen controls.
	void CollectMobileStateWidgets(const TSharedRef<SWidget>& Widget, const FString& Group, FBox2D Clip, bool bHasClip,
		TArray<WS2HudLayout::FSnapshotButton>& Buttons, TArray<WS2HudLayout::FSnapshotText>& Texts,
		bool& bSlapVisible, bool& bSlapEnabled, TSet<const SWidget*>& Visited)
	{
		if (!Widget->GetVisibility().IsVisible())
		{
			return;
		}
		Visited.Add(&Widget.Get());
		const FGeometry Geo = Widget->GetTickSpaceGeometry();
		const FVector2D Pos = Geo.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
		const FVector2D Size = Geo.GetAbsoluteSize();
		const bool bHasArea = Size.X > 0.5f && Size.Y > 0.5f;
		const FBox2D Rect(Pos, Pos + Size);
		if (bHasArea && bHasClip)
		{
			FBox2D Intersect = Rect;
			if (!Intersect.Intersect(Clip) || Intersect.Max.X - Intersect.Min.X <= 0.5f || Intersect.Max.Y - Intersect.Min.Y <= 0.5f)
			{
				return;
			}
		}
		FBox2D NextClip = Clip;
		bool bNextHasClip = bHasClip;
		const EWidgetClipping Clipping = Widget->GetClipping();
		if (bHasArea && (Clipping == EWidgetClipping::ClipToBounds || Clipping == EWidgetClipping::ClipToBoundsWithoutIntersecting
			|| Clipping == EWidgetClipping::ClipToBoundsAlways || Clipping == EWidgetClipping::OnDemand))
		{
			if (Clipping == EWidgetClipping::ClipToBoundsWithoutIntersecting || !bHasClip)
			{
				NextClip = Rect;
			}
			else
			{
				NextClip = Clip;
				if (!NextClip.Intersect(Rect)) return;
			}
			bNextHasClip = true;
			if (NextClip.Max.X - NextClip.Min.X <= 0.5f || NextClip.Max.Y - NextClip.Min.Y <= 0.5f) return;
		}
		const FName Type = Widget->GetType();
		if (bHasArea && (Type == FName(TEXT("SButton")) || Type == FName(TEXT("SWS2FocusButton"))))
		{
			TSharedRef<SButton> Button = StaticCastSharedRef<SButton>(Widget);
			WS2HudLayout::FSnapshotButton Entry;
			Entry.Group = Group;
			Entry.Text = ReleaseButtonText(Button);
			Entry.Accessible = Button->GetAccessibleText().ToString();
			Entry.X = Pos.X; Entry.Y = Pos.Y; Entry.W = Size.X; Entry.H = Size.Y;
			Entry.bEnabled = Button->IsEnabled();
			Entry.bTextInside = ReleaseButtonTextInside(Button);
			Entry.bTextFits = ReleaseButtonTextFits(Button);
			if (Group == TEXT("touch") && Entry.Accessible.Contains(TEXT("Schelle am Mitspieler")))
			{
				bSlapVisible = true;
				bSlapEnabled = Button->IsEnabled();
			}
			Buttons.Add(Entry);
		}
		else if (Type == FName(TEXT("STextBlock")))
		{
			TSharedPtr<STextBlock> Block = StaticCastSharedRef<STextBlock>(Widget);
			const FString Text = Block->GetText().ToString().TrimStartAndEnd();
			if (!Text.IsEmpty() && bHasArea)
			{
				const float Scale = Geo.GetAccumulatedLayoutTransform().GetScale();
				const FVector2D Desired = Block->GetDesiredSize() * Scale;
				WS2HudLayout::FSnapshotText Entry;
				Entry.Role = Group;
				Entry.Text = Text;
				Entry.X = Pos.X; Entry.Y = Pos.Y; Entry.W = Size.X; Entry.H = Size.Y;
				Entry.DesiredW = Desired.X; Entry.DesiredH = Desired.Y;
				Entry.bFits = ReleaseDesiredFits(Size, Desired);
				Texts.Add(Entry);
			}
		}
		if (const FChildren* Children = Widget->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				CollectMobileStateWidgets(ConstCastSharedRef<SWidget>(Children->GetChildAt(Index)), Group, NextClip, bNextHasClip,
					Buttons, Texts, bSlapVisible, bSlapEnabled, Visited);
			}
		}
	}

	bool MobileStateVisibleRect(const TSharedPtr<SWidget>& Widget, const FString& Name, WS2HudLayout::FSnapshotRect& Out,
		const TSet<const SWidget*>* Visited = nullptr)
	{
		if (!Widget.IsValid() || !Widget->GetVisibility().IsVisible()) return false;
		if (Visited && !Visited->Contains(Widget.Get())) return false;
		const FGeometry Geo = Widget->GetTickSpaceGeometry();
		const FVector2D Pos = Geo.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
		const FVector2D Size = Geo.GetAbsoluteSize();
		if (Size.X <= 1.0f || Size.Y <= 1.0f) return false;
		Out.Name = Name;
		Out.X = Pos.X; Out.Y = Pos.Y; Out.W = Size.X; Out.H = Size.Y;
		return true;
	}

	void BuildMobileStateSnapshot(const FString& StateName, const TSharedPtr<SWS2Hud>& Hud, const TSharedPtr<SWidget>& Touch,
		const TSharedPtr<FWS2RunState>& HudState, const TSharedPtr<SWidget>& ChatWidget, WS2HudLayout::FMobileStateSnapshot& Out)
	{
		Out = WS2HudLayout::FMobileStateSnapshot();
		Out.State = StateName;
		const FVector2D View = ReleaseViewportSize();
		Out.ViewportW = View.X;
		Out.ViewportH = View.Y;
		Out.TextPercent = WS2InterfaceStyle::TextPercent();
		Out.bWaiting = HudState.IsValid() && HudState->bWaitingForShopPeers;
		Out.bLevelUp = HudState.IsValid() && HudState->bLevelUp;
		Out.OfferCount = HudState.IsValid() ? HudState->ShopOffers.Num() : 0;
		Out.TopCardsReason = Out.bWaiting ? TEXT("waiting_on_peers") : TEXT("unmeasured");
		if (!Hud.IsValid()) return;
		bool bSlapVisible = false;
		bool bSlapEnabled = false;
		TSet<const SWidget*> Visited;
		CollectMobileStateWidgets(StaticCastSharedPtr<SWidget>(Hud).ToSharedRef(), TEXT("hud"), FBox2D(ForceInit), false,
			Out.Buttons, Out.Texts, bSlapVisible, bSlapEnabled, Visited);
		if (Touch.IsValid())
		{
			bool bTouchVisible = false;
			bool bTouchEnabled = false;
			TSet<const SWidget*> TouchVisited;
			CollectMobileStateWidgets(Touch.ToSharedRef(), TEXT("touch"), FBox2D(ForceInit), false,
				Out.Buttons, Out.Texts, bTouchVisible, bTouchEnabled, TouchVisited);
			if (bTouchVisible)
			{
				bSlapVisible = true;
				bSlapEnabled = bTouchEnabled;
			}
		}
		Out.bSlapVisible = bSlapVisible;
		Out.bSlapEnabled = bSlapEnabled;
#if !UE_BUILD_SHIPPING
		if (ChatWidget.IsValid())
		{
			const TSharedPtr<SButton> ChatButton = FindReleaseButton(ChatWidget, TEXT("Chat"), false);
			if (ChatButton.IsValid() && ChatButton->GetVisibility().IsVisible())
			{
				const FGeometry ChatGeo = ChatButton->GetTickSpaceGeometry();
				const FVector2D ChatPos = ChatGeo.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
				const FVector2D ChatSize = ChatGeo.GetAbsoluteSize();
				if (ChatSize.X > 1.0f && ChatSize.Y > 1.0f)
				{
					Out.LanChatCorner.Name = TEXT("chat");
					Out.LanChatCorner.X = ChatPos.X;
					Out.LanChatCorner.Y = ChatPos.Y;
					Out.LanChatCorner.W = ChatSize.X;
					Out.LanChatCorner.H = ChatSize.Y;
					Out.bLanChatCornerVisible = true;
				}
			}
		}
#endif
		for (const WS2HudLayout::FSnapshotText& Text : Out.Texts)
		{
			if (Text.Text.Contains(TEXT("ERSTE SCHRITTE")) || Text.Text.Contains(TEXT("Tipp ausblenden")))
			{
				Out.bOnboardingVisible = true;
			}
		}
		TSharedPtr<SWidget> Shop = Hud->GetMobileProofShopWidget();
		Out.bShopVisible = MobileStateVisibleRect(Shop, TEXT("shop"), Out.Shop, &Visited);
		if (!Out.bShopVisible) return;
		TArray<TPair<FString, TSharedPtr<SWidget>>> Sections;
		Hud->GetMobileProofSectionWidgets(Sections);
		for (const TPair<FString, TSharedPtr<SWidget>>& Section : Sections)
		{
			WS2HudLayout::FSnapshotRect Rect;
			if (MobileStateVisibleRect(Section.Value, Section.Key, Rect, &Visited)) Out.Sections.Add(Rect);
		}
		TArray<TPair<FString, TSharedPtr<SWidget>>> TopCards;
		Hud->GetMobileProofTopCardWidgets(TopCards);
		for (const TPair<FString, TSharedPtr<SWidget>>& Card : TopCards)
		{
			WS2HudLayout::FSnapshotRect Rect;
			if (MobileStateVisibleRect(Card.Value, Card.Key, Rect, &Visited)) Out.TopCards.Add(Rect);
		}
		// Conscious hiding must be measured: all four known top cards (left, wave,
		// preview, stats) were evaluated and none is visible while the shop is open.
		Out.TopCardsCandidates = TopCards.Num();
		Out.bTopCardsHiddenByDesign = HudState.IsValid() && HudState->bShopOpen && !Out.bWaiting
			&& TopCards.Num() == 4 && Out.TopCards.Num() == 0;
		if (Out.bTopCardsHiddenByDesign)
		{
			Out.TopCardsReason = TEXT("shop_open");
		}
		TArray<TSharedPtr<SWidget>> CardWidgets;
		Hud->GetMobileProofCardWidgets(CardWidgets);
		for (int32 Index = 0; Index < CardWidgets.Num(); ++Index)
		{
			WS2HudLayout::FSnapshotRect Rect;
			if (MobileStateVisibleRect(CardWidgets[Index], FString::Printf(TEXT("card%d"), Index), Rect, &Visited)) Out.Cards.Add(Rect);
		}
		TArray<TSharedPtr<STextBlock>> EffectBlocks;
		Hud->GetMobileProofEffectTexts(EffectBlocks);
		for (int32 Index = 0; Index < EffectBlocks.Num(); ++Index)
		{
			const TSharedPtr<STextBlock>& Block = EffectBlocks[Index];
			if (!Block.IsValid() || !Block->GetVisibility().IsVisible() || !Visited.Contains(Block.Get())) continue;
			if (!CardWidgets.IsValidIndex(Index) || !CardWidgets[Index].IsValid() || !CardWidgets[Index]->GetVisibility().IsVisible()) continue;
			const FString Text = Block->GetText().ToString().TrimStartAndEnd();
			if (Text.IsEmpty()) continue;
			const FGeometry Geo = Block->GetTickSpaceGeometry();
			const FVector2D Pos = Geo.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
			const FVector2D Size = Geo.GetAbsoluteSize();
			if (Size.X <= 1.0f || Size.Y <= 1.0f) continue;
			const float Scale = Geo.GetAccumulatedLayoutTransform().GetScale();
			const FVector2D Desired = Block->GetDesiredSize() * Scale;
			WS2HudLayout::FSnapshotText Effect;
			Effect.Role = TEXT("effect");
			Effect.Text = Text;
			Effect.X = Pos.X; Effect.Y = Pos.Y; Effect.W = Size.X; Effect.H = Size.Y;
			Effect.DesiredW = Desired.X; Effect.DesiredH = Desired.Y;
			Effect.bFits = ReleaseDesiredFits(Size, Desired);
			Out.Effects.Add(Effect);
		}
		const auto AddProofText = [&](const TSharedPtr<STextBlock>& Block, const FString& Role, TArray<WS2HudLayout::FSnapshotText>& OutArray)
		{
			if (!Block.IsValid() || !Block->GetVisibility().IsVisible() || !Visited.Contains(Block.Get())) return;
			const FString Text = Block->GetText().ToString().TrimStartAndEnd();
			if (Text.IsEmpty()) return;
			const FGeometry Geo = Block->GetTickSpaceGeometry();
			const FVector2D Pos = Geo.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
			const FVector2D Size = Geo.GetAbsoluteSize();
			if (Size.X <= 1.0f || Size.Y <= 1.0f) return;
			const float Scale = Geo.GetAccumulatedLayoutTransform().GetScale();
			const FVector2D Desired = Block->GetDesiredSize() * Scale;
			WS2HudLayout::FSnapshotText Entry;
			Entry.Role = Role;
			Entry.Text = Text;
			Entry.X = Pos.X; Entry.Y = Pos.Y; Entry.W = Size.X; Entry.H = Size.Y;
			Entry.DesiredW = Desired.X; Entry.DesiredH = Desired.Y;
			Entry.bFits = ReleaseDesiredFits(Size, Desired);
			OutArray.Add(Entry);
		};
		TArray<TSharedPtr<STextBlock>> TitleBlocks;
		Hud->GetMobileProofTitleTexts(TitleBlocks);
		for (const TSharedPtr<STextBlock>& Block : TitleBlocks) AddProofText(Block, TEXT("title"), Out.Titles);
		TArray<TSharedPtr<STextBlock>> PriceBlocks;
		Hud->GetMobileProofPriceTexts(PriceBlocks);
		for (const TSharedPtr<STextBlock>& Block : PriceBlocks) AddProofText(Block, TEXT("price"), Out.Prices);
		Out.RecipePage = Hud->GetMobileRecipePage() + 1;
		Out.RecipeCount = Hud->GetMobileRecipeCount();
		TArray<TPair<FString, TSharedPtr<STextBlock>>> RecipeBlocks;
		Hud->GetMobileProofRecipeTexts(RecipeBlocks);
		for (const TPair<FString, TSharedPtr<STextBlock>>& Pair : RecipeBlocks)
		{
			AddProofText(Pair.Value, Pair.Key, Out.Recipes);
		}
	}
#endif
}

void AWS2PlayerController::TickReleaseProof()
{
	const FString& Mode = ReleaseUiMode();
	UWorld* World = GetWorld();
	if (!World || !IsLocalController())
	{
		return;
	}
	TickMobileHudStateProof();
	const double Now = FPlatformTime::Seconds();
	FViewport* Viewport = World->GetGameViewport() ? World->GetGameViewport()->GetGameViewport() : nullptr;

	// Verification-only: stretch game time for multi-frame telegraph captures.
	// Each 1080p screenshot takes long enough that several shots do not fit
	// into the 0.64 s warning lead at normal speed.
	{
		// Re-applied every tick: hit-stop end in the game mode resets the global
		// dilation to 1.0, which would otherwise cancel the proof slow motion.
		float SlowFactor = 0.f;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2proofslowmo="), SlowFactor) && SlowFactor >= 0.02f && SlowFactor < 1.f)
		{
			AWS2GameMode* SlowGame = World->GetAuthGameMode<AWS2GameMode>();
			const AWS2GameState* SlowState = World->GetGameState<AWS2GameState>();
			if (SlowGame && SlowState && SlowState->bRunStarted)
			{
				static int32 SlowWave = -1;
				static float SlowWaveLeft = 0.f;
				static bool bParsedSlow = false;
				static bool bSlowLogged = false;
				if (!bParsedSlow)
				{
					bParsedSlow = true;
					FParse::Value(FCommandLine::Get(), TEXT("ws2proofslowmowave="), SlowWave);
					FParse::Value(FCommandLine::Get(), TEXT("ws2proofslowmowaveleft="), SlowWaveLeft);
				}
				UWS2WaveDirector* SlowDirector = SlowGame->GetDirector();
				bool bReady = true;
				if (SlowWave > 0 || SlowWaveLeft > 0.f)
				{
					bReady = SlowDirector && SlowDirector->IsWaveActive()
						&& (SlowWave <= 0 || SlowDirector->GetWave() >= SlowWave)
						&& (SlowWaveLeft <= 0.f || SlowDirector->GetWaveTimeLeft() <= SlowWaveLeft);
				}
				if (bReady && !FMath::IsNearlyEqual(UGameplayStatics::GetGlobalTimeDilation(World), SlowFactor, 0.005f))
				{
					UGameplayStatics::SetGlobalTimeDilation(World, SlowFactor);
					if (!bSlowLogged)
					{
						bSlowLogged = true;
						ReleaseUiTrace(FString::Printf(TEXT("PROOF SLOWMO factor=%.2f wave=%d waveGate=%d waveLeftGate=%.1f waveLeft=%.1f"),
							SlowFactor, SlowDirector ? SlowDirector->GetWave() : -1, SlowWave, SlowWaveLeft,
							SlowDirector ? SlowDirector->GetWaveTimeLeft() : -1.f));
					}
				}
			}
		}
	}

	// Reproducible clean-profile check of the multiplayer lobby default state:
	// fresh -UserDir (no RelayServer keys) must show the standard relay, its
	// endpoint and the reset button without any override.
	if (WS2_PROOF_FLAG("ws2relaylobbyproof"))
	{
		struct FRelayLobbyProof
		{
			int32 Stage = 0;
			double At = 0.0;
			double StartedAt = 0.0;
			bool bPassed = false;
			FString Detail;
		};
		static FRelayLobbyProof LobbyProof;
		if (LobbyProof.Stage == 0)
		{
			LobbyProof.StartedAt = Now;
			ShowMultiplayerMenu();
			LobbyProof.At = Now + 1.0;
			LobbyProof.Stage = 1;
			return;
		}
		if (LobbyProof.Stage == 1)
		{
			if (Now < LobbyProof.At || !MenuWidget.IsValid())
			{
				if (Now - LobbyProof.StartedAt > 20.0)
				{
					ReleaseUiTrace(TEXT("RELAY LOBBY PROOF FAIL reason=menu_missing"));
					LobbyProof.Stage = 6;
					LobbyProof.At = Now + 0.3;
				}
				return;
			}
			// The multiplayer relay block is shown in the confirmed-hero state,
			// exactly like a player opening the internet lobby.
			LobbyProof.At = Now + 0.8;
			LobbyProof.Stage = 2;
			return;
		}
		if (LobbyProof.Stage == 2)
		{
			if (Now < LobbyProof.At || !MenuWidget.IsValid())
			{
				if (Now - LobbyProof.StartedAt > 20.0)
				{
					ReleaseUiTrace(TEXT("RELAY LOBBY PROOF FAIL reason=relay_section_missing"));
					LobbyProof.Stage = 6;
					LobbyProof.At = Now + 0.3;
				}
				return;
			}
			// The relay block sits below the hero picker in the lobby scroll box.
			if (const TSharedPtr<SScrollBox> Scroll = FindReleaseScrollBox(MenuWidget.ToSharedRef()))
			{
				Scroll->ScrollToEnd();
			}
			LobbyProof.At = Now + 0.8;
			LobbyProof.Stage = 3;
			return;
		}
		if (LobbyProof.Stage == 3)
		{
			if (Now < LobbyProof.At || !MenuWidget.IsValid())
			{
				return;
			}
			const TSharedPtr<SWidget> Root = MenuWidget;
			const TSharedPtr<STextBlock> Title = FindReleaseTextBlock(Root, TEXT("PARTIE EINRICHTEN"));
			const TSharedPtr<SButton> StandardButton = FindReleaseButton(Root, TEXT("STANDARD-RELAY VERWENDEN"));
			const TSharedPtr<STextBlock> RelayStatus = FindReleaseTextBlock(Root, TEXT("Relay: Standard"));
			const FString StatusText = RelayStatus.IsValid() ? RelayStatus->GetText().ToString() : FString();
			const FString ExpectedEndpoint = WS2NetRelay::StandardRelayEndpoint();
			const bool bHasEndpoint = StatusText.Contains(ExpectedEndpoint);
			const bool bHasDefaultState = StatusText.Contains(TEXT("Standard-Relay voreingestellt"));
			const bool bButtonFound = StandardButton.IsValid() && StandardButton->IsEnabled();
			LogReleaseButton(TEXT("relay_lobby_standard"), StandardButton);
			if (RelayStatus.IsValid())
			{
				if (const TSharedPtr<SScrollBox> Scroll = FindReleaseScrollBox(MenuWidget.ToSharedRef()))
				{
					Scroll->ScrollDescendantIntoView(StaticCastSharedPtr<SWidget>(RelayStatus).ToSharedRef(), false,
						EDescendantScrollDestination::Center);
				}
			}
			LobbyProof.bPassed = Title.IsValid() && bButtonFound && bHasEndpoint && bHasDefaultState;
			LobbyProof.Detail = FString::Printf(
				TEXT("result=%s title=%d button=%d endpoint=\"%s\" endpointShown=%d defaultState=%d status=\"%s\""),
				LobbyProof.bPassed ? TEXT("PASS") : TEXT("FAIL"), Title.IsValid() ? 1 : 0, bButtonFound ? 1 : 0,
				*ExpectedEndpoint, bHasEndpoint ? 1 : 0, bHasDefaultState ? 1 : 0,
				*StatusText.ReplaceCharWithEscapedChar());
			ReleaseUiTrace(FString::Printf(TEXT("RELAY LOBBY PROOF STATE %s"), *LobbyProof.Detail));
			LobbyProof.At = Now + 0.6;
			LobbyProof.Stage = 4;
			return;
		}
		if (LobbyProof.Stage == 4)
		{
			if (Now < LobbyProof.At)
			{
				return;
			}
			FString ShotName;
			if (FParse::Value(FCommandLine::Get(), TEXT("ws2lobbyproofshot="), ShotName) && !ShotName.IsEmpty())
			{
				RequestReleaseShot(ReleaseShotPath(ShotName), TEXT("relay_lobby"));
			}
			LobbyProof.At = Now + 1.0;
			LobbyProof.Stage = 5;
			return;
		}
		if (LobbyProof.Stage == 5)
		{
			if (Now < LobbyProof.At || FScreenshotRequest::IsScreenshotRequested())
			{
				return;
			}
			ReleaseUiTrace(FString::Printf(TEXT("RELAY LOBBY PROOF DONE %s"), *LobbyProof.Detail));
			LobbyProof.Stage = 6;
			LobbyProof.At = Now + 0.3;
			return;
		}
		if (LobbyProof.Stage == 6 && Now >= LobbyProof.At && !FScreenshotRequest::IsScreenshotRequested())
		{
			LobbyProof.Stage = 6;
			LobbyProof.At = Now + 1e18;
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
		return;
	}

#if !UE_BUILD_SHIPPING
	if (Mode == TEXT("shoprows"))
	{
		// Rendered proof of the shop with an item that has more than four compare
		// rows: normal cards, the tall card at scroll top and the real scrolled end.
		struct FShopRowsProof
		{
			int32 Stage = 0;
			int32 Fails = 0;
			int32 Shots = 0;
			double At = 0.0;
			double StartedAt = 0.0;
			double ShotAt = 0.0;
			double QuitAt = 0.0;
			FString Layout;
			FString ShotPath;
			// The measured shop must keep the same HUD widget for the whole proof;
			// a rebuilt HUD (menu overlay, reset) invalidates the comparison.
			TWeakPtr<SWS2Hud> Hud;
			FSlateRect NormalPanel;
			FSlateRect NormalRegion;
			FSlateRect NormalCards[4];
			int32 NormalRows[4] = { 0, 0, 0, 0 };
			float NormalScale = 0.f;
			float NormalRelScale = 1.f;
			float TallScale = 1.f;
			double TallReadyAt = 0.0;
			FSlateRect TallRow7Before;
		};
		static FShopRowsProof Proof;
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 90 && Now >= Proof.QuitAt && !FScreenshotRequest::IsScreenshotRequested())
			{
				Proof.Stage = 91;
				ReleaseUiTrace(FString::Printf(TEXT("SHOP ROWS PROOF QUIT layout=%s fails=%d"), *Proof.Layout, Proof.Fails));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		const auto Fail = [](const FString& Reason)
		{
			++Proof.Fails;
			ReleaseUiTrace(FString::Printf(TEXT("SHOP ROWS PROOF FAIL layout=%s stage=%d reason=%s"), *Proof.Layout, Proof.Stage, *Reason));
		};
		const auto Finish = [Now]()
		{
			ReleaseUiTrace(FString::Printf(TEXT("SHOP ROWS PROOF DONE layout=%s result=%s fails=%d shots=%d"), *Proof.Layout,
				Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails, Proof.Shots));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.5;
		};
		const auto AbsRect = [](const TSharedPtr<SWidget>& Widget, FSlateRect& Out) -> bool
		{
			if (!Widget.IsValid() || !Widget->GetVisibility().IsVisible()) return false;
			const FGeometry Geometry = Widget->GetTickSpaceGeometry();
			const FVector2D Pos = Geometry.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
			const FVector2D Size = Geometry.GetAbsoluteSize();
			if (Size.X <= 1.0 || Size.Y <= 1.0) return false;
			Out = FSlateRect(Pos.X, Pos.Y, Pos.X + Size.X, Pos.Y + Size.Y);
			return true;
		};
		const auto RectW = [](const FSlateRect& Rect) { return Rect.Right - Rect.Left; };
		const auto RectH = [](const FSlateRect& Rect) { return Rect.Bottom - Rect.Top; };
		const auto RectText = [&RectW, &RectH](const FSlateRect& Rect)
		{
			return FString::Printf(TEXT("%.1f,%.1f,%.1f,%.1f"), Rect.Left, Rect.Top, RectW(Rect), RectH(Rect));
		};
		const auto SameRect = [](const FSlateRect& A, const FSlateRect& B, float Tolerance)
		{
			return FMath::Abs(A.Left - B.Left) <= Tolerance && FMath::Abs(A.Top - B.Top) <= Tolerance
				&& FMath::Abs(A.Right - B.Right) <= Tolerance && FMath::Abs(A.Bottom - B.Bottom) <= Tolerance;
		};
		const auto InsideRect = [](const FSlateRect& Inner, const FSlateRect& Outer, float Tolerance)
		{
			return Inner.Left >= Outer.Left - Tolerance && Inner.Top >= Outer.Top - Tolerance
				&& Inner.Right <= Outer.Right + Tolerance && Inner.Bottom <= Outer.Bottom + Tolerance;
		};
		// A normal card keeps its top/height; the visible scroll bar can take a
		// few pixels of row width, so horizontal edges get a wider tolerance.
		const auto SameCard = [](const FSlateRect& A, const FSlateRect& B, float Horizontal, float Vertical)
		{
			return FMath::Abs(A.Top - B.Top) <= Vertical && FMath::Abs(A.Bottom - B.Bottom) <= Vertical
				&& FMath::Abs(A.Left - B.Left) <= Horizontal && FMath::Abs(A.Right - B.Right) <= Horizontal;
		};
		AWS2GameMode* Game = World->GetAuthGameMode<AWS2GameMode>();
		AWS2PlayerPawn* Buyer = Cast<AWS2PlayerPawn>(GetPawn());
		if (Proof.StartedAt == 0.0)
		{
			Proof.StartedAt = Now;
		}
		if (!IsLocalController() || !HudWidget.IsValid() || !HudState.IsValid() || !Game || !IsValid(Buyer)
			|| HasRunOutcome() || bMenuVisible)
		{
			if (Now - Proof.StartedAt > 45.0)
			{
				Fail(TEXT("run_or_hud_timeout"));
				Finish();
			}
			return;
		}
		if (Proof.Hud.IsValid() && Proof.Hud.Pin() != HudWidget)
		{
			Fail(TEXT("hud_rebuilt_during_shop_proof"));
			Finish();
			return;
		}
		if (Proof.Stage > 0 && Now - Proof.StartedAt > 60.0)
		{
			Fail(TEXT("proof_timeout"));
			Finish();
			return;
		}
		const auto WaitShot = [&Fail, Now]() -> bool
		{
			if (Now - Proof.ShotAt < 0.25) return true;
			if (FScreenshotRequest::IsScreenshotRequested() && Now - Proof.ShotAt < 12.0) return true;
			if (!IFileManager::Get().FileExists(*Proof.ShotPath))
			{
				if (Now - Proof.ShotAt < 12.0) return true;
				Fail(TEXT("shot_missing"));
				return false;
			}
			return false;
		};
		switch (Proof.Stage)
		{
		case 0:
		{
			Proof.Layout = HudWidget->IsMobileLayout() ? TEXT("mobile") : TEXT("desktop");
			if (!Game->ApplyProofShopRows(Buyer, false))
			{
				if (Now - Proof.StartedAt > 45.0)
				{
					Fail(TEXT("shop_open_failed"));
					Finish();
				}
				return;
			}
			Proof.Hud = HudWidget;
			const FVector2D View = ReleaseViewportSize();
			ReleaseUiTrace(FString::Printf(TEXT("SHOP ROWS PROOF BEGIN layout=%s viewport=%.0fx%.0f"), *Proof.Layout, View.X, View.Y));
			Proof.At = Now + 1.0;
			Proof.Stage = 1;
			return;
		}
		case 1:
		{
			if (Now < Proof.At) return;
			if (!HudState->bShopOpen || HudState->ShopOffers.Num() != 4 || HudWidget->GetShopCompareRowCountForTest(0) != 4)
			{
				if (Now - Proof.StartedAt > 50.0)
				{
					Fail(TEXT("normal_shop_timeout"));
					Finish();
				}
				return;
			}
			const FVector2D View = ReleaseViewportSize();
			const TSharedPtr<SWidget> Panel = HudWidget->GetShopPanelWidgetForTest();
			const TSharedPtr<SScrollBox> Scroll = HudWidget->GetShopCardsRegionWidgetForTest();
			FSlateRect PanelRect, RegionRect, RowRect, CardsRect[4];
			bool bGeometry = AbsRect(Panel, PanelRect) && AbsRect(Scroll, RegionRect)
				&& AbsRect(HudWidget->GetShopCardsRowWidgetForTest(), RowRect);
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const bool bCard = AbsRect(HudWidget->GetShopCardWidgetForTest(Index), CardsRect[Index]);
				bGeometry &= bCard;
				Proof.NormalCards[Index] = bCard ? CardsRect[Index] : FSlateRect();
				Proof.NormalRows[Index] = HudWidget->GetShopCompareRowCountForTest(Index);
			}
			// Wait for the normal layout to settle (slow software frames) before measuring:
			// no cap, and every card at the natural row height (as before extra rows).
			bool bCardsAtRowHeight = true;
			for (int32 Index = 0; Index < 4; ++Index)
			{
				bCardsAtRowHeight &= FMath::Abs(RectH(CardsRect[Index]) - RectH(RowRect)) <= 1.5f;
			}
			if ((!bGeometry || !bCardsAtRowHeight || FMath::Abs(RectH(RegionRect) - RectH(RowRect)) > 1.5f
				|| HudWidget->GetShopCardsHeightLimitForTest() > 0.5f) && Now - Proof.At < 8.0)
			{
				return;
			}
			if (!bGeometry) Fail(TEXT("normal_geometry_missing"));
			const float Scale = Panel.IsValid() ? Panel->GetTickSpaceGeometry().GetAccumulatedLayoutTransform().GetScale() : 0.f;
			const float RootScale = HudWidget->GetTickSpaceGeometry().GetAccumulatedLayoutTransform().GetScale();
			const float RelScale = RootScale > 0.01f ? Scale / RootScale : 0.f;
			Proof.NormalScale = Scale;
			Proof.NormalRelScale = RelScale;
			Proof.NormalPanel = PanelRect;
			Proof.NormalRegion = RegionRect;
			const float Limit = HudWidget->GetShopCardsHeightLimitForTest();
			ReleaseUiTrace(FString::Printf(
				TEXT("SHOP ROWS PROOF normal layout=%s viewport=%.0fx%.0f rows=%d,%d,%d,%d limit=%.1f minrow=%.1f desired=%.1f,%.1f,%.1f,%.1f scale=%.3f root=%.3f rel=%.3f panel=%s region=%s row=%s cards=%s;%s;%s;%s"),
				*Proof.Layout, View.X, View.Y, Proof.NormalRows[0], Proof.NormalRows[1], Proof.NormalRows[2], Proof.NormalRows[3],
				Limit, HudWidget->GetShopCardsRowMinHeightForTest(),
				HudWidget->GetShopCardWidgetForTest(0)->GetDesiredSize().Y, HudWidget->GetShopCardWidgetForTest(1)->GetDesiredSize().Y,
				HudWidget->GetShopCardWidgetForTest(2)->GetDesiredSize().Y, HudWidget->GetShopCardWidgetForTest(3)->GetDesiredSize().Y,
				Scale, RootScale, RelScale, *RectText(PanelRect), *RectText(RegionRect), *RectText(RowRect),
				*RectText(CardsRect[0]), *RectText(CardsRect[1]), *RectText(CardsRect[2]), *RectText(CardsRect[3])));
			if (Proof.NormalRows[0] != 4) Fail(TEXT("normal_target_row_count"));
			for (int32 Index = 1; Index < 4; ++Index)
			{
				if (Proof.NormalRows[Index] < 1 || Proof.NormalRows[Index] > 4) Fail(TEXT("normal_card_over_four_rows"));
			}
			if (Limit > 0.5f) Fail(TEXT("normal_limit_not_zero"));
			if (FMath::Abs(RectH(RegionRect) - RectH(RowRect)) > 1.5f) Fail(TEXT("normal_region_not_natural_height"));
			if (RelScale < WS2HudLayout::Constants::MinReadableShopScale) Fail(TEXT("normal_scale_unreadable"));
			if (Scroll.IsValid() && Scroll->GetScrollOffset() > 1.0f) Fail(TEXT("normal_scroll_offset"));
			if (!InsideRect(PanelRect, FSlateRect(0.f, 0.f, View.X, View.Y), 1.0f)) Fail(TEXT("normal_panel_outside_viewport"));
			Proof.ShotPath = ReleaseShotPath(FString::Printf(TEXT("shoprows_%s_normal.png"), *Proof.Layout));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("shoprows_normal"))) Fail(TEXT("normal_shot_request_failed"));
			Proof.ShotAt = Now;
			Proof.Stage = 2;
			return;
		}
		case 2:
		{
			if (WaitShot()) return;
			++Proof.Shots;
			ReleaseUiTrace(FString::Printf(TEXT("SHOP ROWS PROOF shot layout=%s name=normal path=%s"), *Proof.Layout, *Proof.ShotPath));
			if (!Game->ApplyProofShopRows(Buyer, true))
			{
				Fail(TEXT("tall_apply_failed"));
				Finish();
				return;
			}
			Proof.At = Now + 1.2;
			Proof.Stage = 3;
			return;
		}
		case 3:
		{
			if (Now < Proof.At) return;
			const TSharedPtr<SWidget> Panel = HudWidget->GetShopPanelWidgetForTest();
			const TSharedPtr<SScrollBox> Scroll = HudWidget->GetShopCardsRegionWidgetForTest();
			FSlateRect PanelRect, RegionRect, RowRect, CardsRect[4];
			bool bGeometry = AbsRect(Panel, PanelRect) && AbsRect(Scroll, RegionRect)
				&& AbsRect(HudWidget->GetShopCardsRowWidgetForTest(), RowRect);
			for (int32 Index = 0; Index < 4; ++Index)
			{
				bGeometry &= AbsRect(HudWidget->GetShopCardWidgetForTest(Index), CardsRect[Index]);
			}
			const float Scale = Panel.IsValid() ? Panel->GetTickSpaceGeometry().GetAccumulatedLayoutTransform().GetScale() : 0.f;
			const float RootScale = HudWidget->GetTickSpaceGeometry().GetAccumulatedLayoutTransform().GetScale();
			const float RelScale = RootScale > 0.01f ? Scale / RootScale : 0.f;
			Proof.TallScale = Scale;
			const float Limit = HudWidget->GetShopCardsHeightLimitForTest();
			const int32 Rows[4] = {
				HudWidget->GetShopCompareRowCountForTest(0), HudWidget->GetShopCompareRowCountForTest(1),
				HudWidget->GetShopCompareRowCountForTest(2), HudWidget->GetShopCompareRowCountForTest(3) };
			// Wait until the tall state has settled: eight rows, a measured cap and
			// the same panel, region and normal cards as the normal shop.
			const bool bSettled = bGeometry && Rows[0] == 8 && Limit > 1.f
				&& SameRect(PanelRect, Proof.NormalPanel, 1.5f) && SameRect(RegionRect, Proof.NormalRegion, 2.0f)
				&& FMath::Abs(CardsRect[0].Left - Proof.NormalCards[0].Left) <= 1.5f
				&& FMath::Abs(CardsRect[0].Top - Proof.NormalCards[0].Top) <= 1.5f
				&& SameCard(CardsRect[1], Proof.NormalCards[1], 14.0f, 1.5f)
				&& SameCard(CardsRect[2], Proof.NormalCards[2], 14.0f, 1.5f)
				&& SameCard(CardsRect[3], Proof.NormalCards[3], 14.0f, 1.5f);
			if (!bSettled)
			{
				Proof.TallReadyAt = 0.0;
				if (Now - Proof.At < 8.0) return;
			}
			else if (Proof.TallReadyAt == 0.0)
			{
				Proof.TallReadyAt = Now + 0.25;
				return;
			}
			else if (Now < Proof.TallReadyAt)
			{
				return;
			}
			if (!bGeometry) Fail(TEXT("tall_geometry_missing"));
			ReleaseUiTrace(FString::Printf(
				TEXT("SHOP ROWS PROOF tall layout=%s rows=%d,%d,%d,%d limit=%.1f minrow=%.1f desired=%.1f,%.1f,%.1f,%.1f scale=%.3f root=%.3f rel=%.3f panel=%s region=%s row=%s cards=%s;%s;%s;%s"),
				*Proof.Layout, Rows[0], Rows[1], Rows[2], Rows[3], Limit, HudWidget->GetShopCardsRowMinHeightForTest(),
				HudWidget->GetShopCardWidgetForTest(0)->GetDesiredSize().Y, HudWidget->GetShopCardWidgetForTest(1)->GetDesiredSize().Y,
				HudWidget->GetShopCardWidgetForTest(2)->GetDesiredSize().Y, HudWidget->GetShopCardWidgetForTest(3)->GetDesiredSize().Y,
				Scale, RootScale, RelScale,
				*RectText(PanelRect), *RectText(RegionRect),
				*RectText(RowRect), *RectText(CardsRect[0]), *RectText(CardsRect[1]), *RectText(CardsRect[2]), *RectText(CardsRect[3])));
			if (Rows[0] != 8) Fail(TEXT("tall_target_row_count"));
			for (int32 Index = 1; Index < 4; ++Index)
			{
				if (Rows[Index] != Proof.NormalRows[Index]) Fail(TEXT("normal_card_rows_changed"));
			}
			if (Limit <= 1.0f) Fail(TEXT("tall_limit_missing"));
			if (RectH(RegionRect) > Limit * Scale + 1.5f) Fail(TEXT("tall_region_exceeds_limit"));
			if (RectH(RowRect) <= RectH(RegionRect) + 2.0f) Fail(TEXT("tall_content_not_taller_than_region"));
			if (RectH(CardsRect[0]) <= RectH(CardsRect[1]) + 20.0f) Fail(TEXT("tall_card_not_taller_than_normal_card"));
			if (RelScale < WS2HudLayout::Constants::MinReadableShopScale || RelScale < Proof.NormalRelScale - 0.02f
				|| Scale < Proof.NormalScale - 0.02f) Fail(TEXT("tall_scale_dropped"));
			if (!SameRect(PanelRect, Proof.NormalPanel, 1.5f)) Fail(TEXT("tall_panel_changed"));
			if (!SameRect(RegionRect, Proof.NormalRegion, 2.0f)) Fail(TEXT("tall_region_changed"));
			if (FMath::Abs(CardsRect[0].Left - Proof.NormalCards[0].Left) > 1.5f
				|| FMath::Abs(CardsRect[0].Right - Proof.NormalCards[0].Right) > 14.0f
				|| FMath::Abs(CardsRect[0].Top - Proof.NormalCards[0].Top) > 1.5f) Fail(TEXT("tall_card_geometry_shifted"));
			for (int32 Index = 1; Index < 4; ++Index)
			{
				if (!SameCard(CardsRect[Index], Proof.NormalCards[Index], 14.0f, 1.5f)) Fail(FString::Printf(TEXT("normal_card_%d_changed"), Index));
				if (FMath::Abs(RectH(CardsRect[Index]) - RectH(Proof.NormalCards[Index])) > 1.5f) Fail(FString::Printf(TEXT("normal_card_%d_height_changed"), Index));
			}
			bool bRowsPresent = true;
			bool bRowsInside = true;
			bool bRowsOrdered = true;
			float LastBottom = -1.f;
			for (int32 Index = 0; Index < 8; ++Index)
			{
				TSharedPtr<STextBlock> RowWidget = HudWidget->GetShopCompareRowWidgetForTest(0, Index);
				FSlateRect RowBounds;
				if (!RowWidget.IsValid() || !AbsRect(RowWidget, RowBounds))
				{
					bRowsPresent = false;
					continue;
				}
				bRowsInside &= InsideRect(RowBounds, CardsRect[0], 1.5f);
				bRowsOrdered &= RowBounds.Top >= LastBottom - 0.5f;
				LastBottom = RowBounds.Bottom;
				if (Index == 7) Proof.TallRow7Before = RowBounds;
				ReleaseUiTrace(FString::Printf(TEXT("SHOP ROWS PROOF row layout=%s index=%d text=\"%s\" rect=%s"),
					*Proof.Layout, Index, *HudWidget->GetShopCompareLineForTest(0, Index).ReplaceCharWithEscapedChar(), *RectText(RowBounds)));
			}
			if (!bRowsPresent) Fail(TEXT("tall_rows_missing"));
			if (!bRowsInside) Fail(TEXT("tall_rows_outside_card"));
			if (!bRowsOrdered) Fail(TEXT("tall_rows_not_ordered"));
			Proof.ShotPath = ReleaseShotPath(FString::Printf(TEXT("shoprows_%s_top.png"), *Proof.Layout));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("shoprows_top"))) Fail(TEXT("top_shot_request_failed"));
			Proof.ShotAt = Now;
			Proof.Stage = 4;
			return;
		}
		case 4:
		{
			if (WaitShot()) return;
			++Proof.Shots;
			ReleaseUiTrace(FString::Printf(TEXT("SHOP ROWS PROOF shot layout=%s name=top path=%s"), *Proof.Layout, *Proof.ShotPath));
			const TSharedPtr<SScrollBox> Scroll = HudWidget->GetShopCardsRegionWidgetForTest();
			if (!Scroll.IsValid())
			{
				Fail(TEXT("scroll_widget_missing"));
				Finish();
				return;
			}
			Scroll->ScrollToEnd();
			Proof.At = Now + 0.5;
			Proof.Stage = 5;
			return;
		}
		case 5:
		{
			if (Now < Proof.At) return;
			const TSharedPtr<SScrollBox> Scroll = HudWidget->GetShopCardsRegionWidgetForTest();
			FSlateRect RegionRect, Row7Rect;
			const bool bRegion = AbsRect(Scroll, RegionRect);
			// Rendered scroll distance: how far row 7 moved inside the region, in design units.
			const float Scale = Proof.TallScale > 0.01f ? Proof.TallScale : 1.f;
			const float MaxOffset = Scroll.IsValid() ? Scroll->GetScrollOffsetOfEnd() : -1.f;
			const bool bRow7 = AbsRect(HudWidget->GetShopCompareRowWidgetForTest(0, 7), Row7Rect);
			const float Moved = bRow7 ? Proof.TallRow7Before.Top - Row7Rect.Top : 0.f;
			const float Offset = Moved / Scale;
			const bool bInside = bRow7 && bRegion && InsideRect(Row7Rect, RegionRect, 1.5f);
			const bool bMoved = bRow7 && Moved > 2.0f;
			const bool bAtEnd = Offset >= MaxOffset - 1.5f;
			if (Scroll.IsValid() && MaxOffset > 1.0f && Now - Proof.At < 5.0 && (!bAtEnd || !bInside || !bMoved))
			{
				return;
			}
			ReleaseUiTrace(FString::Printf(TEXT("SHOP ROWS PROOF scrolled layout=%s offset=%.1f max=%.1f region=%s row7=%s moved=%.1f inside=%d"),
				*Proof.Layout, Offset, MaxOffset, bRegion ? *RectText(RegionRect) : TEXT("none"),
				bRow7 ? *RectText(Row7Rect) : TEXT("none"), Moved, bInside ? 1 : 0));
			if (!Scroll.IsValid() || MaxOffset <= 1.0f) Fail(TEXT("scroll_not_possible"));
			if (!bAtEnd) Fail(TEXT("scroll_offset_not_at_end"));
			if (!bInside) Fail(TEXT("row7_not_inside_viewport"));
			if (!bMoved) Fail(TEXT("row7_did_not_move"));
			// Hover the real scroll bar so the thumb is fully visible in the capture,
			// as it is while a player scrolls the cards with the mouse.
			const TSharedPtr<SWidget> ScrollBar = Scroll.IsValid()
				? FindReleaseWidgetOfType(Scroll.ToSharedRef(), FName(TEXT("SScrollBar"))) : nullptr;
			FSlateRect BarRect;
			const bool bBar = AbsRect(ScrollBar, BarRect);
			if (bRegion && FSlateApplication::IsInitialized())
			{
				const FVector2D Cursor = bBar
					? FVector2D((BarRect.Left + BarRect.Right) * 0.5, (BarRect.Top + BarRect.Bottom) * 0.5)
					: FVector2D(RegionRect.Right - 4.0, (RegionRect.Top + RegionRect.Bottom) * 0.5);
				const FPointerEvent MoveEvent(0, Cursor, Cursor, TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState());
				FSlateApplication::Get().ProcessMouseMoveEvent(MoveEvent, true);
				if (bBar)
				{
					ScrollBar->OnMouseEnter(ScrollBar->GetTickSpaceGeometry(), MoveEvent);
				}
			}
			ReleaseUiTrace(FString::Printf(TEXT("SHOP ROWS PROOF scrollbar layout=%s found=%d rect=%s hovered=%d"),
				*Proof.Layout, ScrollBar.IsValid() ? 1 : 0, bBar ? *RectText(BarRect) : TEXT("none"),
				ScrollBar.IsValid() && ScrollBar->IsHovered() ? 1 : 0));
			Proof.At = Now + 0.25;
			Proof.Stage = 6;
			return;
		}
		case 6:
		{
			if (Now < Proof.At) return;
			const TSharedPtr<SScrollBox> Scroll = HudWidget->GetShopCardsRegionWidgetForTest();
			FSlateRect RegionRect, Row7Rect;
			const bool bRegion = AbsRect(Scroll, RegionRect);
			const bool bRow7 = AbsRect(HudWidget->GetShopCompareRowWidgetForTest(0, 7), Row7Rect);
			if (!bRow7 || !bRegion || !InsideRect(Row7Rect, RegionRect, 1.5f)) Fail(TEXT("row7_not_inside_after_hover"));
			Proof.ShotPath = ReleaseShotPath(FString::Printf(TEXT("shoprows_%s_scrolled.png"), *Proof.Layout));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("shoprows_scrolled"))) Fail(TEXT("scrolled_shot_request_failed"));
			Proof.ShotAt = Now;
			Proof.Stage = 7;
			return;
		}
		case 7:
		{
			if (WaitShot()) return;
			++Proof.Shots;
			ReleaseUiTrace(FString::Printf(TEXT("SHOP ROWS PROOF shot layout=%s name=scrolled path=%s"), *Proof.Layout, *Proof.ShotPath));
			Finish();
			return;
		}
		default:
			return;
		}
	}
#endif

	if (Mode == TEXT("readme"))
	{
		struct FReadmeUiProof
		{
			int32 Stage = 0;
			int32 Fails = 0;
			double At = 0.0;
			bool bShot = false;
		};
		static FReadmeUiProof Proof;
		if (Proof.Stage >= 90)
		{
			if (Proof.At > 0.0 && Now >= Proof.At && !FScreenshotRequest::IsScreenshotRequested())
			{
				Proof.Stage = 91;
				ReleaseUiTrace(FString::Printf(TEXT("README UI PROOF DONE fails=%d"), Proof.Fails));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		const TSharedPtr<SWidget> Root = MenuWidget;
		const bool bSplash = bMenuVisible && Root.IsValid()
			&& (Root->GetType().ToString().Contains(TEXT("StudioIntro"))
				|| FindReleaseTextBlock(Root, TEXT("ÜBERSPRINGEN")).IsValid() || FindReleaseTextBlock(Root, TEXT("PRÄSENTIERT")).IsValid());
		const TSharedPtr<SButton> WhatsNewOk = bMenuVisible && Root.IsValid() ? FindReleaseButton(Root, TEXT("Schließen")) : nullptr;
		const bool bTitleReady = bMenuVisible && Root.IsValid()
			&& (FindReleaseButton(Root, TEXT("EINZELSPIELER")).IsValid() || FindReleaseButton(Root, TEXT("Spiel starten")).IsValid());
		switch (Proof.Stage)
		{
		case 0:
			if (FScreenshotRequest::IsScreenshotRequested())
			{
				return;
			}
			if (bSplash)
			{
				RequestReleaseShot(ReleaseShotPath(TEXT("developer.png")), TEXT("readme_developer"));
				Proof.At = Now + 0.7;
				Proof.Stage = 1;
				return;
			}
			if (bTitleReady)
			{
				ReleaseUiTrace(TEXT("README UI PROOF developer skipped (splash already gone)"));
				Proof.At = Now;
				Proof.Stage = 1;
			}
			return;
		case 1:
			if (Now < Proof.At || FScreenshotRequest::IsScreenshotRequested())
			{
				return;
			}
			if (!bTitleReady)
			{
				return;
			}
			if (WhatsNewOk.IsValid())
			{
				ClickReleaseButton(WhatsNewOk, TEXT("readme_whatsnew_ok"));
				Proof.At = Now + 0.8;
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("title.png")), TEXT("readme_title"));
			Proof.At = Now + 0.8;
			Proof.Stage = 2;
			return;
		case 2:
			if (Now < Proof.At || FScreenshotRequest::IsScreenshotRequested())
			{
				return;
			}
			ShowSoloMenu();
			Proof.At = Now + 1.4;
			Proof.Stage = 3;
			return;
		case 3:
			if (Now < Proof.At || FScreenshotRequest::IsScreenshotRequested())
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("charselect.png")), TEXT("readme_charselect"));
			Proof.At = Now + 0.9;
			Proof.Stage = 4;
			return;
		case 4:
			if (Now < Proof.At || FScreenshotRequest::IsScreenshotRequested())
			{
				return;
			}
			Proof.Stage = 90;
			Proof.At = Now + 0.2;
			return;
		default:
			return;
		}
	}

	if (Mode == TEXT("readmeboss"))
	{
		struct FReadmeBossProof
		{
			int32 Stage = 0;
			int32 ShotIndex = 0;
			int32 Fails = 0;
			double At = 0.0;
			double ReadyAt = 0.0;
		};
		static FReadmeBossProof Proof;
		const AWS2GameState* State = World->GetGameState<AWS2GameState>();
		AWS2GameMode* Game = World->GetAuthGameMode<AWS2GameMode>();
		AWS2PlayerPawn* ProofPawn = GetPawn<AWS2PlayerPawn>();
		if (!State || !Game || !Game->GetArena() || !ProofPawn)
		{
			return;
		}
		if (Proof.Stage == 0)
		{
			UWS2WaveDirector* Director = Game->GetDirector();
			if (!State->bRunStarted || State->Outcome != EWS2RunOutcome::InProgress || bMenuVisible || !HudWidget.IsValid() || State->bShopOpen || !Director || !Director->IsWaveActive() || !Game->GetCrowd())
			{
				return;
			}
			if (Proof.ReadyAt == 0.0)
			{
				Proof.ReadyAt = Now;
				return;
			}
			if (Now < Proof.ReadyAt + 7.0)
			{
				return;
			}
			Director->SetComponentTickEnabled(false);
			WS2InterfaceStyle::SetOnboardingHidden(true);
			AWS2Crowd* Crowd = Game->GetCrowd();
			Crowd->ClearAll();
			const WS2::FBossDef* Sebbo = WS2::FDatabase::Get().FindBoss(TEXT("rogueki"));
			AWS2Arena* Arena = Game->GetArena();
			FVector2D BossPos = Arena->GetCenter();
			Arena->ResolveCircle(BossPos, Sebbo ? Sebbo->Radius : 60.f);
			const int32 BossSlot = Sebbo ? Crowd->SpawnBoss(*Sebbo, BossPos, 40.f, true) : INDEX_NONE;
			FVector2D PlayerPos = BossPos + FVector2D(-230.f, -170.f);
			Arena->ResolveCircle(PlayerPos, ProofPawn->GetRadius());
			const FVector2D PlayerWorld = Arena->ArenaToWorld(PlayerPos);
			ProofPawn->SetActorLocation(FVector(PlayerWorld.X, PlayerWorld.Y, 42.0), false, nullptr, ETeleportType::TeleportPhysics);
			ProofPawn->bInvulnerable = true;
			ReleaseUiTrace(FString::Printf(TEXT("README BOSS PROOF SETUP boss=rogueki slot=%d bossArena=(%.1f,%.1f) playerArena=(%.1f,%.1f)"), BossSlot, BossPos.X, BossPos.Y, PlayerPos.X, PlayerPos.Y));
			if (BossSlot == INDEX_NONE)
			{
				Proof.Fails++;
				Proof.Stage = 3;
				Proof.At = Now + 0.5;
				return;
			}
			Proof.At = Now + 3.0;
			Proof.Stage = 1;
			return;
		}
		if (Proof.Stage == 1)
		{
			if (Now < Proof.At || FScreenshotRequest::IsScreenshotRequested())
			{
				return;
			}
			if (Proof.ShotIndex < 10)
			{
				const FString Path = ReleaseShotPath(FString::Printf(TEXT("sebbo_orbit_%02d.png"), Proof.ShotIndex));
				RequestReleaseShot(Path, TEXT("readme_sebbo_orbit"));
				Proof.ShotIndex++;
				Proof.At = Now + 1.5;
				return;
			}
			ReleaseUiTrace(FString::Printf(TEXT("README BOSS PROOF DONE shots=%d fails=%d"), Proof.ShotIndex, Proof.Fails));
			Proof.Stage = 3;
			Proof.At = Now + 0.4;
			return;
		}
		if (Proof.Stage == 3 && Now >= Proof.At && !FScreenshotRequest::IsScreenshotRequested())
		{
			Proof.Stage = 4;
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
		return;
	}

	if (Mode == TEXT("shot"))
	{
		struct FShotProof
		{
			bool bRequested = false;
			double DoneAt = 0.0;
			bool bDone = false;
		};
		static FShotProof Proof;
		FString ShotName;
		FParse::Value(FCommandLine::Get(), TEXT("ws2proofshot="), ShotName);
		float Delay = 4.5f;
		FParse::Value(FCommandLine::Get(), TEXT("ws2proofdelay="), Delay);
		const AWS2GameState* State = World->GetGameState<AWS2GameState>();
		if (Proof.bDone || !State || !State->bRunStarted || !HudState.IsValid() || !HudWidget.IsValid() || bMenuVisible)
		{
			if (Proof.bDone && Now >= Proof.DoneAt && !FScreenshotRequest::IsScreenshotRequested())
			{
				ReleaseUiTrace(TEXT("HUD PROOF DONE"));
				Proof.DoneAt = 1e18;
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		// Give the start intro timer time to fire and auto-hide the title menu.
		if (!Proof.bRequested)
		{
			static double FirstReadyAt = 0.0;
			if (FirstReadyAt == 0.0)
			{
				FirstReadyAt = Now;
			}
			if (Now < FirstReadyAt + FMath::Max(0.2f, Delay))
			{
				return;
			}
			FString StressMode;
			FParse::Value(FCommandLine::Get(), TEXT("ws2hudstressproof="), StressMode);
			const FString Path = ReleaseShotPath(ShotName);
			const FString WarningText = HudState->IncomingSpawns > 0
				? WS2SpawnTelegraphVisual::FormatSpawnWarning(HudState->IncomingSpawns, HudState->NextSpawnSeconds, HudState->bIncomingSpawnsCatchUp)
				: FString();
			const FString CatchUpText = HudState->bCatchUpPulseActive ? WS2SpawnTelegraphVisual::CatchUpTimerLabel() : FString();
			const FString EnemyText = FString::Printf(TEXT("%d / max %d"), HudState->AliveEnemies, HudState->PeakEnemies);
			const FVector2D View = ReleaseViewportSize();
			RequestReleaseShot(Path, TEXT("hud"));
			Proof.bRequested = true;
			Proof.DoneAt = Now + 0.8;
			ReleaseUiTrace(FString::Printf(
				TEXT("HUD PROOF STATE stress=%s viewport=%dx%d path=%s wave=%d incoming=%d next=%.2f catchUpIncoming=%d catchUpPulse=%d enemies=%d/%d kills=%d materials=%d fps=%.0f bossAlive=%d bossName=%s warnings=\"%s\" catchUp=\"%s\" enemyText=\"%s\""),
				*StressMode, static_cast<int32>(View.X), static_cast<int32>(View.Y), *Path, HudState->Wave,
				HudState->IncomingSpawns, HudState->NextSpawnSeconds, HudState->bIncomingSpawnsCatchUp ? 1 : 0,
				HudState->bCatchUpPulseActive ? 1 : 0, HudState->AliveEnemies, HudState->PeakEnemies, HudState->Kills,
				HudState->Materials, HudState->AvgFps, HudState->bBossAlive ? 1 : 0, *HudState->BossName,
				*WarningText, *CatchUpText, *EnemyText));
			return;
		}
		if (Now >= Proof.DoneAt && !FScreenshotRequest::IsScreenshotRequested())
		{
			ReleaseUiTrace(TEXT("HUD PROOF DONE"));
			Proof.bDone = true;
			Proof.DoneAt = Now + 0.3;
		}
		return;
	}

	if (Mode == TEXT("previewcard"))
	{
		struct FPreviewCardProof
		{
			int32 Stage = 0;
			int32 Fails = 0;
			double At = 0.0;
			double QuitAt = 0.0;
			double PreviewWaitAt = 0.0;
			double ShotAt = 0.0;
			FString ShotPath;
		};
		static FPreviewCardProof Proof;
		const auto Freeze = [World]() { UGameplayStatics::SetGlobalTimeDilation(World, 0.05f); };
		const auto SetNormalTime = [World]() { UGameplayStatics::SetGlobalTimeDilation(World, 1.f); };
		const auto ShotReady = [&Now](double RequestedAt, const FString& Path) -> int
		{
			if (FScreenshotRequest::IsScreenshotRequested())
			{
				return Now - RequestedAt > 12.0 ? -1 : 0;
			}
			if (!IFileManager::Get().FileExists(*Path))
			{
				return Now - RequestedAt > 12.0 ? -1 : 0;
			}
			return Now - RequestedAt >= 0.35 ? 1 : 0;
		};
		const auto FailProof = [this, &Now](const TCHAR* Reason)
		{
			++Proof.Fails;
			ReleaseUiTrace(FString::Printf(TEXT("PREVIEW CARD FAIL reason=%s"), Reason));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.5;
			if (UWorld* FailWorld = GetWorld())
			{
				UGameplayStatics::SetGlobalTimeDilation(FailWorld, 1.f);
			}
		};
		const auto Check = [](bool bOk, const TCHAR* Name, const FString& Detail)
		{
			if (!bOk)
			{
				++Proof.Fails;
			}
			ReleaseUiTrace(FString::Printf(TEXT("PREVIEW CARD CHECK name=%s pass=%d detail=\"%s\""),
				Name, bOk ? 1 : 0, *Detail.ReplaceCharWithEscapedChar()));
		};
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 90 && Now >= Proof.QuitAt && !FScreenshotRequest::IsScreenshotRequested())
			{
				Proof.Stage = 91;
				ReleaseUiTrace(FString::Printf(TEXT("PREVIEW CARD PROOF DONE result=%s fails=%d"),
					Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		if (Proof.Stage == 0)
		{
			if (!HudState.IsValid() || !HudWidget.IsValid() || bMenuVisible)
			{
				return;
			}
			if (HasRunOutcome())
			{
				FailProof(TEXT("preview_card_outcome"));
				return;
			}
			if (HudState->bWavePreviewValid && !HudState->bShopOpen && !HudState->bWaveActive && !HudState->bPlayerDown
				&& HudState->PreviewWave > 0 && !HudState->PreviewHeadline.IsEmpty())
			{
				Freeze();
				ReleaseUiTrace(FString::Printf(TEXT("PREVIEW CARD STATE step=seen wave=%d event=%d pattern=%d headline=\"%s\" detail=\"%s\""),
					HudState->PreviewWave, static_cast<int32>(HudState->PreviewEvent), static_cast<int32>(HudState->PreviewPattern),
					*HudState->PreviewHeadline, *HudState->PreviewDetail));
				Proof.Stage = 1;
				Proof.At = Now + 0.7;
				return;
			}
			if (Proof.PreviewWaitAt <= 0.0)
			{
				Proof.PreviewWaitAt = Now;
			}
			else if (Now - Proof.PreviewWaitAt > 120.0)
			{
				FailProof(TEXT("preview_card_timeout"));
			}
			return;
		}
		if (Proof.Stage == 1)
		{
			Freeze();
			if (Now < Proof.At) return;
			if (!HudState->bWavePreviewValid || HudState->bWaveActive || HudState->bShopOpen || HudState->PreviewWave <= 0)
			{
				FailProof(TEXT("preview_card_lost"));
				return;
			}
			const TSharedPtr<SWidget> Root = HudWidget;
			const TSharedPtr<SWidget> PreviewCard = ReleasePreviewCard(HudWidget);
			const TSharedPtr<STextBlock> Headline = FindReleaseTextBlockExact(Root, HudState->PreviewHeadline);
			const TSharedPtr<STextBlock> Detail = FindReleaseTextBlockExact(Root, HudState->PreviewDetail);
			LogStageOneText(TEXT("stageone_preview_longest_headline"), Headline, PreviewCard);
			LogStageOneText(TEXT("stageone_preview_longest_detail"), Detail, PreviewCard);
			const FString HeadlineStr = Headline.IsValid() ? Headline->GetText().ToString() : FString();
			const FString DetailStr = Detail.IsValid() ? Detail->GetText().ToString() : FString();
			Check(HudState->PreviewWave == 18 && !HudState->bPreviewBossWave
				&& static_cast<int32>(HudState->PreviewPattern) == static_cast<int32>(WS2ArenaEvents::EWavePattern::Ranged)
				&& static_cast<int32>(HudState->PreviewEvent) == static_cast<int32>(WS2ArenaEvents::EWaveEvent::Goldrausch),
				TEXT("preview_card_state"), FString::Printf(TEXT("wave=%d boss=%d event=%d pattern=%d"), HudState->PreviewWave,
					HudState->bPreviewBossWave ? 1 : 0, static_cast<int32>(HudState->PreviewEvent), static_cast<int32>(HudState->PreviewPattern)));
			Check(Headline.IsValid() && ReleaseTextInside(Headline) && ReleaseTextFits(Headline) && ReleaseTextInCard(Headline, PreviewCard)
				&& HeadlineStr.Equals(TEXT("WELLE 18 · FERNKAMPF · GOLDRAUSCH")), TEXT("preview_card_longest_headline"), HeadlineStr);
			Check(Detail.IsValid() && ReleaseTextInside(Detail) && ReleaseTextFits(Detail) && ReleaseTextInCard(Detail, PreviewCard)
				&& DetailStr.Equals(TEXT("GOLDRAUSCH: Doppelte Materialien in dieser Welle.")), TEXT("preview_card_longest_detail"), DetailStr);
			const TSharedPtr<SButton> Untouched = FindReleaseButton(Root, TEXT("OHNE TREFFER"), true);
			const TSharedPtr<SButton> Bounty = FindReleaseButton(Root, TEXT("KOPFGELDJAGD"), true);
			LogReleaseButton(TEXT("preview_card_contract_untouched"), Untouched);
			LogReleaseButton(TEXT("preview_card_contract_bounty"), Bounty);
			Check(Untouched.IsValid() && ReleaseButtonInside(Untouched) && ReleaseButtonTextInside(Untouched) && ReleaseButtonTextFits(Untouched)
				&& ReleaseButtonInCard(Untouched, PreviewCard) && ReleaseButtonTextMatches(Untouched, ReleaseContractLabel(WS2StageOne::EWaveContract::Untouched))
				&& Untouched->IsEnabled(), TEXT("preview_card_contract_untouched"), ReleaseButtonText(Untouched));
			Check(Bounty.IsValid() && ReleaseButtonInside(Bounty) && ReleaseButtonTextInside(Bounty) && ReleaseButtonTextFits(Bounty)
				&& ReleaseButtonInCard(Bounty, PreviewCard) && ReleaseButtonTextMatches(Bounty, ReleaseContractLabel(WS2StageOne::EWaveContract::Untouched))
				&& Bounty->IsEnabled(), TEXT("preview_card_contract_bounty"), ReleaseButtonText(Bounty));
			Proof.ShotPath = ReleaseShotPath(TEXT("preview_longest.png"));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("preview_longest")))
			{
				FailProof(TEXT("preview_card_shot_request"));
				return;
			}
			Proof.ShotAt = Now;
			Proof.Stage = 2;
			return;
		}
		if (Proof.Stage == 2)
		{
			Freeze();
			const int32 Ready = ShotReady(Proof.ShotAt, Proof.ShotPath);
			if (Ready == 0) return;
			if (Ready < 0) { FailProof(TEXT("preview_card_shot_timeout")); return; }
			SetNormalTime();
			ReleaseUiTrace(FString::Printf(TEXT("PREVIEW CARD RESULT result=%s fails=%d"),
				Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.4;
			return;
		}
		return;
	}

	if (Mode == TEXT("stageone"))
	{
		struct FStageOneHudProof
		{
			int32 Stage = 0;
			int32 Fails = 0;
			bool bShopContractsChecked = false;
			double At = 0.0;
			double QuitAt = 0.0;
			double StartedAt = 0.0;
			double PreviewWaitAt = 0.0;
			double ShotAt = 0.0;
			FString ShotPath;
		};
		static FStageOneHudProof Proof;
		const auto Freeze = [World]() { UGameplayStatics::SetGlobalTimeDilation(World, 0.05f); };
		const auto SetNormalTime = [World]() { UGameplayStatics::SetGlobalTimeDilation(World, 1.f); };
		const auto ShotReady = [&Now](double RequestedAt, const FString& Path) -> int
		{
			if (FScreenshotRequest::IsScreenshotRequested())
			{
				return Now - RequestedAt > 12.0 ? -1 : 0;
			}
			if (!IFileManager::Get().FileExists(*Path))
			{
				return Now - RequestedAt > 12.0 ? -1 : 0;
			}
			return Now - RequestedAt >= 0.35 ? 1 : 0;
		};
		const auto Check = [](bool bOk, const TCHAR* Name, const FString& Detail)
		{
			if (!bOk)
			{
				++Proof.Fails;
			}
			ReleaseUiTrace(FString::Printf(TEXT("STAGEONE CHECK name=%s pass=%d detail=\"%s\""),
				Name, bOk ? 1 : 0, *Detail.ReplaceCharWithEscapedChar()));
		};
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 90 && Now >= Proof.QuitAt && !FScreenshotRequest::IsScreenshotRequested())
			{
				Proof.Stage = 91;
				ReleaseUiTrace(FString::Printf(TEXT("STAGE ONE HUD PROOF DONE result=%s fails=%d"),
					Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		const auto FailProof = [this, &Now](const TCHAR* Reason)
		{
			++Proof.Fails;
			ReleaseUiTrace(FString::Printf(TEXT("STAGEONE FAIL reason=%s"), Reason));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.5;
			if (UWorld* FailWorld = GetWorld())
			{
				UGameplayStatics::SetGlobalTimeDilation(FailWorld, 1.f);
			}
		};
		AWS2PlayerPawn* HudPawn = IsValid(GetPawn()) ? Cast<AWS2PlayerPawn>(GetPawn()) : nullptr;
		const TSharedPtr<SWidget> Root = HudWidget;
		if (Proof.Stage == 0)
		{
			// Capture the flow states in wave 2: shaders are warm and wave 1
			// can no longer close the shop over the left card mid-capture.
			if (!HudState.IsValid() || !HudWidget.IsValid() || !HudPawn || HasRunOutcome() || bMenuVisible
				|| !HudState->bWaveActive || HudState->bShopOpen || HudState->Wave < 2)
			{
				if (Proof.PreviewWaitAt <= 0.0)
				{
					Proof.PreviewWaitAt = Now;
				}
				else if (Now - Proof.PreviewWaitAt > 120.0)
				{
					FailProof(TEXT("wave_timeout"));
				}
				return;
			}
			if (Proof.StartedAt <= 0.0)
			{
				// Hold wave 2 in slow motion while the last shaders finish, so
				// the screenshot never contains the engine shader overlay.
				UGameplayStatics::SetGlobalTimeDilation(World, 0.05f);
		#if WITH_EDITOR
				if (GShaderCompilingManager)
				{
					GShaderCompilingManager->FinishAllCompilation();
				}
		#endif
				Proof.StartedAt = FPlatformTime::Seconds();
			}
			if (Now - Proof.StartedAt < 0.8)
			{
				Freeze();
				return;
			}
			Freeze();
			HudPawn->GrantHudProofBuff();
			for (int32 Guard = 0; Guard < 20 && HudPawn->GetFlowStage() < 1; ++Guard)
			{
				HudPawn->RegisterFlowKill(false, false);
			}
			ReleaseUiTrace(FString::Printf(TEXT("STAGEONE STATE step=flow1 pawnStage=%d progress=%.2f buffLeft=%.2f"),
				HudPawn->GetFlowStage(), HudPawn->GetFlowProgress(), HudPawn->GetAdrenalineSecondsLeft()));
			Proof.Stage = 1;
			Proof.At = Now + 0.7;
			return;
		}
		if (!HudState.IsValid() || !HudWidget.IsValid() || !HudPawn)
		{
			return;
		}
		if (Proof.Stage == 1)
		{
			Freeze();
			if (Now < Proof.At) return;
			const TSharedPtr<STextBlock> Flow = FindReleaseTextBlock(Root, TEXT("FLOW ·"));
			LogStageOneText(TEXT("stageone_flow_stage1"), Flow);
			const FString FlowStr = Flow.IsValid() ? Flow->GetText().ToString() : FString();
			Check(Flow.IsValid() && ReleaseTextInside(Flow) && ReleaseTextFits(Flow) && FlowStr.Contains(TEXT("STUFE 1/3")), TEXT("flow_stage1"), FlowStr);
			const TSharedPtr<STextBlock> Callout = FindReleaseTextBlock(Root, TEXT("IM FLUSS ·"));
			const TSharedPtr<STextBlock> CalloutSub = FindReleaseTextBlock(Root, TEXT("Kette "));
			LogStageOneText(TEXT("stageone_flow_callout1"), Callout);
			LogStageOneText(TEXT("stageone_flow_callout1_sub"), CalloutSub);
			const FString CalloutStr = Callout.IsValid() ? Callout->GetText().ToString() : FString();
			const FString CalloutSubStr = CalloutSub.IsValid() ? CalloutSub->GetText().ToString() : FString();
			Check(Callout.IsValid() && ReleaseTextInside(Callout) && ReleaseTextFits(Callout) && CalloutStr.Contains(TEXT("STUFE 1/3")), TEXT("flow_callout1"), CalloutStr);
			Check(CalloutSub.IsValid() && ReleaseTextInside(CalloutSub) && ReleaseTextFits(CalloutSub) && CalloutSubStr.Contains(TEXT("bis ZUGABE")), TEXT("flow_callout1_sub"), CalloutSubStr);
			Proof.ShotPath = ReleaseShotPath(TEXT("stageone_flow1.png"));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("stageone_flow1")))
			{
				FailProof(TEXT("flow1_shot_request"));
				return;
			}
			Proof.ShotAt = Now;
			Proof.Stage = 2;
			return;
		}
		if (Proof.Stage == 2)
		{
			Freeze();
			const int32 Ready = ShotReady(Proof.ShotAt, Proof.ShotPath);
			if (Ready == 0) return;
			if (Ready < 0) { FailProof(TEXT("flow1_shot_timeout")); return; }
			for (int32 Guard = 0; Guard < 30 && HudPawn->GetFlowStage() < 2; ++Guard)
			{
				HudPawn->RegisterFlowKill(false, false);
			}
			ReleaseUiTrace(FString::Printf(TEXT("STAGEONE STATE step=flow2 pawnStage=%d progress=%.2f buffLeft=%.2f"),
				HudPawn->GetFlowStage(), HudPawn->GetFlowProgress(), HudPawn->GetAdrenalineSecondsLeft()));
			Proof.Stage = 3;
			Proof.At = Now + 0.7;
			return;
		}
		if (Proof.Stage == 3)
		{
			Freeze();
			if (Now < Proof.At) return;
			const TSharedPtr<STextBlock> Flow = FindReleaseTextBlock(Root, TEXT("FLOW ·"));
			LogStageOneText(TEXT("stageone_flow_stage2"), Flow);
			const FString FlowStr = Flow.IsValid() ? Flow->GetText().ToString() : FString();
			Check(Flow.IsValid() && ReleaseTextInside(Flow) && ReleaseTextFits(Flow) && FlowStr.Contains(TEXT("STUFE 2/3")), TEXT("flow_stage2"), FlowStr);
			const TSharedPtr<STextBlock> Callout2 = FindReleaseTextBlock(Root, TEXT("IM FLUSS ·"));
			const TSharedPtr<STextBlock> Callout2Sub = FindReleaseTextBlock(Root, TEXT("Kette "));
			LogStageOneText(TEXT("stageone_flow_callout2"), Callout2);
			LogStageOneText(TEXT("stageone_flow_callout2_sub"), Callout2Sub);
			const FString Callout2Str = Callout2.IsValid() ? Callout2->GetText().ToString() : FString();
			const FString Callout2SubStr = Callout2Sub.IsValid() ? Callout2Sub->GetText().ToString() : FString();
			Check(Callout2.IsValid() && ReleaseTextInside(Callout2) && ReleaseTextFits(Callout2) && Callout2Str.Contains(TEXT("STUFE 2/3")), TEXT("flow_callout2"), Callout2Str);
			Check(Callout2Sub.IsValid() && ReleaseTextInside(Callout2Sub) && ReleaseTextFits(Callout2Sub) && Callout2SubStr.Contains(TEXT("bis ZUGABE")), TEXT("flow_callout2_sub"), Callout2SubStr);
			Proof.ShotPath = ReleaseShotPath(TEXT("stageone_flow2.png"));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("stageone_flow2")))
			{
				FailProof(TEXT("flow2_shot_request"));
				return;
			}
			Proof.ShotAt = Now;
			Proof.Stage = 4;
			return;
		}
		if (Proof.Stage == 4)
		{
			Freeze();
			const int32 Ready = ShotReady(Proof.ShotAt, Proof.ShotPath);
			if (Ready == 0) return;
			if (Ready < 0) { FailProof(TEXT("flow2_shot_timeout")); return; }
			for (int32 Guard = 0; Guard < 40 && HudPawn->GetFlowStage() < 3; ++Guard)
			{
				HudPawn->RegisterFlowKill(false, false);
			}
			ReleaseUiTrace(FString::Printf(TEXT("STAGEONE STATE step=flow3 pawnStage=%d progress=%.2f buffLeft=%.2f"),
				HudPawn->GetFlowStage(), HudPawn->GetFlowProgress(), HudPawn->GetAdrenalineSecondsLeft()));
			Proof.Stage = 5;
			Proof.At = Now + 0.7;
			return;
		}
		if (Proof.Stage == 5)
		{
			Freeze();
			if (Now < Proof.At) return;
			const TSharedPtr<STextBlock> Flow = FindReleaseTextBlock(Root, TEXT("FLOW ·"));
			const TSharedPtr<STextBlock> CalloutGone = FindReleaseTextBlock(Root, TEXT("IM FLUSS ·"));
			Check(!CalloutGone.IsValid(), TEXT("flow_callout3_hidden"), CalloutGone.IsValid() ? CalloutGone->GetText().ToString() : FString());
			const FString SynergyTitleExpected = HudState->BuildBar.SynergyTitle.IsEmpty()
				? FString(TEXT("SYNERGIE")) : HudState->BuildBar.SynergyTitle;
			const TSharedPtr<STextBlock> SynergyTitle = FindReleaseTextBlockExact(Root, SynergyTitleExpected);
			const TSharedPtr<STextBlock> SynergyStateBlock = FindReleaseTextBlockExact(Root, HudState->BuildBar.SynergyState);
			const TSharedPtr<STextBlock> SynergyThreshold = FindReleaseTextBlockExact(Root, WS2StageOne::SynergyThresholdLabel());
			TArray<FString> SynergyHintLines;
			WS2StageOne::SynergyHintLines(HudState->BuildBar.SynergyHint, SynergyHintLines);
			TArray<TSharedPtr<STextBlock>> SynergyHintBlocks;
			TArray<FString> RenderedHintLines;
			for (int32 Line = 0; Line < SynergyHintLines.Num(); ++Line)
			{
				const TSharedPtr<STextBlock> HintBlock = FindReleaseTextBlockExact(Root, SynergyHintLines[Line]);
				SynergyHintBlocks.Add(HintBlock);
				if (HintBlock.IsValid())
				{
					RenderedHintLines.Add(HintBlock->GetText().ToString());
				}
				LogStageOneText(*FString::Printf(TEXT("stageone_synergy_hint%d"), Line), HintBlock);
			}
			const TSharedPtr<STextBlock> Buffs = FindReleaseTextBlock(Root, TEXT("BUFFS ·"));
			const TSharedPtr<STextBlock> AbilityZugabe = FindReleaseTextBlock(Root, TEXT("ZUGABE  ·  0 Abklingzeit"));
			LogStageOneText(TEXT("stageone_flow_zugabe"), Flow);
			LogStageOneText(TEXT("stageone_synergy_title"), SynergyTitle);
			LogStageOneText(TEXT("stageone_synergy_state"), SynergyStateBlock);
			LogStageOneText(TEXT("stageone_synergy_threshold"), SynergyThreshold);
			LogStageOneText(TEXT("stageone_buffs"), Buffs);
			LogStageOneText(TEXT("stageone_ability_zugabe"), AbilityZugabe);
			const FString FlowStr = Flow.IsValid() ? Flow->GetText().ToString() : FString();
			const FString SynergyTitleStr = SynergyTitle.IsValid() ? SynergyTitle->GetText().ToString() : FString();
			const FString SynergyStateStr = SynergyStateBlock.IsValid() ? SynergyStateBlock->GetText().ToString() : FString();
			const FString SynergyThresholdStr = SynergyThreshold.IsValid() ? SynergyThreshold->GetText().ToString() : FString();
			const FString BuffStr = Buffs.IsValid() ? Buffs->GetText().ToString() : FString();
			const bool bStateOk = SynergyStateBlock.IsValid() && ReleaseTextInside(SynergyStateBlock) && ReleaseTextFits(SynergyStateBlock)
				&& SynergyStateStr.Equals(HudState->BuildBar.SynergyState) && !SynergyStateStr.Contains(TEXT("NÄCHSTE"));
			const bool bThresholdOk = HudState->BuildBar.bSynergyActive
				? !SynergyThreshold.IsValid()
				: (SynergyThreshold.IsValid() && ReleaseTextInside(SynergyThreshold) && ReleaseTextFits(SynergyThreshold)
					&& SynergyThresholdStr.Equals(WS2StageOne::SynergyThresholdLabel())
					&& SynergyThresholdStr.Contains(TEXT("NÄCHSTE\u00A0STUFE"))
					&& !SynergyThresholdStr.Contains(TEXT("NÄCHSTE STUFE")));
			const bool bTouchLayout = HudWidget->IsMobileLayout();
			bool bHintsOk = true;
			FString HintDetail;
			if (bTouchLayout)
			{
				for (const TSharedPtr<STextBlock>& HintBlock : SynergyHintBlocks)
				{
					bHintsOk = bHintsOk && !HintBlock.IsValid();
				}
				HintDetail = TEXT("touch card keeps hint hidden");
			}
			else
			{
				for (int32 Line = 0; Line < SynergyHintLines.Num(); ++Line)
				{
					const TSharedPtr<STextBlock>& HintBlock = SynergyHintBlocks[Line];
					const bool bLineOk = HintBlock.IsValid() && ReleaseTextInside(HintBlock) && ReleaseTextFits(HintBlock)
						&& HintBlock->GetText().ToString().Equals(SynergyHintLines[Line]);
					bHintsOk = bHintsOk && bLineOk;
				}
				HintDetail = FString::Join(RenderedHintLines, TEXT(" | "));
				if (HintDetail.IsEmpty())
				{
					HintDetail = TEXT("no hint");
				}
			}
			Check(Flow.IsValid() && ReleaseTextInside(Flow) && ReleaseTextFits(Flow) && FlowStr.Contains(TEXT("ZUGABE BEREIT")), TEXT("flow_zugabe"), FlowStr);
			Check(SynergyTitle.IsValid() && ReleaseTextInside(SynergyTitle) && ReleaseTextFits(SynergyTitle)
				&& SynergyTitleStr.Equals(SynergyTitleExpected), TEXT("build_synergy_title"), SynergyTitleStr);
			Check(bStateOk, TEXT("build_synergy_state"), SynergyStateStr);
			Check(bThresholdOk, TEXT("build_synergy_threshold"), SynergyThresholdStr.IsEmpty() ? FString(TEXT("hidden (active)")) : SynergyThresholdStr);
			Check(bHintsOk, TEXT("build_synergy_hint"), HintDetail);
			Check(SynergyTitle.IsValid() && ReleaseTextInside(SynergyTitle) && ReleaseTextFits(SynergyTitle)
				&& SynergyTitleStr.Equals(SynergyTitleExpected) && bStateOk && bThresholdOk && bHintsOk, TEXT("build_synergy"),
				FString::Printf(TEXT("%s | %s | %s | %s"), *SynergyTitleStr, *SynergyStateStr,
					SynergyThresholdStr.IsEmpty() ? TEXT("-") : *SynergyThresholdStr, *HintDetail));
			Check(Buffs.IsValid() && ReleaseTextInside(Buffs) && ReleaseTextFits(Buffs) && BuffStr.Contains(TEXT("ADRENALIN")), TEXT("build_buffs"), BuffStr);
			Check(HudPawn->GetAdrenalineSecondsLeft() > 0.05f, TEXT("buff_timer"),
				FString::Printf(TEXT("adrenaline=%.2f"), HudPawn->GetAdrenalineSecondsLeft()));
			if (AbilityZugabe.IsValid())
			{
				Check(ReleaseTextInside(AbilityZugabe), TEXT("ability_zugabe"), AbilityZugabe->GetText().ToString());
			}
			Proof.ShotPath = ReleaseShotPath(TEXT("stageone_zugabe_build.png"));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("stageone_zugabe_build")))
			{
				FailProof(TEXT("zugabe_shot_request"));
				return;
			}
			Proof.ShotAt = Now;
			Proof.Stage = 6;
			return;
		}
		if (Proof.Stage == 6)
		{
			Freeze();
			const int32 Ready = ShotReady(Proof.ShotAt, Proof.ShotPath);
			if (Ready == 0) return;
			if (Ready < 0) { FailProof(TEXT("zugabe_shot_timeout")); return; }
			SetNormalTime();
			Proof.PreviewWaitAt = Now;
			Proof.Stage = 7;
			ReleaseUiTrace(TEXT("STAGEONE STATE step=preview_wait"));
			return;
		}
		if (Proof.Stage == 7)
		{
			// The preview after wave 2 is for wave 3; arena events only run on
			// even waves, so the preview must not require an event here.
			if (HudState->bWavePreviewValid && !HudState->bShopOpen && !HudState->bWaveActive && !HudState->bPlayerDown
				&& HudState->PreviewWave > 1 && !HudState->PreviewHeadline.IsEmpty())
			{
				Freeze();
				Proof.Stage = 8;
				Proof.At = Now + 0.7;
				ReleaseUiTrace(FString::Printf(TEXT("STAGEONE STATE step=preview_seen wave=%d event=%d pattern=%d headline=\"%s\" detail=\"%s\""),
					HudState->PreviewWave, static_cast<int32>(HudState->PreviewEvent), static_cast<int32>(HudState->PreviewPattern),
					*HudState->PreviewHeadline, *HudState->PreviewDetail));
				return;
			}
			if (Now - Proof.PreviewWaitAt > 120.0)
			{
				FailProof(TEXT("preview_timeout"));
			}
			return;
		}
		if (Proof.Stage == 8)
		{
			Freeze();
			if (Now < Proof.At) return;
			if (!HudState->bWavePreviewValid || HudState->bWaveActive || HudState->bShopOpen)
			{
				FailProof(TEXT("preview_lost"));
				return;
			}
			const TSharedPtr<SWidget> PreviewCard = ReleasePreviewCard(HudWidget);
			const TSharedPtr<STextBlock> Headline = FindReleaseTextBlockExact(Root, HudState->PreviewHeadline);
			const TSharedPtr<STextBlock> Detail = FindReleaseTextBlockExact(Root, HudState->PreviewDetail);
			LogStageOneText(TEXT("stageone_preview_headline"), Headline, PreviewCard);
			LogStageOneText(TEXT("stageone_preview_detail"), Detail, PreviewCard);
			const TSharedPtr<SButton> Untouched = FindReleaseButton(Root, TEXT("OHNE TREFFER"), true);
			const TSharedPtr<SButton> Bounty = FindReleaseButton(Root, TEXT("KOPFGELDJAGD"), true);
			LogReleaseButton(TEXT("stageone_contract_untouched"), Untouched);
			LogReleaseButton(TEXT("stageone_contract_bounty"), Bounty);
			const FString HeadlineStr = Headline.IsValid() ? Headline->GetText().ToString() : FString();
			Check(Headline.IsValid() && ReleaseTextInside(Headline) && ReleaseTextFits(Headline) && ReleaseTextInCard(Headline, PreviewCard)
				&& HeadlineStr.Contains(TEXT(" · ")), TEXT("preview_headline"), HeadlineStr);
			Check(Detail.IsValid() && ReleaseTextInside(Detail) && ReleaseTextFits(Detail) && ReleaseTextInCard(Detail, PreviewCard),
				TEXT("preview_detail"), HudState->PreviewDetail);
			Check(Untouched.IsValid() && ReleaseButtonInside(Untouched) && ReleaseButtonTextInside(Untouched) && ReleaseButtonTextFits(Untouched)
				&& ReleaseButtonInCard(Untouched, PreviewCard) && ReleaseButtonTextMatches(Untouched, ReleaseContractLabel(WS2StageOne::EWaveContract::Untouched))
				&& Untouched->IsEnabled(), TEXT("contract_untouched"), ReleaseButtonText(Untouched));
			Check(Bounty.IsValid() && ReleaseButtonInside(Bounty) && ReleaseButtonTextInside(Bounty) && ReleaseButtonTextFits(Bounty)
				&& ReleaseButtonInCard(Bounty, PreviewCard) && ReleaseButtonTextMatches(Bounty, ReleaseContractLabel(WS2StageOne::EWaveContract::Untouched))
				&& Bounty->IsEnabled(), TEXT("contract_bounty"), ReleaseButtonText(Bounty));
			Proof.ShotPath = ReleaseShotPath(TEXT("stageone_preview.png"));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("stageone_preview")))
			{
				FailProof(TEXT("preview_shot_request"));
				return;
			}
			Proof.ShotAt = Now;
			Proof.Stage = 9;
			return;
		}
		if (Proof.Stage == 9)
		{
			Freeze();
			const int32 Ready = ShotReady(Proof.ShotAt, Proof.ShotPath);
			if (Ready == 0) return;
			if (Ready < 0) { FailProof(TEXT("preview_shot_timeout")); return; }
			const TSharedPtr<SButton> Bounty = FindReleaseButton(Root, TEXT("KOPFGELDJAGD"), true);
			if (!ClickReleaseButton(Bounty, TEXT("stageone_contract_bounty_click")))
			{
				FailProof(TEXT("contract_click"));
				return;
			}
			Proof.Stage = 10;
			Proof.At = Now + 0.8;
			return;
		}
		if (Proof.Stage == 10)
		{
			Freeze();
			if (Now < Proof.At) return;
			const bool bSelected = HudState->SelectedWaveContract == 2;
			const TSharedPtr<STextBlock> Selected = FindReleaseTextBlock(Root, TEXT("GEWÄHLT ·"));
			LogStageOneText(TEXT("stageone_preview_selected"), Selected);
			const TSharedPtr<SButton> Untouched = FindReleaseButton(Root, TEXT("OHNE TREFFER"), true);
			const TSharedPtr<SButton> Bounty = FindReleaseButton(Root, TEXT("KOPFGELDJAGD"), true);
			LogReleaseButton(TEXT("stageone_contract_untouched_after"), Untouched);
			LogReleaseButton(TEXT("stageone_contract_bounty_after"), Bounty);
			const FString SelectedStr = Selected.IsValid() ? Selected->GetText().ToString() : FString();
			Check(bSelected, TEXT("contract_selected_state"), FString::Printf(TEXT("selected=%d"), static_cast<int32>(HudState->SelectedWaveContract)));
			Check(Selected.IsValid() && ReleaseTextInside(Selected) && ReleaseTextFits(Selected) && SelectedStr.Contains(TEXT("KOPFGELDJAGD")), TEXT("preview_selected_text"), SelectedStr);
			Check(!Bounty.IsValid() && !Untouched.IsValid(), TEXT("contract_buttons_locked"),
				FString::Printf(TEXT("bountyVisible=%d untouchedVisible=%d"), Bounty.IsValid() ? 1 : 0, Untouched.IsValid() ? 1 : 0));
			Proof.ShotPath = ReleaseShotPath(TEXT("stageone_preview_selected.png"));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("stageone_preview_selected")))
			{
				FailProof(TEXT("preview_selected_shot_request"));
				return;
			}
			Proof.ShotAt = Now;
			Proof.Stage = 11;
			return;
		}
		if (Proof.Stage == 11)
		{
			Freeze();
			const int32 Ready = ShotReady(Proof.ShotAt, Proof.ShotPath);
			if (Ready == 0) return;
			if (Ready < 0) { FailProof(TEXT("preview_selected_shot_timeout")); return; }
			SetNormalTime();
			Proof.PreviewWaitAt = Now;
			Proof.Stage = 12;
			ReleaseUiTrace(TEXT("STAGEONE STATE step=active_wait"));
			return;
		}
		if (Proof.Stage == 12)
		{
			if (HudState->bWaveActive && HudState->Wave >= 3 && HudState->ActiveWaveContract == 2
				&& HudState->bBountyActive && !HudState->bShopOpen && !HudState->bPlayerDown)
			{
				Freeze();
				Proof.Stage = 13;
				Proof.At = Now + 0.7;
				ReleaseUiTrace(FString::Printf(TEXT("STAGEONE STATE step=bounty_seen wave=%d contract=%d bounty=\"%s\" reward=\"%s\" left=%.1f"),
					HudState->Wave, static_cast<int32>(HudState->ActiveWaveContract), *HudState->BountyEnemyName,
					*HudState->BountyRewardText, HudState->BountySecondsLeft));
				return;
			}
			if (HasRunOutcome())
			{
				FailProof(TEXT("active_wave_outcome"));
				return;
			}
			if (Now - Proof.PreviewWaitAt > 30.0)
			{
				FailProof(TEXT("active_wave_timeout"));
			}
			return;
		}
		if (Proof.Stage == 13)
		{
			Freeze();
			if (Now < Proof.At) return;
			if (!HudState->bWaveActive || !HudState->bBountyActive || HudState->ActiveWaveContract != 2)
			{
				FailProof(TEXT("bounty_lost"));
				return;
			}
			const TSharedPtr<STextBlock> ActiveContract = FindReleaseTextBlock(Root, TEXT("AUFTRAG ·"));
			const TSharedPtr<STextBlock> BountyTitle = FindReleaseTextBlock(Root, TEXT("KOPFGELD ·"));
			const TSharedPtr<STextBlock> BountyReward = FindReleaseTextBlock(Root, TEXT("Belohnung:"));
			LogStageOneText(TEXT("stageone_active_contract"), ActiveContract);
			LogStageOneText(TEXT("stageone_bounty_title"), BountyTitle);
			LogStageOneText(TEXT("stageone_bounty_reward"), BountyReward);
			const FString ActiveStr = ActiveContract.IsValid() ? ActiveContract->GetText().ToString() : FString();
			const FString BountyTitleStr = BountyTitle.IsValid() ? BountyTitle->GetText().ToString() : FString();
			const FString BountyRewardStr = BountyReward.IsValid() ? BountyReward->GetText().ToString() : FString();
			Check(ActiveContract.IsValid() && ReleaseTextInside(ActiveContract) && ReleaseTextFits(ActiveContract)
				&& ActiveStr.Contains(TEXT("KOPFGELDJAGD")), TEXT("active_contract"), ActiveStr);
			Check(BountyTitle.IsValid() && ReleaseTextInside(BountyTitle) && ReleaseTextFits(BountyTitle)
				&& BountyTitleStr.Contains(TEXT("KOPFGELD")), TEXT("bounty_title"), BountyTitleStr);
			Check(BountyReward.IsValid() && ReleaseTextInside(BountyReward) && ReleaseTextFits(BountyReward)
				&& BountyRewardStr.Contains(TEXT("Belohnung:")), TEXT("bounty_reward"), BountyRewardStr);
			Proof.ShotPath = ReleaseShotPath(TEXT("stageone_active_bounty.png"));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("stageone_active_bounty")))
			{
				FailProof(TEXT("active_bounty_shot_request"));
				return;
			}
			Proof.ShotAt = Now;
			Proof.Stage = 14;
			return;
		}
		if (Proof.Stage == 14)
		{
			Freeze();
			const int32 Ready = ShotReady(Proof.ShotAt, Proof.ShotPath);
			if (Ready == 0) return;
			if (Ready < 0) { FailProof(TEXT("active_bounty_shot_timeout")); return; }
			SetNormalTime();
			// Speed up the rest of wave 3 and the auto-closing shop so wave 4
			// reaches its arena-event preview inside the proof quit budget.
			UGameplayStatics::SetGlobalTimeDilation(World, 2.5f);
			Proof.PreviewWaitAt = Now;
			Proof.Stage = 15;
			ReleaseUiTrace(TEXT("STAGEONE STATE step=event_preview_wait"));
			return;
		}
		if (Proof.Stage == 15)
		{
			if (!Proof.bShopContractsChecked && HudState->bShopOpen && HudState->bWavePreviewValid
				&& !HudState->bWaveActive && !HudState->bPlayerDown && HudState->PreviewWave == 4)
			{
				Freeze();
				// The shop panel mounts the same contract buttons in a second layout.
				const TSharedPtr<SButton> Untouched = FindReleaseButton(Root, TEXT("OHNE TREFFER"), true);
				const TSharedPtr<SButton> Bounty = FindReleaseButton(Root, TEXT("KOPFGELDJAGD"), true);
				LogReleaseButton(TEXT("stageone_shop_contract_untouched"), Untouched);
				LogReleaseButton(TEXT("stageone_shop_contract_bounty"), Bounty);
				Check(Untouched.IsValid() && ReleaseButtonInside(Untouched) && ReleaseButtonTextInside(Untouched) && ReleaseButtonTextFits(Untouched)
					&& ReleaseButtonTextMatches(Untouched, ReleaseContractLabel(WS2StageOne::EWaveContract::Untouched)) && Untouched->IsEnabled(),
					TEXT("contract_shop_untouched"), ReleaseButtonText(Untouched));
				Check(Bounty.IsValid() && ReleaseButtonInside(Bounty) && ReleaseButtonTextInside(Bounty) && ReleaseButtonTextFits(Bounty)
					&& ReleaseButtonTextMatches(Bounty, ReleaseContractLabel(WS2StageOne::EWaveContract::Untouched)) && Bounty->IsEnabled(),
					TEXT("contract_shop_bounty"), ReleaseButtonText(Bounty));
				Proof.bShopContractsChecked = true;
				UGameplayStatics::SetGlobalTimeDilation(World, 2.5f);
				ReleaseUiTrace(TEXT("STAGEONE STATE step=shop_contracts_checked"));
				return;
			}
			if (HudState->bWavePreviewValid && !HudState->bShopOpen && !HudState->bWaveActive && !HudState->bPlayerDown
				&& HudState->PreviewWave == 4 && !HudState->PreviewHeadline.IsEmpty())
			{
				Freeze();
				if (HudState->PreviewEvent == 0)
				{
					FailProof(TEXT("event_preview_missing"));
					return;
				}
				ReleaseUiTrace(FString::Printf(TEXT("STAGEONE STATE step=event_preview_seen wave=%d event=%d pattern=%d headline=\"%s\" detail=\"%s\""),
					HudState->PreviewWave, static_cast<int32>(HudState->PreviewEvent), static_cast<int32>(HudState->PreviewPattern),
					*HudState->PreviewHeadline, *HudState->PreviewDetail));
				Proof.Stage = 16;
				Proof.At = Now + 0.7;
				return;
			}
			if (HasRunOutcome())
			{
				FailProof(TEXT("event_preview_outcome"));
				return;
			}
			if (HudState->bWavePreviewValid && HudState->PreviewWave != 4)
			{
				FailProof(TEXT("event_preview_wrong_wave"));
				return;
			}
			if (Now - Proof.PreviewWaitAt > 90.0)
			{
				FailProof(TEXT("event_preview_timeout"));
			}
			return;
		}
		if (Proof.Stage == 16)
		{
			Freeze();
			if (Now < Proof.At) return;
			if (!HudState->bWavePreviewValid || HudState->bWaveActive || HudState->bShopOpen
				|| HudState->PreviewWave != 4 || HudState->PreviewEvent == 0)
			{
				FailProof(TEXT("event_preview_lost"));
				return;
			}
			const TSharedPtr<SWidget> PreviewCard = ReleasePreviewCard(HudWidget);
			const TSharedPtr<STextBlock> Headline = FindReleaseTextBlockExact(Root, HudState->PreviewHeadline);
			const TSharedPtr<STextBlock> Detail = FindReleaseTextBlockExact(Root, HudState->PreviewDetail);
			LogStageOneText(TEXT("stageone_event_headline"), Headline, PreviewCard);
			LogStageOneText(TEXT("stageone_event_detail"), Detail, PreviewCard);
			const TSharedPtr<SButton> Untouched = FindReleaseButton(Root, TEXT("OHNE TREFFER"), true);
			const TSharedPtr<SButton> Bounty = FindReleaseButton(Root, TEXT("KOPFGELDJAGD"), true);
			LogReleaseButton(TEXT("stageone_event_contract_untouched"), Untouched);
			LogReleaseButton(TEXT("stageone_event_contract_bounty"), Bounty);
			const FString HeadlineStr = Headline.IsValid() ? Headline->GetText().ToString() : FString();
			const FString DetailStr = Detail.IsValid() ? Detail->GetText().ToString() : FString();
			const FString EventName = WS2ArenaEvents::EventName(static_cast<WS2ArenaEvents::EWaveEvent>(HudState->PreviewEvent));
			Check(HudState->PreviewEvent != 0, TEXT("event_preview_state"),
				FString::Printf(TEXT("wave=%d event=%d name=%s"), HudState->PreviewWave, static_cast<int32>(HudState->PreviewEvent), *EventName));
			Check(Headline.IsValid() && ReleaseTextInside(Headline) && ReleaseTextFits(Headline) && ReleaseTextInCard(Headline, PreviewCard)
				&& HeadlineStr.Contains(EventName) && HeadlineStr.Contains(TEXT(" · ")), TEXT("preview_event_headline"), HeadlineStr);
			Check(Detail.IsValid() && ReleaseTextInside(Detail) && ReleaseTextFits(Detail) && ReleaseTextInCard(Detail, PreviewCard)
				&& DetailStr.Equals(HudState->PreviewDetail) && !DetailStr.IsEmpty(), TEXT("preview_event_detail"), DetailStr);
			Check(Untouched.IsValid() && ReleaseButtonInside(Untouched) && ReleaseButtonTextInside(Untouched) && ReleaseButtonTextFits(Untouched)
				&& ReleaseButtonInCard(Untouched, PreviewCard) && ReleaseButtonTextMatches(Untouched, ReleaseContractLabel(WS2StageOne::EWaveContract::Untouched))
				&& Untouched->IsEnabled(), TEXT("contract_event_untouched"), ReleaseButtonText(Untouched));
			Check(Bounty.IsValid() && ReleaseButtonInside(Bounty) && ReleaseButtonTextInside(Bounty) && ReleaseButtonTextFits(Bounty)
				&& ReleaseButtonInCard(Bounty, PreviewCard) && ReleaseButtonTextMatches(Bounty, ReleaseContractLabel(WS2StageOne::EWaveContract::Untouched))
				&& Bounty->IsEnabled(), TEXT("contract_event_bounty"), ReleaseButtonText(Bounty));
			Proof.ShotPath = ReleaseShotPath(TEXT("stageone_preview_event.png"));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("stageone_preview_event")))
			{
				FailProof(TEXT("event_preview_shot_request"));
				return;
			}
			Proof.ShotAt = Now;
			Proof.Stage = 17;
			return;
		}
		if (Proof.Stage == 17)
		{
			Freeze();
			const int32 Ready = ShotReady(Proof.ShotAt, Proof.ShotPath);
			if (Ready == 0) return;
			if (Ready < 0) { FailProof(TEXT("event_preview_shot_timeout")); return; }
			SetNormalTime();
			// Keep going to wave 5: after the event wave 4 the next preview must
			// show the boss headline and detail in the same card.
			UGameplayStatics::SetGlobalTimeDilation(World, 2.5f);
			Proof.PreviewWaitAt = Now;
			Proof.Stage = 18;
			ReleaseUiTrace(TEXT("STAGEONE STATE step=boss_preview_wait"));
			return;
		}
		if (Proof.Stage == 18)
		{
			if (HasRunOutcome())
			{
				FailProof(TEXT("boss_preview_outcome"));
				return;
			}
			if (HudState->bWavePreviewValid && !HudState->bShopOpen && !HudState->bWaveActive && !HudState->bPlayerDown
				&& HudState->PreviewWave == 5 && !HudState->PreviewHeadline.IsEmpty())
			{
				Freeze();
				if (!HudState->bPreviewBossWave)
				{
					ReleaseUiTrace(FString::Printf(TEXT("STAGEONE STATE step=boss_preview_missing wave=%d boss=%d event=%d pattern=%d headline=\"%s\""),
						HudState->PreviewWave, HudState->bPreviewBossWave ? 1 : 0, static_cast<int32>(HudState->PreviewEvent),
						static_cast<int32>(HudState->PreviewPattern), *HudState->PreviewHeadline));
					FailProof(TEXT("boss_preview_missing"));
					return;
				}
				ReleaseUiTrace(FString::Printf(TEXT("STAGEONE STATE step=boss_preview_seen wave=%d boss=%d event=%d pattern=%d headline=\"%s\" detail=\"%s\""),
					HudState->PreviewWave, HudState->bPreviewBossWave ? 1 : 0, static_cast<int32>(HudState->PreviewEvent),
					static_cast<int32>(HudState->PreviewPattern), *HudState->PreviewHeadline, *HudState->PreviewDetail));
				Proof.Stage = 19;
				Proof.At = Now + 0.7;
				return;
			}
			if (HudState->bWavePreviewValid && HudState->PreviewWave > 5)
			{
				FailProof(TEXT("boss_preview_wrong_wave"));
				return;
			}
			if (Now - Proof.PreviewWaitAt > 120.0)
			{
				FailProof(TEXT("boss_preview_timeout"));
			}
			return;
		}
		if (Proof.Stage == 19)
		{
			Freeze();
			if (Now < Proof.At) return;
			if (!HudState->bWavePreviewValid || HudState->bWaveActive || HudState->bShopOpen
				|| HudState->PreviewWave != 5 || !HudState->bPreviewBossWave || HudState->PreviewHeadline.IsEmpty())
			{
				FailProof(TEXT("boss_preview_lost"));
				return;
			}
			const TSharedPtr<SWidget> PreviewCard = ReleasePreviewCard(HudWidget);
			const TSharedPtr<STextBlock> Headline = FindReleaseTextBlockExact(Root, HudState->PreviewHeadline);
			const TSharedPtr<STextBlock> Detail = FindReleaseTextBlockExact(Root, HudState->PreviewDetail);
			LogStageOneText(TEXT("stageone_boss_headline"), Headline, PreviewCard);
			LogStageOneText(TEXT("stageone_boss_detail"), Detail, PreviewCard);
			const FString HeadlineStr = Headline.IsValid() ? Headline->GetText().ToString() : FString();
			const FString DetailStr = Detail.IsValid() ? Detail->GetText().ToString() : FString();
			Check(HudState->PreviewWave == 5 && HudState->bPreviewBossWave, TEXT("boss_preview_state"),
				FString::Printf(TEXT("wave=%d boss=%d event=%d pattern=%d"), HudState->PreviewWave,
					HudState->bPreviewBossWave ? 1 : 0, static_cast<int32>(HudState->PreviewEvent),
					static_cast<int32>(HudState->PreviewPattern)));
			Check(Headline.IsValid() && ReleaseTextInside(Headline) && ReleaseTextFits(Headline) && ReleaseTextInCard(Headline, PreviewCard)
				&& HeadlineStr.Contains(TEXT("BOSSWELLE")) && HeadlineStr.Contains(TEXT(" · ")), TEXT("preview_boss_headline"), HeadlineStr);
			Check(Detail.IsValid() && ReleaseTextInside(Detail) && ReleaseTextFits(Detail) && ReleaseTextInCard(Detail, PreviewCard)
				&& DetailStr.Equals(HudState->PreviewDetail) && !DetailStr.IsEmpty(), TEXT("preview_boss_detail"), DetailStr);
			const TSharedPtr<SButton> Untouched = FindReleaseButton(Root, TEXT("OHNE TREFFER"), true);
			const TSharedPtr<SButton> Bounty = FindReleaseButton(Root, TEXT("KOPFGELDJAGD"), true);
			LogReleaseButton(TEXT("stageone_boss_contract_untouched"), Untouched);
			LogReleaseButton(TEXT("stageone_boss_contract_bounty"), Bounty);
			Check(Untouched.IsValid() && ReleaseButtonInside(Untouched) && ReleaseButtonTextInside(Untouched) && ReleaseButtonTextFits(Untouched)
				&& ReleaseButtonInCard(Untouched, PreviewCard) && ReleaseButtonTextMatches(Untouched, ReleaseContractLabel(WS2StageOne::EWaveContract::Untouched))
				&& Untouched->IsEnabled(), TEXT("contract_boss_untouched"), ReleaseButtonText(Untouched));
			Check(Bounty.IsValid() && ReleaseButtonInside(Bounty) && ReleaseButtonTextInside(Bounty) && ReleaseButtonTextFits(Bounty)
				&& ReleaseButtonInCard(Bounty, PreviewCard) && ReleaseButtonTextMatches(Bounty, ReleaseContractLabel(WS2StageOne::EWaveContract::Untouched))
				&& Bounty->IsEnabled(), TEXT("contract_boss_bounty"), ReleaseButtonText(Bounty));
			Proof.ShotPath = ReleaseShotPath(TEXT("stageone_preview_boss.png"));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("stageone_preview_boss")))
			{
				FailProof(TEXT("boss_preview_shot_request"));
				return;
			}
			Proof.ShotAt = Now;
			Proof.Stage = 20;
			return;
		}
		if (Proof.Stage == 20)
		{
			Freeze();
			const int32 Ready = ShotReady(Proof.ShotAt, Proof.ShotPath);
			if (Ready == 0) return;
			if (Ready < 0) { FailProof(TEXT("boss_preview_shot_timeout")); return; }
			SetNormalTime();
			ReleaseUiTrace(FString::Printf(TEXT("STAGEONE RESULT result=%s fails=%d"),
				Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.4;
			return;
		}
		return;
	}

	if (Mode == TEXT("death"))
	{
		struct FStageOneDeathProof
		{
			int32 Stage = 0;
			int32 Fails = 0;
			double At = 0.0;
			double QuitAt = 0.0;
			double StartedAt = 0.0;
			double ShotAt = 0.0;
			double ScrollAt = 0.0;
			double WaitAt = 0.0;
			FString ShotPath;
		};
		static FStageOneDeathProof Proof;
		const auto Freeze = [World]() { UGameplayStatics::SetGlobalTimeDilation(World, 0.05f); };
		const auto ShotReady = [&Now](double RequestedAt, const FString& Path) -> int
		{
			if (FScreenshotRequest::IsScreenshotRequested())
			{
				return Now - RequestedAt > 12.0 ? -1 : 0;
			}
			if (!IFileManager::Get().FileExists(*Path))
			{
				return Now - RequestedAt > 12.0 ? -1 : 0;
			}
			return Now - RequestedAt >= 0.35 ? 1 : 0;
		};
		const auto FailProof = [this, &Now](const TCHAR* Reason)
		{
			++Proof.Fails;
			ReleaseUiTrace(FString::Printf(TEXT("DEATH HUD FAIL reason=%s"), Reason));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.5;
			if (UWorld* FailWorld = GetWorld())
			{
				UGameplayStatics::SetGlobalTimeDilation(FailWorld, 1.f);
			}
		};
		const auto Check = [](bool bOk, const TCHAR* Name, const FString& Detail)
		{
			if (!bOk)
			{
				++Proof.Fails;
			}
			ReleaseUiTrace(FString::Printf(TEXT("DEATH HUD CHECK name=%s pass=%d detail=\"%s\""),
				Name, bOk ? 1 : 0, *Detail.ReplaceCharWithEscapedChar()));
		};
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 90 && Now >= Proof.QuitAt && !FScreenshotRequest::IsScreenshotRequested())
			{
				Proof.Stage = 91;
				ReleaseUiTrace(FString::Printf(TEXT("DEATH HUD PROOF EXIT result=%s fails=%d"),
					Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		if (Proof.Stage == 0)
		{
			AWS2PlayerPawn* HudPawn = IsValid(GetPawn()) ? Cast<AWS2PlayerPawn>(GetPawn()) : nullptr;
			if (!HudState.IsValid() || !HudWidget.IsValid() || !HudPawn || HasRunOutcome() || bMenuVisible
				|| !HudState->bWaveActive || HudState->bShopOpen)
			{
				if (Proof.StartedAt > 0.0 && Now - Proof.StartedAt > 120.0)
				{
					FailProof(TEXT("wave_timeout"));
				}
				else if (Proof.StartedAt <= 0.0 && HudState.IsValid() && HudWidget.IsValid())
				{
					Proof.StartedAt = Now;
				}
				return;
			}
			if (Proof.StartedAt <= 0.0)
			{
				Proof.StartedAt = Now;
			}
			if (Now - Proof.StartedAt < 5.0)
			{
				return;
			}
#if !UE_BUILD_SHIPPING
			// Dev capture helper (-ws2proofmultidamage=1): seeds the real run damage
			// counters before the defeat so the defeat result screen shows the full
			// overview with top sources and the bundled remainder row.
			{
				int32 MultiDamageFlag = 0;
				FParse::Value(FCommandLine::Get(), TEXT("ws2proofmultidamage="), MultiDamageFlag);
				static bool bDeathMultiDamageInjected = false;
				if (MultiDamageFlag != 0 && !bDeathMultiDamageInjected && GetWorld())
				{
					if (AWS2GameMode* Game = GetWorld()->GetAuthGameMode<AWS2GameMode>())
					{
						if (AWS2Crowd* Crowd = Game->GetCrowd())
						{
							bDeathMultiDamageInjected = true;
							TArray<FWS2WaveWeaponReport> FakeWeapons;
							const auto AddFake = [&FakeWeapons](const TCHAR* Id, double Damage)
							{
								FWS2WaveWeaponReport Row;
								Row.WeaponId = Id;
								Row.DamageDealt = Damage;
								FakeWeapons.Add(Row);
							};
							AddFake(TEXT("pistol"), 12500.0);
							AddFake(TEXT("shotgun"), 9800.0);
							AddFake(TEXT("smg"), 7600.0);
							AddFake(TEXT("chaingun"), 6100.0);
							AddFake(TEXT("sniper"), 4900.0);
							AddFake(TEXT("flamer"), 3700.0);
							AddFake(TEXT("medgun"), 2600.0);
							AddFake(TEXT("shredder"), 1800.0);
							Crowd->AddRunDamageForProof(HudPawn, FakeWeapons, 4200.0, 900.0);
							ReleaseUiTrace(TEXT("DEATH HUD MULTIDAMAGE seeded=1 weapons=8 ability=4200 unattributed=900 total=54100"));
						}
					}
				}
			}
#endif
			HudPawn->ApplyContactDamage(50000.f, EWS2IncomingDamage::Contact, FVector2D::ZeroVector, TEXT("Brut"), TEXT("Kontakt"));
			if (!HudPawn->bDown)
			{
				HudPawn->ApplyContactDamage(50000.f, EWS2IncomingDamage::Contact, FVector2D::ZeroVector, TEXT("Brut"), TEXT("Kontakt"));
			}
			ReleaseUiTrace(FString::Printf(TEXT("DEATH HUD STATE step=down down=%d hp=%.2f"), HudPawn->bDown ? 1 : 0, HudPawn->Hp));
			Proof.Stage = 1;
			Proof.At = Now + 2.5;
			return;
		}
		if (Proof.Stage == 1)
		{
			if (!HasRunOutcome() || !HudState.IsValid() || HudState->Outcome != EWS2RunOutcome::Defeat)
			{
				if (Now - Proof.At > 15.0)
				{
					FailProof(TEXT("outcome_timeout"));
				}
				return;
			}
			if (Now < Proof.At)
			{
				return;
			}
			Freeze();
#if !UE_BUILD_SHIPPING
			// Touch result screen scrolls at full design size. On touch, first bring
			// the damage breakdown into view and capture it, then bring the death
			// coach into view for the visibility checks and the coach screenshot.
			// Desktop keeps the fitted panel (no result scroll box) and skips this.
			if (HudWidget.IsValid())
			{
				if (const TSharedPtr<SScrollBox> ResultScroll = HudWidget->GetResultScrollWidgetForTest())
				{
					if (const TSharedPtr<STextBlock> Heading = HudWidget->GetResultDamageBreakdownHeadingWidgetForTest())
					{
						ResultScroll->ScrollDescendantIntoView(Heading, false, EDescendantScrollDestination::TopOrLeft, 12.f);
						Proof.WaitAt = FPlatformTime::Seconds();
						Proof.Stage = 4;
						return;
					}
				}
			}
#endif
			Proof.ScrollAt = FPlatformTime::Seconds();
			Proof.Stage = 3;
			return;
		}
		if (Proof.Stage == 4)
		{
			Freeze();
			if (FPlatformTime::Seconds() - Proof.WaitAt < 0.45)
			{
				return;
			}
			Proof.ShotPath = ReleaseShotPath(TEXT("death_breakdown.png"));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("death_breakdown")))
			{
				FailProof(TEXT("death_breakdown_shot_request"));
				return;
			}
			Proof.WaitAt = FPlatformTime::Seconds();
			Proof.Stage = 5;
			return;
		}
		if (Proof.Stage == 5)
		{
			Freeze();
			if (FScreenshotRequest::IsScreenshotRequested() || !IFileManager::Get().FileExists(*Proof.ShotPath))
			{
				if (FPlatformTime::Seconds() - Proof.WaitAt > 15.0)
				{
					FailProof(TEXT("death_breakdown_shot_timeout"));
				}
				return;
			}
#if !UE_BUILD_SHIPPING
			if (HudWidget.IsValid())
			{
				if (const TSharedPtr<SScrollBox> ResultScroll = HudWidget->GetResultScrollWidgetForTest())
				{
					if (const TSharedPtr<SWidget> Coach = HudWidget->GetDeathCoachWidgetForTest())
					{
						ResultScroll->ScrollDescendantIntoView(Coach, false, EDescendantScrollDestination::TopOrLeft, 12.f);
					}
				}
			}
#endif
			Proof.ScrollAt = FPlatformTime::Seconds();
			Proof.Stage = 3;
			return;
		}
		if (Proof.Stage == 3)
		{
			Freeze();
			if (FPlatformTime::Seconds() - Proof.ScrollAt < 0.45)
			{
				return;
			}
			const TSharedPtr<SWidget> Root = HudWidget;
			const FString TipText = TEXT("TIPP · ") + HudState->DeathTipText;
			const TSharedPtr<STextBlock> Title = FindReleaseTextBlockExact(Root, TEXT("TODES-COACH"));
			const TSharedPtr<STextBlock> Cause = FindReleaseTextBlockExact(Root, HudState->DeathCauseText);
			const TSharedPtr<STextBlock> Tip = FindReleaseTextBlockExact(Root, TipText);
			LogStageOneText(TEXT("death_title"), Title);
			LogStageOneText(TEXT("death_cause"), Cause);
			LogStageOneText(TEXT("death_tip"), Tip);
			Check(Title.IsValid() && ReleaseTextInside(Title) && ReleaseTextFits(Title), TEXT("death_title"), TEXT("TODES-COACH"));
			Check(Cause.IsValid() && ReleaseTextInside(Cause) && ReleaseTextFits(Cause)
				&& HudState->DeathCauseText.Contains(TEXT("Brut")) && HudState->DeathCauseText.Contains(TEXT("Kontakt"))
				&& HudState->DeathCauseText.Contains(TEXT("Schaden")), TEXT("death_cause"), HudState->DeathCauseText);
			Check(Tip.IsValid() && ReleaseTextInside(Tip) && ReleaseTextFits(Tip) && TipText.Contains(TEXT("TIPP ·")), TEXT("death_tip"), TipText);
			Proof.ShotPath = ReleaseShotPath(TEXT("death_coach.png"));
			if (!RequestReleaseShot(Proof.ShotPath, TEXT("death_coach")))
			{
				FailProof(TEXT("death_shot_request"));
				return;
			}
			Proof.ShotAt = Now;
			Proof.Stage = 2;
			return;
		}
		if (Proof.Stage == 2)
		{
			Freeze();
			const int32 Ready = ShotReady(Proof.ShotAt, Proof.ShotPath);
			if (Ready == 0) return;
			if (Ready < 0) { FailProof(TEXT("death_shot_timeout")); return; }
			UGameplayStatics::SetGlobalTimeDilation(World, 1.f);
			ReleaseUiTrace(FString::Printf(TEXT("DEATH HUD PROOF DONE result=%s fails=%d"),
				Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.4;
			return;
		}
		return;
	}

	if (Mode == TEXT("lan"))
	{
		struct FLanProof
		{
			int32 Stage = 0;
			double At = 0.0;
			double QuitAt = 0.0;
			double WaitStarted = 0.0;
			double KickDeadline = 0.0;
			bool bKickProof = false;
			FString Code;
		};
		static FLanProof Proof;
		const AWS2GameState* NetState = GetWorld() ? GetWorld()->GetGameState<AWS2GameState>() : nullptr;
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 90 && Proof.QuitAt > 0.0 && Now >= Proof.QuitAt && !FScreenshotRequest::IsScreenshotRequested())
			{
				Proof.Stage = 91;
				ReleaseUiTrace(TEXT("LAN PROOF QUIT"));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		const TSharedPtr<SWidget> Root = MenuWidget;
		if (!bMenuVisible || !Root.IsValid())
		{
			return;
		}
		const TSharedPtr<STextBlock> Title = FindReleaseTextBlock(Root, TEXT("LAN-WARTELOBBY"));
		if (!Title.IsValid())
		{
			return;
		}
		const auto FindKickButton = [&]() -> TSharedPtr<SButton>
		{
			TArray<TSharedPtr<SButton>> Buttons;
			CollectReleaseButtons(Root.ToSharedRef(), Buttons);
			for (const TSharedPtr<SButton>& Button : Buttons)
			{
				if (ReleaseButtonText(Button).Contains(TEXT("ENTFERNEN")))
				{
					return Button;
				}
			}
			return nullptr;
		};
		if (Proof.Stage == 0)
		{
			if (Proof.At == 0.0)
			{
				Proof.bKickProof = FParse::Param(FCommandLine::Get(), TEXT("ws2lankickproof"));
				Proof.WaitStarted = Now;
				TArray<TSharedPtr<STextBlock>> Blocks;
				CollectReleaseTextBlocks(Root.ToSharedRef(), Blocks);
				for (const TSharedPtr<STextBlock>& Block : Blocks)
				{
					const FString Text = Block->GetText().ToString().TrimStartAndEnd();
					if (Text.Len() == 14 && Text[4] == TEXT('-') && Text[9] == TEXT('-'))
					{
						Proof.Code = Text;
						break;
					}
				}
				Proof.At = Now + (Proof.bKickProof ? 0.3 : 0.8);
				return;
			}
			const int32 Players = NetState ? NetState->NumPlayers() : 0;
			if (Proof.bKickProof && Players < 2)
			{
				if (Now - Proof.WaitStarted > 35.0)
				{
					ReleaseUiTrace(TEXT("LAN KICK PROOF FAIL reason=guest_join_timeout"));
					Proof.Stage = 90;
					Proof.QuitAt = Now + 0.5;
				}
				return;
			}
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("lan_waiting_lobby.png")), TEXT("lan_waiting_lobby"));
			LogReleaseTextBlock(TEXT("lan_title"), Title);
			LogReleaseTextBlock(TEXT("lan_invite_header"), FindReleaseTextBlock(Root, TEXT("EINLADUNGSCODE")));
			LogReleaseTextBlock(TEXT("lan_invite_code"), FindReleaseTextBlock(Root, Proof.Code));
			LogReleaseTextBlock(TEXT("lan_invite_address"), FindReleaseTextBlock(Root, TEXT("ADRESSE")));
			LogReleaseTextBlock(TEXT("lan_roster"), FindReleaseTextBlock(Root, TEXT("Spieler:")));
			LogReleaseButton(TEXT("lan_kick_button"), FindKickButton());
			LogReleaseTextBlock(TEXT("lan_settings_header"), FindReleaseTextBlock(Root, TEXT("SPIEL-EINSTELLUNGEN")));
			LogReleaseButton(TEXT("lan_settings_confirm"), FindReleaseButton(Root, TEXT("EINSTELLUNGEN BESTÄTIGEN")));
			{
				FVector2D QrPos(0.0, 0.0);
				FVector2D QrSize(0.0, 0.0);
				const bool bQr = FindReleaseWidgetBounds(Root.ToSharedRef(), FName(TEXT("SWS2LanInviteQr")), QrPos, QrSize);
				ReleaseUiTrace(FString::Printf(TEXT("UI PROOF QR tag=lan_invite_qr found=%d pos=(%.1f,%.1f) size=(%.1f,%.1f) viewport=%.0fx%.0f"),
					bQr ? 1 : 0, QrPos.X, QrPos.Y, QrSize.X, QrSize.Y, ReleaseViewportSize().X, ReleaseViewportSize().Y));
			}
			if (Proof.bKickProof)
			{
				ReleaseUiTrace(FString::Printf(TEXT("LAN PROOF TWO PLAYERS players=%d result=%s"), Players, Players >= 2 ? TEXT("PASS") : TEXT("FAIL")));
			}
			Proof.At = Now + 0.6;
			Proof.Stage = 1;
			return;
		}
		if (Proof.Stage == 1)
		{
			if (Now < Proof.At)
			{
				return;
			}
			if (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 2.0)
			{
				return;
			}
			if (!Proof.bKickProof)
			{
				ReleaseUiTrace(FString::Printf(TEXT("LAN PROOF DONE code=%s"), *Proof.Code));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			const TSharedPtr<SButton> Kick = FindKickButton();
			if (!Kick.IsValid() || !ClickReleaseButton(Kick, TEXT("lan_kick_button")))
			{
				ReleaseUiTrace(TEXT("LAN KICK PROOF FAIL reason=kick_button_missing_or_click_failed"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			Proof.KickDeadline = Now + 6.0;
			Proof.At = Now + 0.4;
			Proof.Stage = 2;
			return;
		}
		if (Proof.Stage == 2)
		{
			if (Now < Proof.At)
			{
				return;
			}
			const int32 After = NetState ? NetState->NumPlayers() : 0;
			if (After >= 2 && Now < Proof.KickDeadline)
			{
				return;
			}
			ReleaseUiTrace(FString::Printf(TEXT("LAN KICK PROOF before=2 after=%d result=%s"), After, After == 1 ? TEXT("PASS") : TEXT("FAIL")));
			RequestReleaseShot(ReleaseShotPath(TEXT("lan_after_kick.png")), TEXT("lan_after_kick"));
			Proof.At = Now + 0.6;
			Proof.Stage = 3;
			return;
		}
		if (Proof.Stage == 3)
		{
			if (Now < Proof.At)
			{
				return;
			}
			if (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 2.0)
			{
				return;
			}
			ReleaseUiTrace(FString::Printf(TEXT("LAN PROOF DONE code=%s kick=1"), *Proof.Code));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.8;
			return;
		}
	}

	// Focused options-menu proof for the non-boss attack warning option in its ON state.
	if (WS2_PROOF_FLAG("ws2dangeroptionsproof"))
	{
		struct FDangerOptionsProof
		{
			int32 Stage = 0;
			double At = 0.0;
			double StartedAt = 0.0;
			int32 Fails = 0;
			FString ShotPath;
		};
		static FDangerOptionsProof Opt;
		if (Opt.Stage >= 90)
		{
			if (Opt.Stage == 90 && Now >= Opt.At && !FScreenshotRequest::IsScreenshotRequested())
			{
				Opt.Stage = 91;
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		if (Opt.StartedAt == 0.0) Opt.StartedAt = Now;
		const TSharedPtr<SWidget> OptRoot = MenuWidget;
		if (!bMenuVisible || !OptRoot.IsValid())
		{
			if (Now - Opt.StartedAt > 30.0)
			{
				ReleaseUiTrace(TEXT("OPTIONS DANGER PROOF FAIL reason=menu_missing"));
				Opt.Stage = 90; Opt.At = Now + 0.3;
			}
			return;
		}
		const TSharedPtr<SScrollBox> OptScroll = FindReleaseScrollBox(OptRoot.ToSharedRef());
		if (!OptScroll.IsValid()) return;
		if (Opt.Stage == 0)
		{
			Opt.ShotPath = ReleaseShotPath(TEXT("options_danger_markers.png"));
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(OptRoot, TEXT("Angriffswarnung für normale Gegner"));
			if (Opt.ShotPath.IsEmpty() || !Row.IsValid())
			{
				++Opt.Fails;
				ReleaseUiTrace(FString::Printf(TEXT("OPTIONS DANGER PROOF FAIL reason=row_or_dir_missing dir=%s row=%d"),
					Opt.ShotPath.IsEmpty() ? TEXT("missing") : TEXT("ok"), Row.IsValid() ? 1 : 0));
				Opt.Stage = 90; Opt.At = Now + 0.3;
				return;
			}
			OptScroll->ScrollDescendantIntoView(Row, false, EDescendantScrollDestination::Center);
			Opt.At = Now + 0.7;
			Opt.Stage = 1;
			return;
		}
		if (Opt.Stage == 1)
		{
			if (Now < Opt.At) return;
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(OptRoot, TEXT("Angriffswarnung für normale Gegner"));
			const FString RowText = ReleaseButtonText(Row);
			const bool bEnabled = WS2InterfaceStyle::EnemyDangerMarkersEnabled();
			const bool bOk = Row.IsValid() && bEnabled
				&& RowText.Contains(TEXT("Angriffswarnung für normale Gegner")) && RowText.EndsWith(TEXT("AN"));
			if (!bOk) ++Opt.Fails;
			LogReleaseButton(TEXT("options_danger_markers"), Row);
			LogReleaseTextBlock(TEXT("options_danger_help"), FindReleaseTextBlock(OptRoot, TEXT("ANGRIFFSWARNUNG FÜR NORMALE GEGNER zeigt")));
			RequestReleaseShot(Opt.ShotPath, TEXT("options_danger_markers"));
			ReleaseUiTrace(FString::Printf(TEXT("OPTIONS DANGER PROOF row=\"%s\" enabled=%d result=%s"), *RowText, bEnabled ? 1 : 0, bOk ? TEXT("PASS") : TEXT("FAIL")));
			Opt.At = Now + 0.7;
			Opt.Stage = 2;
			return;
		}
		if (Opt.Stage == 2)
		{
			if (Now < Opt.At || FScreenshotRequest::IsScreenshotRequested() || !IFileManager::Get().FileExists(*Opt.ShotPath))
			{
				if (Now - Opt.At > 14.0)
				{
					++Opt.Fails;
					ReleaseUiTrace(TEXT("OPTIONS DANGER PROOF FAIL reason=shot_timeout"));
					Opt.Stage = 90; Opt.At = Now + 0.3;
				}
				return;
			}
			ReleaseUiTrace(FString::Printf(TEXT("OPTIONS DANGER PROOF DONE fails=%d shot=%s"), Opt.Fails, *Opt.ShotPath));
			Opt.Stage = 90;
			Opt.At = Now + 0.4;
			return;
		}
		return;
	}

	// Focused options-menu proof for "Bildschirm-Erschütterung aus" in its ON state
	// (run together with -ws2optionsproof and -ws2shakeoffproof).
	if (WS2_PROOF_FLAG("ws2shakeoptionsproof"))
	{
		struct FShakeOptionsProof
		{
			int32 Stage = 0;
			double At = 0.0;
			double StartedAt = 0.0;
			int32 Fails = 0;
			FString ShotPath;
		};
		static FShakeOptionsProof Opt;
		if (Opt.Stage >= 90)
		{
			if (Opt.Stage == 90 && Now >= Opt.At && !FScreenshotRequest::IsScreenshotRequested())
			{
				Opt.Stage = 91;
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		if (Opt.StartedAt == 0.0) Opt.StartedAt = Now;
		const TSharedPtr<SWidget> OptRoot = MenuWidget;
		if (!bMenuVisible || !OptRoot.IsValid())
		{
			if (Now - Opt.StartedAt > 30.0)
			{
				ReleaseUiTrace(TEXT("OPTIONS SHAKE PROOF FAIL reason=menu_missing"));
				Opt.Stage = 90; Opt.At = Now + 0.3;
			}
			return;
		}
		const TSharedPtr<SScrollBox> OptScroll = FindReleaseScrollBox(OptRoot.ToSharedRef());
		if (!OptScroll.IsValid()) return;
		if (Opt.Stage == 0)
		{
			Opt.ShotPath = ReleaseShotPath(TEXT("options_shake_off.png"));
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(OptRoot, TEXT("Bildschirm-Erschütterung aus"));
			if (Opt.ShotPath.IsEmpty() || !Row.IsValid())
			{
				++Opt.Fails;
				ReleaseUiTrace(FString::Printf(TEXT("OPTIONS SHAKE PROOF FAIL reason=row_or_dir_missing dir=%s row=%d"),
					Opt.ShotPath.IsEmpty() ? TEXT("missing") : TEXT("ok"), Row.IsValid() ? 1 : 0));
				Opt.Stage = 90; Opt.At = Now + 0.3;
				return;
			}
			OptScroll->ScrollDescendantIntoView(Row, false, EDescendantScrollDestination::Center);
			Opt.At = Now + 0.7;
			Opt.Stage = 1;
			return;
		}
		if (Opt.Stage == 1)
		{
			if (Now < Opt.At) return;
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(OptRoot, TEXT("Bildschirm-Erschütterung aus"));
			// Persistence proof (-ws2shakeoffpersist=1): click the real row once so the
			// normal save path writes "ScreenShakeOff" into GameUserSettings.ini.
			if (WS2_PROOF_FLAG("ws2shakeoffpersist") && Row.IsValid() && !WS2InterfaceStyle::ScreenShakeOffEnabled())
			{
				ClickReleaseButton(Row, TEXT("options_shake_off_persist"));
			}
			const FString RowText = ReleaseButtonText(Row);
			const bool bEnabled = WS2InterfaceStyle::ScreenShakeOffEnabled();
			const TSharedPtr<STextBlock> Help = FindReleaseTextBlock(OptRoot, TEXT("BILDSCHIRM-ERSCHÜTTERUNG AUS unterdrückt"));
			const bool bOk = Row.IsValid() && bEnabled && Help.IsValid()
				&& RowText.Contains(TEXT("Bildschirm-Erschütterung aus")) && RowText.EndsWith(TEXT("AN"));
			if (!bOk) ++Opt.Fails;
			LogReleaseButton(TEXT("options_shake_off"), Row);
			LogReleaseTextBlock(TEXT("options_shake_help"), Help);
			RequestReleaseShot(Opt.ShotPath, TEXT("options_shake_off"));
			ReleaseUiTrace(FString::Printf(TEXT("OPTIONS SHAKE PROOF row=\"%s\" enabled=%d help=%d result=%s"),
				*RowText, bEnabled ? 1 : 0, Help.IsValid() ? 1 : 0, bOk ? TEXT("PASS") : TEXT("FAIL")));
			Opt.At = Now + 0.7;
			Opt.Stage = 2;
			return;
		}
		if (Opt.Stage == 2)
		{
			if (Now < Opt.At || FScreenshotRequest::IsScreenshotRequested() || !IFileManager::Get().FileExists(*Opt.ShotPath))
			{
				if (Now - Opt.At > 14.0)
				{
					++Opt.Fails;
					ReleaseUiTrace(TEXT("OPTIONS SHAKE PROOF FAIL reason=shot_timeout"));
					Opt.Stage = 90; Opt.At = Now + 0.3;
				}
				return;
			}
			ReleaseUiTrace(FString::Printf(TEXT("OPTIONS SHAKE PROOF DONE fails=%d shot=%s"), Opt.Fails, *Opt.ShotPath));
			Opt.Stage = 90;
			Opt.At = Now + 0.4;
			return;
		}
		return;
	}

	if (Mode == TEXT("options"))
	{
		struct FOptionsProof
		{
			int32 Stage = 0;
			double At = 0.0;
			double QuitAt = 0.0;
			int32 Fails = 0;
			int32 TouchHandBefore = 0;
			bool bTouch = false;
			FString HudSizeBefore;
			FString TipsBefore;
		};
		static FOptionsProof Proof;
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 90 && Proof.QuitAt > 0.0 && Now >= Proof.QuitAt && !FScreenshotRequest::IsScreenshotRequested())
			{
				Proof.Stage = 91;
				ReleaseUiTrace(FString::Printf(TEXT("OPTIONS PROOF QUIT fails=%d"), Proof.Fails));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		const TSharedPtr<SWidget> Root = MenuWidget;
		if (!bMenuVisible || !Root.IsValid())
		{
			return;
		}
		TSharedPtr<SScrollBox> Scroll = FindReleaseScrollBox(Root.ToSharedRef());
		if (!Scroll.IsValid())
		{
			return;
		}
		const auto FailStage = [&](const TCHAR* Reason)
		{
			++Proof.Fails;
			ReleaseUiTrace(FString::Printf(TEXT("OPTIONS PROOF FAIL stage=%d reason=%s"), Proof.Stage, Reason));
		};
		const auto WaitShot = [&]() -> bool
		{
			if (Now < Proof.At)
			{
				return true;
			}
			if (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 2.0)
			{
				return true;
			}
			return false;
		};
		const auto FindTouchHandButton = [&]() -> TSharedPtr<SButton>
		{
			const TSharedPtr<STextBlock> Label = FindReleaseTextBlock(Root, TEXT("Touch-Hand"));
			TSharedPtr<SWidget> RowWidget = Label.IsValid() ? Label->GetParentWidget() : nullptr;
			for (int32 Depth = 0; RowWidget.IsValid() && Depth < 3; ++Depth)
			{
				TArray<TSharedPtr<SButton>> Buttons;
				CollectReleaseButtons(RowWidget.ToSharedRef(), Buttons);
				if (Buttons.Num() > 0)
				{
					return Buttons[0];
				}
				if (RowWidget->GetType() == FName(TEXT("SHorizontalBox")))
				{
					break;
				}
				RowWidget = RowWidget->GetParentWidget();
			}
			return nullptr;
		};
		switch (Proof.Stage)
		{
		case 0:
			if (Proof.At == 0.0)
			{
				Proof.At = Now + 0.8;
				return;
			}
			if (Now < Proof.At)
			{
				return;
			}
			Scroll->ScrollToStart();
			Proof.At = Now + 0.65;
			Proof.Stage = 1;
			return;
		case 1:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_top.png")), TEXT("options_top"));
			LogReleaseButton(TEXT("options_top_lowvision"), FindReleaseSettingRow(Root, TEXT("SEHHILFE-MODUS")));
			LogReleaseButton(TEXT("options_top_flash"), FindReleaseSettingRow(Root, TEXT("Weniger Blitzen")));
			Proof.At = Now + 0.6;
			Proof.Stage = 2;
			return;
		case 2:
		{
			if (WaitShot())
			{
				return;
			}
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(Root, TEXT("Weniger Blitzen"));
			if (!Row.IsValid())
			{
				FailStage(TEXT("flash_row_missing"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			Scroll->ScrollDescendantIntoView(Row, false, EDescendantScrollDestination::Center);
			Proof.At = Now + 0.65;
			Proof.Stage = 3;
			return;
		}
		case 3:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_accessibility.png")), TEXT("options_accessibility"));
			LogReleaseButton(TEXT("options_flash_row"), FindReleaseSettingRow(Root, TEXT("Weniger Blitzen")));
			LogReleaseTextBlock(TEXT("options_flash_help"), FindReleaseTextBlock(Root, TEXT("Weniger Blitzen dämpft")));
			Proof.At = Now + 0.6;
			Proof.Stage = 4;
			return;
		case 4:
		{
			if (WaitShot())
			{
				return;
			}
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(Root, TEXT("KAMERAEFFEKTE"));
			if (!Row.IsValid())
			{
				FailStage(TEXT("camera_row_missing"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			Scroll->ScrollDescendantIntoView(Row, false, EDescendantScrollDestination::Center);
			Proof.At = Now + 0.65;
			Proof.Stage = 5;
			return;
		}
		case 5:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_motion.png")), TEXT("options_motion"));
			LogReleaseButton(TEXT("options_camera_row"), FindReleaseSettingRow(Root, TEXT("KAMERAEFFEKTE")));
			Proof.At = Now + 0.6;
			Proof.Stage = 6;
			return;
		case 6:
		{
			if (WaitShot())
			{
				return;
			}
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(Root, TEXT("Auto-Qualität"));
			if (!Row.IsValid())
			{
				FailStage(TEXT("autoquality_row_missing"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			Scroll->ScrollDescendantIntoView(Row, false, EDescendantScrollDestination::Center);
			Proof.At = Now + 0.65;
			Proof.Stage = 7;
			return;
		}
		case 7:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_autoquality.png")), TEXT("options_autoquality"));
			LogReleaseButton(TEXT("options_autoquality_row"), FindReleaseSettingRow(Root, TEXT("Auto-Qualität")));
			LogReleaseTextBlock(TEXT("options_autoquality_help"), FindReleaseTextBlock(Root, TEXT("Auto-Qualität hält ein Ziel von 60 FPS")));
			Proof.At = Now + 0.6;
			Proof.Stage = 8;
			return;
		case 8:
		{
			if (WaitShot())
			{
				return;
			}
			const TSharedPtr<STextBlock> Label = FindReleaseTextBlock(Root, TEXT("Touch-Hand"));
			if (!Label.IsValid())
			{
				Proof.bTouch = false;
				Proof.Stage = 13;
				return;
			}
			Proof.bTouch = true;
			Scroll->ScrollDescendantIntoView(StaticCastSharedPtr<SWidget>(Label).ToSharedRef(),
				false, EDescendantScrollDestination::Center);
			Proof.At = Now + 0.65;
			Proof.Stage = 9;
			return;
		}
		case 9:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_touch.png")), TEXT("options_touch"));
			LogReleaseButton(TEXT("options_touch_hand"), FindTouchHandButton());
			LogReleaseTextBlock(TEXT("options_touch_label"), FindReleaseTextBlock(Root, TEXT("Touch-Hand")));
			LogReleaseTextBlock(TEXT("options_touch_help"), FindReleaseTextBlock(Root, TEXT("TOUCH-LAYOUT")));
			Proof.TouchHandBefore = ReleaseButtonText(FindTouchHandButton()).Contains(TEXT("Links")) ? 1 : 0;
			Proof.At = Now + 0.6;
			Proof.Stage = 10;
			return;
		case 10:
			if (WaitShot())
			{
				return;
			}
			{
				const TSharedPtr<SButton> Row = FindTouchHandButton();
				if (!Row.IsValid() || !ClickReleaseButton(Row, TEXT("options_touch_hand")))
				{
					FailStage(TEXT("touch_hand_click_failed"));
					Proof.Stage = 90;
					Proof.QuitAt = Now + 0.8;
					return;
				}
			}
			Proof.At = Now + 0.5;
			Proof.Stage = 11;
			return;
		case 11:
			if (Now < Proof.At)
			{
				return;
			}
			{
				const TSharedPtr<SButton> Row = FindTouchHandButton();
				LogReleaseButton(TEXT("options_touch_hand_after"), Row);
				const int32 After = ReleaseButtonText(Row).Contains(TEXT("Links")) ? 1 : 0;
				ReleaseUiTrace(FString::Printf(TEXT("OPTIONS PROOF TOUCH HAND before=%d after=%d result=%s"),
					Proof.TouchHandBefore, After, Proof.TouchHandBefore != After ? TEXT("PASS") : TEXT("FAIL")));
				if (Proof.TouchHandBefore == After)
				{
					FailStage(TEXT("touch_hand_toggle_no_change"));
				}
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_touch_left.png")), TEXT("options_touch_left"));
			Proof.At = Now + 0.6;
			Proof.Stage = 12;
			return;
		case 12:
		{
			if (WaitShot())
			{
				return;
			}
			const TSharedPtr<STextBlock> ProfileLabel = FindReleaseTextBlock(Root, TEXT("Touch-Profil"));
			if (!ProfileLabel.IsValid())
			{
				FailStage(TEXT("touch_profile_label_missing"));
				Proof.Stage = 13;
				return;
			}
			Scroll->ScrollDescendantIntoView(StaticCastSharedPtr<SWidget>(ProfileLabel).ToSharedRef(),
				false, EDescendantScrollDestination::Center);
			Proof.At = Now + 0.65;
			Proof.Stage = 24;
			return;
		}
		case 24:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_touch_rows.png")), TEXT("options_touch_rows"));
			LogReleaseTextBlock(TEXT("options_touch_profile_label"), FindReleaseTextBlock(Root, TEXT("Touch-Profil")));
			LogReleaseTextBlock(TEXT("options_touch_vibration_label"), FindReleaseTextBlock(Root, TEXT("Vibration")));
			LogReleaseTextBlock(TEXT("options_touch_dpad_label"), FindReleaseTextBlock(Root, TEXT("Steuerkreuz verschieben")));
			LogReleaseTextBlock(TEXT("options_touch_keys_label"), FindReleaseTextBlock(Root, TEXT("Tastenfeld verschieben")));
			Proof.At = Now + 0.6;
			Proof.Stage = 25;
			return;
		case 25:
			if (WaitShot())
			{
				return;
			}
			Proof.Stage = 13;
			return;
		case 13:
		{
			const TSharedPtr<STextBlock> Header = FindReleaseTextBlock(Root, TEXT("BEDROHUNGSSTUFE"));
			if (!Header.IsValid())
			{
				FailStage(TEXT("threat_header_missing"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			Scroll->ScrollDescendantIntoView(StaticCastSharedPtr<SWidget>(Header).ToSharedRef(),
				false, EDescendantScrollDestination::Center);
			Proof.At = Now + 0.65;
			Proof.Stage = 15;
			return;
		}
		case 15:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_threat.png")), TEXT("options_threat"));
			LogReleaseTextBlock(TEXT("options_threat_header"), FindReleaseTextBlock(Root, TEXT("BEDROHUNGSSTUFE")));
			LogReleaseButton(TEXT("options_threat_button"), FindReleaseSettingRow(Root, TEXT("Bedrohungsstufe wechseln")));
			LogReleaseTextBlock(TEXT("options_threat_status"), FindReleaseTextBlock(Root, TEXT("Gewählt:")));
			Proof.At = Now + 0.6;
			Proof.Stage = 17;
			return;
		case 17:
		{
			if (WaitShot())
			{
				return;
			}
			const TSharedPtr<STextBlock> Header = FindReleaseTextBlock(Root, TEXT("SPIELSTAND"));
			if (!Header.IsValid())
			{
				FailStage(TEXT("profile_header_missing"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			Scroll->ScrollDescendantIntoView(StaticCastSharedPtr<SWidget>(Header).ToSharedRef(),
				false, EDescendantScrollDestination::Center);
			Proof.At = Now + 0.65;
			Proof.Stage = 19;
			return;
		}
		case 19:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_profile.png")), TEXT("options_profile"));
			LogReleaseTextBlock(TEXT("options_profile_header"), FindReleaseTextBlock(Root, TEXT("SPIELSTAND")));
			LogReleaseButton(TEXT("options_profile_backup"), FindReleaseSettingRow(Root, TEXT("Sicherung jetzt erstellen")));
			LogReleaseButton(TEXT("options_profile_export"), FindReleaseSettingRow(Root, TEXT("Spielstand exportieren")));
			LogReleaseButton(TEXT("options_profile_import"), FindReleaseSettingRow(Root, TEXT("Spielstand importieren")));
			LogReleaseTextBlock(TEXT("options_profile_help"), FindReleaseTextBlock(Root, TEXT("Automatische Sicherungen entstehen")));
			Proof.At = Now + 0.6;
			Proof.Stage = 21;
			return;
		case 21:
		{
			if (WaitShot())
			{
				return;
			}
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(Root, TEXT("Diagnose exportieren"));
			if (!Row.IsValid())
			{
				FailStage(TEXT("diagnostics_row_missing"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			Scroll->ScrollDescendantIntoView(StaticCastSharedPtr<SWidget>(Row).ToSharedRef(),
				false, EDescendantScrollDestination::Center);
			Proof.At = Now + 0.65;
			Proof.Stage = 22;
			return;
		}
		case 22:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_diagnose.png")), TEXT("options_diagnose"));
			LogReleaseButton(TEXT("options_diagnostics_export"), FindReleaseSettingRow(Root, TEXT("Diagnose exportieren")));
			LogReleaseTextBlock(TEXT("options_diagnostics_help"), FindReleaseTextBlock(Root, TEXT("Erstellt eine Textdatei")));
			Proof.At = Now + 0.6;
			Proof.Stage = 23;
			return;
		case 23:
		{
			if (WaitShot())
			{
				return;
			}
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(Root, TEXT("Diagnose exportieren"));
			if (!Row.IsValid() || !ClickReleaseButton(Row, TEXT("options_diagnostics_export")))
			{
				FailStage(TEXT("diagnostics_export_click_failed"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			Proof.At = Now + 1.0;
			Proof.Stage = 26;
			return;
		}
		case 26:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<STextBlock> Feedback = FindReleaseTextBlock(Root, TEXT("Diagnose gespeichert"));
			LogReleaseTextBlock(TEXT("options_diagnostics_feedback"), Feedback);
			if (!Feedback.IsValid())
			{
				LogReleaseTextBlock(TEXT("options_diagnostics_failure"), FindReleaseTextBlock(Root, TEXT("Diagnose-Export fehlgeschlagen")));
				FailStage(TEXT("diagnostics_export_feedback_missing"));
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_diagnose_export.png")), TEXT("options_diagnose_export"));
			Proof.At = Now + 0.5;
			Proof.Stage = 27;
			return;
		}
		case 27:
		{
			if (WaitShot())
			{
				return;
			}
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(Root, TEXT("HUD-Größe"));
			if (!Row.IsValid())
			{
				FailStage(TEXT("hud_size_row_missing"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			Scroll->ScrollDescendantIntoView(StaticCastSharedPtr<SWidget>(Row).ToSharedRef(),
				false, EDescendantScrollDestination::Center);
			Proof.At = Now + 0.65;
			Proof.Stage = 28;
			return;
		}
		case 28:
		{
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_hud_size.png")), TEXT("options_hud_size"));
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(Root, TEXT("HUD-Größe"));
			Proof.HudSizeBefore = ReleaseButtonText(Row);
			LogReleaseButton(TEXT("options_hud_size_before"), Row);
			Proof.At = Now + 0.3;
			Proof.Stage = 36;
			return;
		}
		case 36:
		{
			if (Now < Proof.At || (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 6.0))
			{
				return;
			}
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(Root, TEXT("HUD-Größe"));
			if (!Row.IsValid() || !ClickReleaseButton(Row, TEXT("options_hud_size")))
			{
				FailStage(TEXT("hud_size_click_failed"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			Proof.At = Now + 0.55;
			Proof.Stage = 29;
			return;
		}
		case 29:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<SWidget> NewRoot = MenuWidget;
			const TSharedPtr<SScrollBox> NewScroll = NewRoot.IsValid() ? FindReleaseScrollBox(NewRoot.ToSharedRef()) : nullptr;
			if (!NewRoot.IsValid() || !NewScroll.IsValid())
			{
				return;
			}
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(NewRoot, TEXT("HUD-Größe"));
			const FString After = ReleaseButtonText(Row);
			LogReleaseButton(TEXT("options_hud_size_after"), Row);
			ReleaseUiTrace(FString::Printf(TEXT("OPTIONS PROOF HUD SIZE before=\"%s\" after=\"%s\" scale=%d"),
				*Proof.HudSizeBefore, *After, WS2InterfaceStyle::InterfaceScalePercent()));
			if (After.IsEmpty() || After.Equals(Proof.HudSizeBefore) || WS2InterfaceStyle::InterfaceScalePercent() == 100)
			{
				FailStage(TEXT("hud_size_toggle_no_change"));
			}
			const TSharedPtr<SButton> TipsRow = FindReleaseSettingRow(NewRoot, TEXT("EINSTEIGER-TIPPS"));
			if (!TipsRow.IsValid())
			{
				FailStage(TEXT("onboarding_option_row_missing"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			NewScroll->ScrollDescendantIntoView(StaticCastSharedPtr<SWidget>(TipsRow).ToSharedRef(),
				false, EDescendantScrollDestination::Center);
			Proof.At = Now + 0.65;
			Proof.Stage = 30;
			return;
		}
		case 30:
		{
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("options_tips.png")), TEXT("options_tips"));
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(Root, TEXT("EINSTEIGER-TIPPS"));
			Proof.TipsBefore = ReleaseButtonText(Row);
			LogReleaseButton(TEXT("options_tips_before"), Row);
			Proof.At = Now + 0.3;
			Proof.Stage = 37;
			return;
		}
		case 37:
		{
			if (Now < Proof.At || (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 6.0))
			{
				return;
			}
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(Root, TEXT("EINSTEIGER-TIPPS"));
			if (!Row.IsValid() || !ClickReleaseButton(Row, TEXT("options_tips_off")))
			{
				FailStage(TEXT("onboarding_option_click_failed"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			Proof.At = Now + 0.55;
			Proof.Stage = 31;
			return;
		}
		case 31:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<SWidget> NewRoot = MenuWidget;
			const TSharedPtr<SButton> Row = NewRoot.IsValid() ? FindReleaseSettingRow(NewRoot, TEXT("EINSTEIGER-TIPPS")) : nullptr;
			const FString After = ReleaseButtonText(Row);
			LogReleaseButton(TEXT("options_tips_off"), Row);
			ReleaseUiTrace(FString::Printf(TEXT("OPTIONS PROOF TIPS before=\"%s\" after=\"%s\" hidden=%d"),
				*Proof.TipsBefore, *After, WS2InterfaceStyle::OnboardingHidden() ? 1 : 0));
			if (!WS2InterfaceStyle::OnboardingHidden() || !After.Contains(TEXT("AUS")))
			{
				FailStage(TEXT("onboarding_option_off_failed"));
			}
			Proof.At = Now + 0.35;
			Proof.Stage = 32;
			return;
		}
		case 32:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<SWidget> NewRoot = MenuWidget;
			const TSharedPtr<SScrollBox> NewScroll = NewRoot.IsValid() ? FindReleaseScrollBox(NewRoot.ToSharedRef()) : nullptr;
			const TSharedPtr<SButton> Row = NewRoot.IsValid() ? FindReleaseSettingRow(NewRoot, TEXT("EINSTEIGER-TIPPS")) : nullptr;
			if (!NewScroll.IsValid() || !Row.IsValid())
			{
				FailStage(TEXT("onboarding_option_reenable_row_missing"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			NewScroll->ScrollDescendantIntoView(StaticCastSharedPtr<SWidget>(Row).ToSharedRef(),
				false, EDescendantScrollDestination::Center);
			Proof.At = Now + 0.65;
			Proof.Stage = 34;
			return;
		}
		case 34:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<SWidget> NewRoot = MenuWidget;
			const TSharedPtr<SButton> Row = NewRoot.IsValid() ? FindReleaseSettingRow(NewRoot, TEXT("EINSTEIGER-TIPPS")) : nullptr;
			if (!Row.IsValid() || !ClickReleaseButton(Row, TEXT("options_tips_on")))
			{
				FailStage(TEXT("onboarding_option_reenable_click_failed"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			Proof.At = Now + 0.55;
			Proof.Stage = 35;
			return;
		}
		case 35:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<SWidget> NewRoot = MenuWidget;
			const TSharedPtr<SButton> Row = NewRoot.IsValid() ? FindReleaseSettingRow(NewRoot, TEXT("EINSTEIGER-TIPPS")) : nullptr;
			const FString After = ReleaseButtonText(Row);
			LogReleaseButton(TEXT("options_tips_on"), Row);
			if (WS2InterfaceStyle::OnboardingHidden() || !After.Contains(TEXT("AN")))
			{
				FailStage(TEXT("onboarding_option_on_failed"));
			}
			ReleaseUiTrace(FString::Printf(TEXT("OPTIONS PROOF DONE mode=%s fails=%d"),
				Proof.bTouch ? TEXT("touch") : TEXT("desktop"), Proof.Fails));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.8;
			return;
		}
		default:
			return;
		}
	}

	if (Mode == TEXT("dailyshare"))
	{
		struct FDailyShareProof
		{
			int32 Stage = 0;
			double At = 0.0;
			double QuitAt = 0.0;
			int32 Fails = 0;
			FString OwnCode;
			FString FriendCode;
			FString CopyFeedback;
			FString ValidText;
			FString InvalidText;
			FString ClipboardText;
		};
		static FDailyShareProof Proof;
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 90 && Proof.QuitAt > 0.0 && Now >= Proof.QuitAt && !FScreenshotRequest::IsScreenshotRequested())
			{
				Proof.Stage = 91;
				ReleaseUiTrace(FString::Printf(TEXT("DAILY SHARE PROOF QUIT fails=%d"), Proof.Fails));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		if (!IsLocalController() || !HudState.IsValid() || !HudWidget.IsValid() || !HasRunOutcome()
			|| HudState->RunMode != EWS2RunMode::Daily)
		{
			return;
		}
		const TSharedPtr<SWidget> Root = HudWidget;
		const auto FindHudText = [&Root](const FString& NeedleA, const FString& NeedleB) -> TSharedPtr<STextBlock>
		{
			if (!Root.IsValid())
			{
				return nullptr;
			}
			TArray<TSharedPtr<STextBlock>> Blocks;
			CollectReleaseTextBlocks(Root.ToSharedRef(), Blocks);
			for (const TSharedPtr<STextBlock>& Block : Blocks)
			{
				const FString Text = Block->GetText().ToString();
				if (Text.Contains(NeedleA, ESearchCase::IgnoreCase)
					&& (NeedleB.IsEmpty() || Text.Contains(NeedleB, ESearchCase::IgnoreCase)))
				{
					return Block;
				}
			}
			return nullptr;
		};
		const auto FailStage = [&](const TCHAR* Reason)
		{
			++Proof.Fails;
			ReleaseUiTrace(FString::Printf(TEXT("DAILY SHARE PROOF FAIL stage=%d reason=%s"), Proof.Stage, Reason));
		};
		const auto WaitShot = [&]() -> bool
		{
			if (Now < Proof.At)
			{
				return true;
			}
			if (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 6.0)
			{
				return true;
			}
			return false;
		};
		switch (Proof.Stage)
		{
		case 0:
			if (Proof.At == 0.0)
			{
				Proof.At = Now + 0.6;
				return;
			}
			if (Now < Proof.At)
			{
				return;
			}
			Proof.Stage = 1;
			return;
		case 1:
		{
			const TSharedPtr<STextBlock> Summary = FindHudText(TEXT("Heute:"), TEXT("Bestwert:"));
			LogReleaseTextBlock(TEXT("dailyshare_heute_bestwert"), Summary);
			if (!Summary.IsValid())
			{
				FailStage(TEXT("heute_bestwert_line_missing"));
			}
			const WS2DailyShare::FCard Own = WS2DailyShare::MakeCard(HudState->DailyDateKey, HudState->RunSeed,
				HudState->Wave, HudState->Kills, HudState->Level, HudState->Materials);
			const FString ExpectedCode = WS2DailyShare::Format(Own);
			const TSharedPtr<STextBlock> CodeBlock = FindHudText(WS2DailyShare::FormatTag(), TEXT("score="));
			LogReleaseTextBlock(TEXT("dailyshare_code"), CodeBlock);
			if (!CodeBlock.IsValid())
			{
				FailStage(TEXT("share_code_missing"));
			}
			else
			{
				Proof.OwnCode = CodeBlock->GetText().ToString().TrimStartAndEnd();
				if (!Proof.OwnCode.Equals(ExpectedCode, ESearchCase::CaseSensitive))
				{
					FailStage(TEXT("share_code_mismatch"));
				}
			}
			const TSharedPtr<SButton> CopyButton = FindReleaseButton(Root, TEXT("Tageskarte kopieren"));
			if (!CopyButton.IsValid() || !ClickReleaseButton(CopyButton, TEXT("dailyshare_copy")))
			{
				FailStage(TEXT("copy_button_click_failed"));
			}
			Proof.At = Now + 0.45;
			Proof.Stage = 2;
			return;
		}
		case 2:
		{
			if (Now < Proof.At)
			{
				return;
			}
			FString Clip;
			FPlatformApplicationMisc::ClipboardPaste(Clip);
			Clip.TrimStartAndEndInline();
			Proof.ClipboardText = Clip;
			const bool bClipboardMatch = Clip.Equals(Proof.OwnCode, ESearchCase::CaseSensitive);
			const TSharedPtr<STextBlock> Feedback = FindHudText(TEXT("Tageskarte kopiert"), TEXT(""));
			if (Feedback.IsValid())
			{
				Proof.CopyFeedback = Feedback->GetText().ToString();
			}
			ReleaseUiTrace(FString::Printf(TEXT("DAILY SHARE PROOF COPY clipboardMatch=%d feedback=\"%s\" clipboard=\"%s\""),
				bClipboardMatch ? 1 : 0, *Proof.CopyFeedback, *Proof.ClipboardText));
			if (!bClipboardMatch)
			{
				FailStage(TEXT("clipboard_does_not_match_share_code"));
			}
			if (!Feedback.IsValid())
			{
				FailStage(TEXT("copy_feedback_missing"));
			}
			WS2DailyShare::FCard Friend;
			Friend.DateKey = HudState->DailyDateKey;
			Friend.Seed = HudState->RunSeed;
			Friend.Wave = FMath::Clamp(HudState->Wave + 2, 1, WS2DailyShare::MaxWave);
			Friend.Kills = FMath::Max(1, HudState->Kills + 42);
			Friend.Level = FMath::Clamp(HudState->Level + 1, 1, WS2DailyShare::MaxLevel);
			Friend.Materials = FMath::Max(0, HudState->Materials + 12);
			Friend.Score = WS2RunModes::DailyScore(Friend.Wave, Friend.Kills);
			Proof.FriendCode = WS2DailyShare::Format(Friend);
			const TSharedPtr<SEditableTextBox> Box = FindReleaseEditableTextBox(Root);
			if (!Box.IsValid())
			{
				FailStage(TEXT("friend_code_input_missing"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.5;
				return;
			}
			Box->SetText(FText::FromString(Proof.FriendCode));
			const TSharedPtr<STextBlock> InputText = FindHudText(Proof.FriendCode, TEXT(""));
			ReleaseUiTrace(FString::Printf(TEXT("DAILY SHARE PROOF INPUT friendCode=\"%s\" inputVisible=%d"),
				*Proof.FriendCode, InputText.IsValid() ? 1 : 0));
			Proof.At = Now + 0.35;
			Proof.Stage = 3;
			return;
		}
		case 3:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<SButton> CompareButton = FindReleaseButton(Root, TEXT("Vergleichen"));
			if (!CompareButton.IsValid() || !ClickReleaseButton(CompareButton, TEXT("dailyshare_compare")))
			{
				FailStage(TEXT("compare_button_click_failed"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.5;
				return;
			}
			Proof.At = Now + 0.45;
			Proof.Stage = 4;
			return;
		}
		case 4:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<STextBlock> Feedback = FindHudText(TEXT("Vergleich"), TEXT("Freund führt"));
			if (Feedback.IsValid())
			{
				Proof.ValidText = Feedback->GetText().ToString();
			}
			LogReleaseTextBlock(TEXT("dailyshare_valid_compare"), Feedback);
			if (!Feedback.IsValid())
			{
				FailStage(TEXT("valid_compare_feedback_missing"));
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("dailyshare_valid.png")), TEXT("dailyshare_valid"));
			Proof.At = Now + 0.8;
			Proof.Stage = 5;
			return;
		}
		case 5:
		{
			if (WaitShot())
			{
				return;
			}
			const TSharedPtr<SEditableTextBox> Box = FindReleaseEditableTextBox(Root);
			if (!Box.IsValid())
			{
				FailStage(TEXT("friend_code_input_missing_second"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.5;
				return;
			}
			Box->SetText(FText::FromString(TEXT("WS2-DAILY-1|date=2026-12-18|kaputt")));
			Proof.At = Now + 0.3;
			Proof.Stage = 6;
			return;
		}
		case 6:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<SButton> CompareButton = FindReleaseButton(Root, TEXT("Vergleichen"));
			if (!CompareButton.IsValid() || !ClickReleaseButton(CompareButton, TEXT("dailyshare_compare_invalid")))
			{
				FailStage(TEXT("compare_invalid_click_failed"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.5;
				return;
			}
			Proof.At = Now + 0.45;
			Proof.Stage = 7;
			return;
		}
		case 7:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<STextBlock> Feedback = FindHudText(TEXT("Ungültiger Code"), TEXT(""));
			if (Feedback.IsValid())
			{
				Proof.InvalidText = Feedback->GetText().ToString();
			}
			LogReleaseTextBlock(TEXT("dailyshare_invalid_compare"), Feedback);
			if (!Feedback.IsValid())
			{
				FailStage(TEXT("invalid_code_feedback_missing"));
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("dailyshare_invalid.png")), TEXT("dailyshare_invalid"));
			Proof.At = Now + 0.8;
			Proof.Stage = 8;
			return;
		}
		case 8:
		{
			if (WaitShot())
			{
				return;
			}
			const bool bPass = Proof.Fails == 0;
			ReleaseUiTrace(FString::Printf(
				TEXT("DAILY SHARE PROOF RESULT result=%s fails=%d ownDate=%s ownScore=%d ownCode=\"%s\" friendCode=\"%s\" copyFeedback=\"%s\" validText=\"%s\" invalidText=\"%s\""),
				bPass ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails, *HudState->DailyDateKey,
				WS2RunModes::DailyScore(HudState->Wave, HudState->Kills), *Proof.OwnCode, *Proof.FriendCode,
				*Proof.CopyFeedback, *Proof.ValidText.ReplaceCharWithEscapedChar(), *Proof.InvalidText.ReplaceCharWithEscapedChar()));
			ReleaseUiTrace(FString::Printf(TEXT("DAILY SHARE PROOF DONE result=%s fails=%d"),
				bPass ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.6;
			return;
		}
		default:
			return;
		}
	}

	if (Mode == TEXT("onboarding"))
	{
		struct FOnboardingProof
		{
			int32 Stage = 0;
			double At = 0.0;
			double QuitAt = 0.0;
			double FirstSeen = 0.0;
			int32 Fails = 0;
			FString HintText;
		};
		static FOnboardingProof Proof;
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 90 && Proof.QuitAt > 0.0 && Now >= Proof.QuitAt && !FScreenshotRequest::IsScreenshotRequested())
			{
				Proof.Stage = 91;
				ReleaseUiTrace(FString::Printf(TEXT("ONBOARDING PROOF QUIT fails=%d"), Proof.Fails));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		if (!IsLocalController() || !HudState.IsValid() || !HudWidget.IsValid() || HudState->bShopOpen || HasRunOutcome())
		{
			return;
		}
		const TSharedPtr<SWidget> Root = HudWidget;
		switch (Proof.Stage)
		{
		case 0:
		{
			if (Proof.FirstSeen == 0.0)
			{
				Proof.FirstSeen = Now;
			}
			if (FParse::Param(FCommandLine::Get(), TEXT("ws2mobilehudproof")))
			{
				// Touch layout hides the dismissible onboarding card so wave 1 stays clear.
				if (Now - Proof.FirstSeen < 0.8)
				{
					return;
				}
				const bool bHintGone = !FindReleaseTextBlock(Root, TEXT("ERSTE SCHRITTE")).IsValid();
				const bool bCloseGone = !FindReleaseButton(Root, TEXT("Tipp ausblenden")).IsValid();
				const bool bPass = bHintGone && bCloseGone;
				if (!bPass) { ++Proof.Fails; }
				ReleaseUiTrace(FString::Printf(TEXT("ONBOARDING PROOF RESULT result=%s fails=%d mobile=1 hint=0 hidden=%d hintGone=%d closeGone=%d text=\"\""),
					bPass ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails, WS2InterfaceStyle::OnboardingHidden() ? 1 : 0,
					bHintGone ? 1 : 0, bCloseGone ? 1 : 0));
				RequestReleaseShot(ReleaseShotPath(TEXT("onboarding_after.png")), TEXT("onboarding_after"));
				Proof.At = Now + 0.8;
				Proof.Stage = 4;
				return;
			}
			const TSharedPtr<STextBlock> Hint = FindReleaseTextBlock(Root, TEXT("ERSTE SCHRITTE"));
			const TSharedPtr<SButton> Close = FindReleaseButton(Root, TEXT("Tipp ausblenden"));
			if (!Hint.IsValid() || !Close.IsValid())
			{
				if (Now - Proof.FirstSeen > 6.0)
				{
					++Proof.Fails;
					ReleaseUiTrace(TEXT("ONBOARDING PROOF FAIL reason=onboarding_or_close_button_missing"));
					Proof.Stage = 90;
					Proof.QuitAt = Now + 0.5;
				}
				return;
			}
			Proof.HintText = Hint->GetText().ToString();
			LogReleaseTextBlock(TEXT("onboarding_hint"), Hint);
			LogReleaseButton(TEXT("onboarding_close"), Close);
			RequestReleaseShot(ReleaseShotPath(TEXT("onboarding_before.png")), TEXT("onboarding_before"));
			Proof.At = Now + 0.8;
			Proof.Stage = 1;
			return;
		}
		case 1:
		{
			if (Now < Proof.At)
			{
				return;
			}
			if (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 5.0)
			{
				return;
			}
			const TSharedPtr<SButton> Close = FindReleaseButton(Root, TEXT("Tipp ausblenden"));
			if (!Close.IsValid() || !ClickReleaseButton(Close, TEXT("onboarding_close")))
			{
				++Proof.Fails;
				ReleaseUiTrace(TEXT("ONBOARDING PROOF FAIL reason=close_click_failed"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.5;
				return;
			}
			Proof.At = Now + 0.45;
			Proof.Stage = 2;
			return;
		}
		case 2:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const bool bTipsHidden = WS2InterfaceStyle::OnboardingHidden();
			const bool bHintGone = !FindReleaseTextBlock(Root, TEXT("ERSTE SCHRITTE")).IsValid();
			const bool bCloseGone = !FindReleaseButton(Root, TEXT("Tipp ausblenden")).IsValid();
			const bool bPass = bTipsHidden && bHintGone && bCloseGone;
			if (!bPass) { ++Proof.Fails; }
			ReleaseUiTrace(FString::Printf(TEXT("ONBOARDING PROOF RESULT result=%s fails=%d hint=%d hidden=%d hintGone=%d closeGone=%d text=\"%s\""),
				bPass ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails, Proof.HintText.IsEmpty() ? 0 : 1, bTipsHidden ? 1 : 0,
				bHintGone ? 1 : 0, bCloseGone ? 1 : 0, *Proof.HintText.ReplaceCharWithEscapedChar()));
			RequestReleaseShot(ReleaseShotPath(TEXT("onboarding_after.png")), TEXT("onboarding_after"));
			Proof.At = Now + 0.8;
			Proof.Stage = 3;
			return;
		}
		case 3:
		{
			if (Now < Proof.At)
			{
				return;
			}
			if (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 5.0)
			{
				return;
			}
			ReleaseUiTrace(FString::Printf(TEXT("ONBOARDING PROOF DONE result=%s fails=%d"),
				Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.5;
			return;
		}
		case 4:
		{
			if (Now < Proof.At)
			{
				return;
			}
			if (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 5.0)
			{
				return;
			}
			ReleaseUiTrace(FString::Printf(TEXT("ONBOARDING PROOF DONE result=%s fails=%d mobile=1"),
				Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.5;
			return;
		}
		default:
			return;
		}
	}

	if (Mode == TEXT("onboardingauto"))
	{
		// Live proof: the full-profile tip folds away by itself after the active-play
		// deadline, stays reachable through "Tipp anzeigen" and hides again on click.
		struct FOnboardingAutoProof
		{
			int32 Stage = 0;
			double At = 0.0;
			double QuitAt = 0.0;
			double FirstSeen = 0.0;
			int32 Fails = 0;
			FString HintText;
		};
		static FOnboardingAutoProof Proof;
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 90 && Proof.QuitAt > 0.0 && Now >= Proof.QuitAt && !FScreenshotRequest::IsScreenshotRequested())
			{
				Proof.Stage = 91;
				ReleaseUiTrace(FString::Printf(TEXT("ONBOARDING AUTO PROOF QUIT fails=%d"), Proof.Fails));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		if (!IsLocalController() || !HudState.IsValid() || !HudWidget.IsValid() || HudState->bShopOpen || HasRunOutcome())
		{
			return;
		}
		const TSharedPtr<SWidget> Root = HudWidget;
		switch (Proof.Stage)
		{
		case 0:
		{
			if (Proof.FirstSeen == 0.0)
			{
				Proof.FirstSeen = Now;
			}
			const TSharedPtr<STextBlock> Hint = FindReleaseTextBlock(Root, TEXT("ERSTE SCHRITTE"));
			const TSharedPtr<SButton> Close = FindReleaseButton(Root, TEXT("Tipp ausblenden"));
			if (!Hint.IsValid() || !Close.IsValid())
			{
				if (Now - Proof.FirstSeen > 6.0)
				{
					++Proof.Fails;
					ReleaseUiTrace(TEXT("ONBOARDING AUTO PROOF FAIL reason=card_missing"));
					Proof.Stage = 90;
					Proof.QuitAt = Now + 0.5;
				}
				return;
			}
			Proof.HintText = Hint->GetText().ToString();
			LogReleaseTextBlock(TEXT("onboarding_auto_hint"), Hint);
			RequestReleaseShot(ReleaseShotPath(TEXT("onboarding_auto_before.png")), TEXT("onboarding_auto_before"));
			Proof.At = Now + 0.8;
			Proof.Stage = 1;
			return;
		}
		case 1:
		{
			if (Now < Proof.At || (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 5.0))
			{
				return;
			}
			const bool bHintGone = !FindReleaseTextBlock(Root, TEXT("ERSTE SCHRITTE")).IsValid()
				&& !FindReleaseButton(Root, TEXT("Tipp ausblenden")).IsValid();
			const TSharedPtr<SButton> Recall = FindReleaseButton(Root, TEXT("Tipp anzeigen"));
			if (bHintGone && Recall.IsValid())
			{
				LogReleaseButton(TEXT("onboarding_auto_recall"), Recall);
				ReleaseUiTrace(FString::Printf(TEXT("ONBOARDING AUTO PROOF FOLDED result=PASS fails=%d hint=1 recall=1"), Proof.Fails));
				RequestReleaseShot(ReleaseShotPath(TEXT("onboarding_auto_folded.png")), TEXT("onboarding_auto_folded"));
				Proof.At = Now + 0.8;
				Proof.Stage = 2;
				return;
			}
			if (Now - Proof.FirstSeen > 24.0)
			{
				++Proof.Fails;
				ReleaseUiTrace(FString::Printf(TEXT("ONBOARDING AUTO PROOF FAIL reason=no_auto_fold hintGone=%d recall=%d"),
					bHintGone ? 1 : 0, Recall.IsValid() ? 1 : 0));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.5;
			}
			return;
		}
		case 2:
		{
			if (Now < Proof.At || (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 5.0))
			{
				return;
			}
			const TSharedPtr<SButton> Recall = FindReleaseButton(Root, TEXT("Tipp anzeigen"));
			if (!Recall.IsValid() || !ClickReleaseButton(Recall, TEXT("onboarding_recall")))
			{
				++Proof.Fails;
				ReleaseUiTrace(TEXT("ONBOARDING AUTO PROOF FAIL reason=recall_click_failed"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.5;
				return;
			}
			Proof.At = Now + 0.45;
			Proof.Stage = 3;
			return;
		}
		case 3:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<STextBlock> Hint = FindReleaseTextBlock(Root, TEXT("ERSTE SCHRITTE"));
			const TSharedPtr<SButton> Close = FindReleaseButton(Root, TEXT("Tipp ausblenden"));
			const TSharedPtr<SButton> Recall = FindReleaseButton(Root, TEXT("Tipp anzeigen"));
			const bool bPass = Hint.IsValid() && Close.IsValid() && !Recall.IsValid();
			if (!bPass)
			{
				++Proof.Fails;
				ReleaseUiTrace(FString::Printf(TEXT("ONBOARDING AUTO PROOF FAIL reason=recall_did_not_open hint=%d close=%d recall=%d"),
					Hint.IsValid() ? 1 : 0, Close.IsValid() ? 1 : 0, Recall.IsValid() ? 1 : 0));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.5;
				return;
			}
			LogReleaseTextBlock(TEXT("onboarding_auto_reopened_hint"), Hint);
			RequestReleaseShot(ReleaseShotPath(TEXT("onboarding_auto_reopened.png")), TEXT("onboarding_auto_reopened"));
			Proof.At = Now + 0.8;
			Proof.Stage = 4;
			return;
		}
		case 4:
		{
			if (Now < Proof.At || (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 5.0))
			{
				return;
			}
			const TSharedPtr<SButton> Close = FindReleaseButton(Root, TEXT("Tipp ausblenden"));
			if (!Close.IsValid() || !ClickReleaseButton(Close, TEXT("onboarding_auto_close")))
			{
				++Proof.Fails;
				ReleaseUiTrace(TEXT("ONBOARDING AUTO PROOF FAIL reason=close_click_failed"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.5;
				return;
			}
			Proof.At = Now + 0.45;
			Proof.Stage = 5;
			return;
		}
		case 5:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const bool bTipsHidden = WS2InterfaceStyle::OnboardingHidden();
			const bool bHintGone = !FindReleaseTextBlock(Root, TEXT("ERSTE SCHRITTE")).IsValid();
			const bool bCloseGone = !FindReleaseButton(Root, TEXT("Tipp ausblenden")).IsValid();
			const bool bRecallGone = !FindReleaseButton(Root, TEXT("Tipp anzeigen")).IsValid();
			const bool bPass = bTipsHidden && bHintGone && bCloseGone && bRecallGone;
			if (!bPass) { ++Proof.Fails; }
			ReleaseUiTrace(FString::Printf(TEXT("ONBOARDING AUTO PROOF DONE result=%s fails=%d hidden=%d hintGone=%d closeGone=%d recallGone=%d text=\"%s\""),
				Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails, bTipsHidden ? 1 : 0,
				bHintGone ? 1 : 0, bCloseGone ? 1 : 0, bRecallGone ? 1 : 0, *Proof.HintText.ReplaceCharWithEscapedChar()));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.5;
			return;
		}
		default:
			return;
		}
	}

	if (Mode == TEXT("spawn"))
	{
		struct FSpawnProof
		{
			int32 Stage = 0;
			double FirstSeen = 0.0;
			double At = 0.0;
			double QuitAt = 0.0;
			double ImpactAt = 0.0;
			double Lead = 0.0;
			int32 Fails = 0;
			int32 AliveBefore = 0;
			int32 Count = 0;
			FString Id;
			TArray<int32> Serials;
		};
		static FSpawnProof Proof;
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 90 && Proof.QuitAt > 0.0 && Now >= Proof.QuitAt && !FScreenshotRequest::IsScreenshotRequested())
			{
				Proof.Stage = 91;
				ReleaseUiTrace(FString::Printf(TEXT("SPAWN SYNC PROOF QUIT fails=%d"), Proof.Fails));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		AWS2GameState* NetState = World->GetGameState<AWS2GameState>();
		if (!IsLocalController() || !NetState || !NetState->bRunStarted || !HudState.IsValid() || !HudWidget.IsValid())
		{
			return;
		}
		const double ServerNow = NetState->GetServerWorldTimeSeconds();
		switch (Proof.Stage)
		{
		case 0:
		{
			if (Proof.FirstSeen == 0.0) { Proof.FirstSeen = Now; }
			if (NetState->SpawnTelegraphs.IsEmpty() || !HudState->bWaveActive || HudState->bShopOpen)
			{
				if (Now - Proof.FirstSeen > 14.0)
				{
					++Proof.Fails;
					ReleaseUiTrace(TEXT("SPAWN SYNC PROOF FAIL reason=no_telegraph_seen"));
					Proof.Stage = 90;
					Proof.QuitAt = Now + 0.5;
				}
				return;
			}
			const FWS2SpawnTelegraph& First = NetState->SpawnTelegraphs[0];
			Proof.Count = NetState->SpawnTelegraphs.Num();
			Proof.Serials.Reset();
			for (const FWS2SpawnTelegraph& Row : NetState->SpawnTelegraphs) { Proof.Serials.Add(Row.Serial); }
			Proof.ImpactAt = First.ImpactTime;
			Proof.Lead = First.ImpactTime - ServerNow;
			Proof.AliveBefore = NetState->AliveEnemies;
			Proof.Id = First.EnemyId.ToString();
			// RefreshHudState() builds the same snapshot the HUD consumes. On a
			// slow software-rendered frame the controller may not have refreshed
			// yet in the tick the director published the row.
			RefreshHudState();
			const float HudNext = HudState->NextSpawnSeconds;
			const int32 HudIncoming = HudState->IncomingSpawns;
			ReleaseUiTrace(FString::Printf(TEXT("SPAWN SYNC PROOF TELEGRAPH count=%d serial=%d id=%s lead=%.3f serverNow=%.3f impact=%.3f hudIncoming=%d hudNext=%.3f alive=%d"),
				Proof.Count, First.Serial, *Proof.Id, Proof.Lead, ServerNow, Proof.ImpactAt, HudIncoming, HudNext, Proof.AliveBefore));
			if (Proof.Lead < 0.30 || Proof.Lead > 1.30 || HudIncoming <= 0 || HudNext > Proof.Lead + 0.15)
			{
				++Proof.Fails;
				ReleaseUiTrace(FString::Printf(TEXT("SPAWN SYNC PROOF FAIL reason=lead_or_hud_mismatch lead=%.3f hudNext=%.3f hudIncoming=%d"), Proof.Lead, HudNext, HudIncoming));
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("spawn_warning.png")), TEXT("spawn_warning"));
			Proof.Stage = 1;
			return;
		}
		case 1:
		{
			const TArray<int32>& Serials = Proof.Serials;
			const auto IsStillAnnounced = [&Serials, NetState]()
			{
				return NetState->SpawnTelegraphs.ContainsByPredicate(
					[&Serials](const FWS2SpawnTelegraph& Row) { return Serials.Contains(Row.Serial); });
			};
			if (ServerNow < Proof.ImpactAt)
			{
				if (!IsStillAnnounced())
				{
					++Proof.Fails;
					ReleaseUiTrace(FString::Printf(TEXT("SPAWN SYNC PROOF FAIL reason=released_early serverNow=%.3f impact=%.3f"),
						ServerNow, Proof.ImpactAt));
					Proof.Stage = 90;
					Proof.QuitAt = Now + 0.5;
					return;
				}
				if (Now > Proof.FirstSeen + 20.0)
				{
					++Proof.Fails;
					ReleaseUiTrace(TEXT("SPAWN SYNC PROOF FAIL reason=impact_timeout"));
					Proof.Stage = 90;
					Proof.QuitAt = Now + 0.5;
				}
				return;
			}
			const bool bStillAnnounced = IsStillAnnounced();
			const double Late = ServerNow - Proof.ImpactAt;
			const int32 AliveAfter = NetState->AliveEnemies;
			// A software-rendered WARP frame can take longer than a second;
			// wait for the tick that actually releases the beat (within 1.2 s).
			if ((bStillAnnounced || AliveAfter <= Proof.AliveBefore) && Late < 1.2)
			{
				if (Now > Proof.FirstSeen + 25.0)
				{
					++Proof.Fails;
					ReleaseUiTrace(TEXT("SPAWN SYNC PROOF FAIL reason=release_timeout"));
					Proof.Stage = 90;
					Proof.QuitAt = Now + 0.5;
				}
				return;
			}
			const bool bPass = Proof.Fails == 0 && !bStillAnnounced && Late >= 0.0 && Late <= 1.2 && AliveAfter > Proof.AliveBefore;
			if (!bPass) { ++Proof.Fails; }
			ReleaseUiTrace(FString::Printf(TEXT("SPAWN SYNC PROOF RESULT result=%s fails=%d count=%d lead=%.3f late=%.3f cleared=%d aliveBefore=%d aliveAfter=%d id=%s"),
				bPass ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails, Proof.Count, Proof.Lead, Late,
				bStillAnnounced ? 0 : 1, Proof.AliveBefore, AliveAfter, *Proof.Id));
			Proof.At = Now + 0.8;
			Proof.Stage = 2;
			return;
		}
		case 2:
		{
			if (Now < Proof.At)
			{
				return;
			}
			if (FScreenshotRequest::IsScreenshotRequested() && Now < Proof.At + 5.0)
			{
				return;
			}
			ReleaseUiTrace(FString::Printf(TEXT("SPAWN SYNC PROOF DONE result=%s fails=%d"),
				Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails));
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.5;
			return;
		}
		default:
			return;
		}
	}

	if (Mode == TEXT("title"))
	{
		struct FTitleProof
		{
			int32 Stage = 0;
			double At = 0.0;
			double QuitAt = 0.0;
			int32 Fails = 0;
			int32 CameraBefore = 0;
		};
		static FTitleProof Proof;
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 90 && Proof.QuitAt > 0.0 && Now >= Proof.QuitAt && !FScreenshotRequest::IsScreenshotRequested())
			{
				Proof.Stage = 91;
				ReleaseUiTrace(TEXT("TITLE PROOF QUIT"));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		const TSharedPtr<SWidget> Root = MenuWidget;
		if (!bMenuVisible || !Root.IsValid())
		{
			return;
		}
		const auto FailStage = [&](const TCHAR* Reason)
		{
			++Proof.Fails;
			ReleaseUiTrace(FString::Printf(TEXT("TITLE PROOF FAIL stage=%d reason=%s"), Proof.Stage, Reason));
		};
		switch (Proof.Stage)
		{
		case 0:
		{
			// The studio splash comes up before the title menu. Wait until it
			// is gone, otherwise shots and clicks hit the splash instead.
			const bool bSplash = FindReleaseTextBlock(Root, TEXT("ÜBERSPRINGEN")).IsValid()
				|| FindReleaseTextBlock(Root, TEXT("PRÄSENTIERT")).IsValid();
			const bool bReady = FindReleaseButton(Root, TEXT("Schließen")).IsValid()
				|| FindReleaseButton(Root, TEXT("Optionen")).IsValid()
				|| FindReleaseButton(Root, TEXT("Spiel starten")).IsValid();
			if (bSplash || !bReady)
			{
				Proof.At = 0.0;
				return;
			}
			if (Proof.At == 0.0)
			{
				ReleaseUiTrace(TEXT("TITLE PROOF MENU READY"));
				Proof.At = Now + 0.5;
				return;
			}
			if (Now < Proof.At)
			{
				return;
			}
			Proof.Stage = 1;
			Proof.At = Now + 0.25;
			return;
		}
		case 1:
			if (Now < Proof.At)
			{
				return;
			}
			// Shots are taken in their own stage: a click in the same tick would
			// already change the screen before the frame is captured.
			RequestReleaseShot(ReleaseShotPath(TEXT("title_whatsnew.png")), TEXT("title_whatsnew"));
			LogReleaseButton(TEXT("title_whatsnew_ok"), FindReleaseButton(Root, TEXT("Schließen")));
			Proof.At = Now + 0.55;
			Proof.Stage = 12;
			return;
		case 12:
			if (Now < Proof.At && FScreenshotRequest::IsScreenshotRequested())
			{
				return;
			}
			{
				const TSharedPtr<SButton> Ok = FindReleaseButton(Root, TEXT("Schließen"));
				if (Ok.IsValid())
				{
					ClickReleaseButton(Ok, TEXT("title_whatsnew_ok"));
				}
				else
				{
					ReleaseUiTrace(TEXT("TITLE PROOF whatsnew found=0"));
				}
			}
			Proof.At = Now + 0.85;
			Proof.Stage = 2;
			return;
		case 2:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("title_main.png")), TEXT("title_main"));
			{
				const TSharedPtr<SButton> Check = FindReleaseButton(Root, TEXT("Nach Update suchen"));
				LogReleaseButton(TEXT("title_check_updates"), Check);
				if (!Check.IsValid())
				{
					FailStage(TEXT("check_updates_missing"));
				}
			}
			Proof.At = Now + 0.55;
			Proof.Stage = 13;
			return;
		case 13:
			if (Now < Proof.At)
			{
				return;
			}
			{
				const TSharedPtr<SButton> Check = FindReleaseButton(Root, TEXT("Nach Update suchen"));
				if (!Check.IsValid())
				{
					FailStage(TEXT("check_updates_missing_click"));
				}
				else
				{
					ClickReleaseButton(Check, TEXT("title_check_updates"));
				}
			}
			Proof.At = Now + 0.8;
			Proof.Stage = 4;
			return;
		case 4:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("title_update_search.png")), TEXT("title_update_search"));
			CollectStatusTexts(Root, TEXT("title_update_search"));
			Proof.At = Now + 2.6;
			Proof.Stage = 5;
			return;
		case 5:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("title_update_result.png")), TEXT("title_update_result"));
			CollectStatusTexts(Root, TEXT("title_update_result"));
			Proof.At = Now + 0.55;
			Proof.Stage = 14;
			return;
		case 14:
			if (Now < Proof.At)
			{
				return;
			}
			{
				const TSharedPtr<SButton> Options = FindReleaseButton(Root, TEXT("Optionen"));
				if (!Options.IsValid())
				{
					FailStage(TEXT("options_missing"));
				}
				else
				{
					ClickReleaseButton(Options, TEXT("title_options"));
				}
			}
			Proof.At = Now + 0.85;
			Proof.Stage = 6;
			return;
		case 6:
			if (Now < Proof.At)
			{
				return;
			}
			if (!MenuWidget.IsValid())
			{
				FailStage(TEXT("options_page_missing"));
				Proof.Stage = 90;
				Proof.QuitAt = Now + 0.8;
				return;
			}
			if (TSharedPtr<SScrollBox> Scroll = FindReleaseScrollBox(MenuWidget.ToSharedRef()))
			{
				// Bring the camera row itself into view so the screenshot shows it.
				const TSharedPtr<SButton> CameraRow = FindReleaseSettingRow(MenuWidget, TEXT("ISO-ZOOM"));
				if (CameraRow.IsValid())
				{
					Scroll->ScrollDescendantIntoView(CameraRow, false, EDescendantScrollDestination::Center);
				}
				else
				{
					Scroll->ScrollToEnd();
				}
			}
			else
			{
				FailStage(TEXT("options_scroll_missing"));
			}
			Proof.At = Now + 0.65;
			Proof.Stage = 7;
			return;
		case 7:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("title_options_bottom.png")), TEXT("title_options_bottom"));
			{
				const TSharedPtr<SButton> Row = FindReleaseSettingRow(MenuWidget, TEXT("ISO-ZOOM"));
				LogReleaseButton(TEXT("title_options_camera"), Row);
				Proof.CameraBefore = WS2Settings::ThirdPersonCamera() ? 1 : 0;
				if (!Row.IsValid())
				{
					FailStage(TEXT("camera_row_missing"));
				}
			}
			Proof.At = Now + 0.55;
			Proof.Stage = 15;
			return;
		case 15:
			if (Now < Proof.At)
			{
				return;
			}
			{
				const TSharedPtr<SButton> Row = FindReleaseSettingRow(MenuWidget, TEXT("ISO-ZOOM"));
				if (Row.IsValid())
				{
					ClickReleaseButton(Row, TEXT("title_options_camera"));
				}
			}
			Proof.At = Now + 0.65;
			Proof.Stage = 16;
			return;
		case 16:
			if (Now < Proof.At)
			{
				return;
			}
			{
				const int32 After = WS2Settings::ThirdPersonCamera() ? 1 : 0;
				LogReleaseButton(TEXT("title_options_camera_after"), FindReleaseSettingRow(MenuWidget, TEXT("ISO-ZOOM")));
				ReleaseUiTrace(FString::Printf(TEXT("TITLE PROOF OPTIONS TOGGLE before=%d after=%d result=%s"),
					Proof.CameraBefore, After, Proof.CameraBefore != After ? TEXT("PASS") : TEXT("FAIL")));
				if (Proof.CameraBefore == After)
				{
					FailStage(TEXT("camera_toggle_no_change"));
				}
			}
			Proof.At = Now + 0.5;
			Proof.Stage = 17;
			return;
		case 17:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("title_options_camera_on.png")), TEXT("title_options_camera_on"));
			Proof.At = Now + 0.55;
			Proof.Stage = 18;
			return;
		case 18:
			if (Now < Proof.At)
			{
				return;
			}
			{
				const TSharedPtr<SButton> Back = FindReleaseButton(MenuWidget, TEXT("Zurück"));
				if (Back.IsValid())
				{
					ClickReleaseButton(Back, TEXT("title_options_back"));
				}
				else
				{
					FailStage(TEXT("options_back_missing"));
				}
			}
			Proof.At = Now + 0.85;
			Proof.Stage = 9;
			return;
		case 9:
			if (Now < Proof.At)
			{
				return;
			}
			{
				const TSharedPtr<SButton> Controls = FindReleaseButton(Root, TEXT("Steuerung"));
				if (!Controls.IsValid())
				{
					FailStage(TEXT("controls_missing"));
					Proof.Stage = 90;
					Proof.QuitAt = Now + 0.8;
				}
				else
				{
					ClickReleaseButton(Controls, TEXT("title_controls"));
					Proof.At = Now + 0.8;
					Proof.Stage = 10;
				}
			}
			return;
		case 10:
			if (Now < Proof.At)
			{
				return;
			}
			if (TSharedPtr<SScrollBox> Scroll = FindReleaseScrollBox(MenuWidget.ToSharedRef()))
			{
				Scroll->ScrollToEnd();
			}
			else
			{
				FailStage(TEXT("controls_scroll_missing"));
			}
			Proof.At = Now + 0.65;
			Proof.Stage = 11;
			return;
		case 11:
			if (Now < Proof.At)
			{
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("title_controls_bottom.png")), TEXT("title_controls_bottom"));
			LogReleaseTextBlock(TEXT("controls_camera_binding"), FindReleaseTextBlock(MenuWidget, TEXT("Kamera umschalten")));
			Proof.At = Now + 0.55;
			Proof.Stage = 19;
			return;
		case 19:
			if (Now < Proof.At)
			{
				return;
			}
			{
				const TSharedPtr<SButton> Back = FindReleaseButton(MenuWidget, TEXT("Zurück"));
				if (Back.IsValid())
				{
					ClickReleaseButton(Back, TEXT("title_controls_back"));
				}
			}
			Proof.At = Now + 0.6;
			Proof.Stage = 90;
			Proof.QuitAt = Now + 0.7;
			ReleaseUiTrace(FString::Printf(TEXT("TITLE PROOF DONE fails=%d"), Proof.Fails));
			return;
		default:
			return;
		}
	}

	if (Mode == TEXT("whatsnew"))
	{
		struct FWhatsNewProof
		{
			int32 Stage = 0;
			double At = 0.0;
			double StartedAt = 0.0;
			double OpenedAt = 0.0;
			int32 Fails = 0;
		};
		static FWhatsNewProof Proof;
		if (Proof.Stage >= 90)
		{
			if (Proof.Stage == 90 && Now >= Proof.At)
			{
				Proof.Stage = 91;
				ReleaseUiTrace(TEXT("WHATSNEW PROOF QUIT"));
				UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
			}
			return;
		}
		const TSharedPtr<SWidget> Root = MenuWidget;
		if (!bMenuVisible || !Root.IsValid())
		{
			return;
		}
		if (Proof.StartedAt == 0.0)
		{
			Proof.StartedAt = Now;
		}
		const auto FailStage = [&](const TCHAR* Reason)
		{
			++Proof.Fails;
			ReleaseUiTrace(FString::Printf(TEXT("WHATSNEW PROOF FAIL stage=%d reason=%s"), Proof.Stage, Reason));
		};
		const auto FindClose = [&]() { return FindReleaseButton(Root, TEXT("Schließen")); };
		const auto FindOpen = [&]() { return FindReleaseButton(Root, TEXT("Was ist neu")); };
		const auto FindSolo = [&]() { return FindReleaseButton(Root, TEXT("EINZELSPIELER")); };
		switch (Proof.Stage)
		{
		case 0:
		{
			const bool bSplash = FindReleaseTextBlock(Root, TEXT("ÜBERSPRINGEN")).IsValid()
				|| FindReleaseTextBlock(Root, TEXT("PRÄSENTIERT")).IsValid();
			if (bSplash)
			{
				return;
			}
			const TSharedPtr<SButton> Close = FindClose();
			if (!Close.IsValid())
			{
				if (Now - Proof.StartedAt > 15.0)
				{
					FailStage(TEXT("welcome_dialog_missing"));
					Proof.Stage = 90;
					Proof.At = Now + 0.3;
				}
				return;
			}
			if (Proof.At == 0.0)
			{
				Proof.At = Now + 0.3;
				return;
			}
			if (Now < Proof.At)
			{
				return;
			}
			LogReleaseButton(TEXT("whatsnew_close"), Close);
			const FGeometry G = Close->GetTickSpaceGeometry();
			const FVector2D Pos = G.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
			const FVector2D Size = G.GetAbsoluteSize();
			const FVector2D View = ReleaseViewportSize();
			const bool bInside = Pos.X >= -1.0 && Pos.Y >= -1.0 && Pos.X + Size.X <= View.X + 1.0 && Pos.Y + Size.Y <= View.Y + 1.0;
			const bool bHeading = FindReleaseTextBlock(Root, TEXT("Was ist neu in")).IsValid();
			ReleaseUiTrace(FString::Printf(
				TEXT("WHATSNEW PROOF LAYOUT closeInside=%d heading=%d pos=(%.1f,%.1f) size=(%.1f,%.1f) viewport=%.0fx%.0f"),
				bInside ? 1 : 0, bHeading ? 1 : 0, Pos.X, Pos.Y, Size.X, Size.Y, View.X, View.Y));
			if (!bInside)
			{
				FailStage(TEXT("close_outside_viewport"));
			}
			if (!bHeading)
			{
				FailStage(TEXT("heading_missing"));
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("whatsnew_dialog.png")), TEXT("whatsnew_dialog"));
			Proof.OpenedAt = Now;
			Proof.Stage = 1;
			return;
		}
		case 1:
		{
			if (!FindClose().IsValid())
			{
				const double Elapsed = Now - Proof.OpenedAt;
				const bool bSolo = FindSolo().IsValid();
				const bool bOk = bSolo && Elapsed <= WS2WhatsNew::WelcomeAutoCloseSeconds + 5.0;
				ReleaseUiTrace(FString::Printf(
					TEXT("WHATSNEW PROOF AUTO closed=1 elapsed=%.1f solo=%d result=%s"),
					Elapsed, bSolo ? 1 : 0, bOk ? TEXT("PASS") : TEXT("FAIL")));
				if (!bSolo)
				{
					FailStage(TEXT("solo_missing_after_auto"));
				}
				if (Elapsed > WS2WhatsNew::WelcomeAutoCloseSeconds + 5.0)
				{
					FailStage(TEXT("auto_close_too_slow"));
				}
				Proof.Stage = 2;
				Proof.At = Now + 0.4;
				return;
			}
			if (Now - Proof.OpenedAt > WS2WhatsNew::WelcomeAutoCloseSeconds + 5.0)
			{
				FailStage(TEXT("auto_close_timeout"));
				Proof.Stage = 90;
				Proof.At = Now + 0.3;
			}
			return;
		}
		case 2:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<SButton> Open = FindOpen();
			if (!Open.IsValid())
			{
				FailStage(TEXT("whatsnew_button_missing"));
			}
			else
			{
				ClickReleaseButton(Open, TEXT("whatsnew_reopen"));
			}
			Proof.Stage = 3;
			Proof.At = Now + 0.5;
			return;
		}
		case 3:
		{
			if (Now < Proof.At)
			{
				return;
			}
			const TSharedPtr<SButton> Close = FindClose();
			if (!Close.IsValid())
			{
				FailStage(TEXT("reopen_failed"));
			}
			else
			{
				ClickReleaseButton(Close, TEXT("whatsnew_close_click"));
			}
			Proof.Stage = 4;
			Proof.At = Now + 0.5;
			return;
		}
		case 4:
		{
			if (Now < Proof.At)
			{
				return;
			}
			if (FindClose().IsValid())
			{
				FailStage(TEXT("close_click_failed"));
			}
			const TSharedPtr<SButton> Open = FindOpen();
			if (!Open.IsValid())
			{
				FailStage(TEXT("whatsnew_button_missing_2"));
			}
			else
			{
				ClickReleaseButton(Open, TEXT("whatsnew_reopen_2"));
			}
			Proof.Stage = 5;
			Proof.At = Now + 0.5;
			return;
		}
		case 5:
		{
			if (Now < Proof.At)
			{
				return;
			}
			if (!FindClose().IsValid())
			{
				FailStage(TEXT("reopen_2_failed"));
			}
			else
			{
				ClickReleaseAt(Root, FVector2D(24.0, 24.0), TEXT("whatsnew_outside"));
			}
			Proof.Stage = 6;
			Proof.At = Now + 0.5;
			return;
		}
		case 6:
		{
			if (Now < Proof.At)
			{
				return;
			}
			if (FindClose().IsValid())
			{
				FailStage(TEXT("outside_click_failed"));
			}
			ReleaseUiTrace(FString::Printf(TEXT("WHATSNEW PROOF DONE fails=%d"), Proof.Fails));
			Proof.Stage = 90;
			Proof.At = Now + 0.3;
			return;
		}
		default:
			return;
		}
	}

	if (Mode != TEXT("camera") && Mode != TEXT("camera_persist") && Mode != TEXT("camera_alley"))
	{
		return;
	}

	// Third-person camera proof: real V key presses, the in-run options row,
	// persistence in a second process, a follow sample and two blocked spots
	// right against the perimeter wall and a tall house.
	const bool bPersistMode = Mode == TEXT("camera_persist");
	const bool bAlleyMode = Mode == TEXT("camera_alley");
	struct FCameraProof
	{
		int32 Stage = 0;
		double At = 0.0;
		double FirstReadyAt = 0.0;
		int32 Fails = 0;
		FVector2D Anchor = FVector2D::ZeroVector;
		FVector StartPawn = FVector::ZeroVector;
		FVector StartCam = FVector::ZeroVector;
		FVector2D BuildingMin = FVector2D::ZeroVector;
		FVector2D BuildingMax = FVector2D::ZeroVector;
		float BuildingHeight = 0.f;
	};
	static FCameraProof Proof;
	if (Proof.Stage >= 100)
	{
		return;
	}
	AWS2ArenaCamera* Camera = LocalCamera.Get() ? LocalCamera.Get() : Cast<AWS2ArenaCamera>(GetViewTarget());
	AWS2PlayerPawn* ProofPawn = GetPawn<AWS2PlayerPawn>();
	AWS2GameMode* Game = World->GetAuthGameMode<AWS2GameMode>();
	const AWS2GameState* State = World->GetGameState<AWS2GameState>();
	if (!Camera || !ProofPawn || !Game || !State || !Game->GetArena() || !Viewport)
	{
		return;
	}
	AWS2Arena* Arena = Game->GetArena();

	auto SendKey = [&](const FKey& Key, const EInputEvent Event)
	{
		const uint64 Stamp = FPlatformTime::Cycles64();
		InputKey(FInputKeyEventArgs(Viewport, INPUTDEVICEID_NONE, Key, Event, 1.f, false, Stamp));
	};
	auto TeleportPawn = [&](const FVector2D& ArenaPos)
	{
		const FVector2D WorldPos = Arena->ArenaToWorld(ArenaPos);
		ProofPawn->SetActorLocation(FVector(WorldPos.X, WorldPos.Y, 42.0), false, nullptr, ETeleportType::TeleportPhysics);
	};
	auto FindOpenAnchor = [&](float Radius, FVector2D& Out) -> bool
	{
		const FVector2D Extent = Arena->GetExtent();
		for (const double Y : {0.0, 0.08, -0.08, 0.16, -0.16, 0.24, -0.24})
		{
			for (const double X : {0.0, 0.08, -0.08, 0.16, -0.16, 0.24, -0.24})
			{
				const FVector2D At = Extent * FVector2D(0.5 + X, 0.5 + Y);
				FVector2D Resolved = At;
				if (!Arena->ResolveCircle(Resolved, Radius) && FVector2D::Distance(Resolved, At) < 1.0
					&& Arena->GetPoisonDpsAt(At) <= 0.f)
				{
					Out = At;
					return true;
				}
			}
		}
		return false;
	};
	auto CheckCameraState = [&](const TCHAR* CaseName) -> bool
	{
		const FVector CamLoc = Camera->GetActorLocation();
		const FVector PawnLoc = ProofPawn->GetActorLocation();
		const FVector2D Extent = Arena->GetExtent();
		const FVector2D CamArena = Arena->WorldToArena(FVector2D(CamLoc.X, CamLoc.Y));
		const FVector2D PawnArena = ProofPawn->GetArenaPos();
		const FVector2D RawArena = PawnArena + FVector2D(-static_cast<float>(WS2::CombatFraming::ThirdPersonDistance), 0.f);
		const float Margin = 70.f + 22.f;
		const bool bInside = CamArena.X >= Margin - 0.5f && CamArena.X <= Extent.X - Margin + 0.5f
			&& CamArena.Y >= Margin - 0.5f && CamArena.Y <= Extent.Y - Margin + 0.5f;
		bool bOverlap = false;
		FString OverlapInfo;
		int32 TallBlocks = 0;
		for (const AWS2Arena::FBlock& Block : Arena->Blocks)
		{
			if (Block.Height < 110.f)
			{
				continue;
			}
			++TallBlocks;
			if (CamArena.X > Block.Min.X - 21.f && CamArena.X < Block.Max.X + 21.f
				&& CamArena.Y > Block.Min.Y - 21.f && CamArena.Y < Block.Max.Y + 21.f)
			{
				bOverlap = true;
				OverlapInfo = FString::Printf(TEXT("(%.0f,%.0f)-(%.0f,%.0f)h=%.0f"), Block.Min.X, Block.Min.Y, Block.Max.X, Block.Max.Y, Block.Height);
			}
		}
		const bool bFloor = CamLoc.Z > 42.0;
		FVector2D Screen(0.0, 0.0);
		const bool bProjected = ProjectWorldLocationToScreen(PawnLoc + FVector(0.0, 0.0, 70.0), Screen);
		const FVector2D View = ReleaseViewportSize();
		const bool bOnScreen = bProjected && Screen.X > 16.0 && Screen.X < View.X - 16.0 && Screen.Y > 16.0 && Screen.Y < View.Y - 16.0;
		const double CamDist = FVector::Dist2D(CamLoc, PawnLoc);
		const bool bOk = bInside && !bOverlap && bFloor && bOnScreen;
		ReleaseUiTrace(FString::Printf(
			TEXT("CAMERA PROOF STATE case=%s result=%s thirdPerson=%d setting=%d playerArena=(%.1f,%.1f) cameraWorld=(%.1f,%.1f,%.1f) cameraArena=(%.1f,%.1f) rawThirdArena=(%.1f,%.1f) insideBounds=%d overlapsBlock=%d overlap=%s floorClear=%d camPlayerDist=%.1f playerOnScreen=%d screen=(%.0f,%.0f) tallBlocks=%d"),
			CaseName, bOk ? TEXT("PASS") : TEXT("FAIL"), Camera->IsThirdPerson() ? 1 : 0, WS2Settings::ThirdPersonCamera() ? 1 : 0,
			PawnArena.X, PawnArena.Y, CamLoc.X, CamLoc.Y, CamLoc.Z, CamArena.X, CamArena.Y, RawArena.X, RawArena.Y,
			bInside ? 1 : 0, bOverlap ? 1 : 0, bOverlap ? *OverlapInfo : TEXT("none"), bFloor ? 1 : 0, CamDist,
			bOnScreen ? 1 : 0, Screen.X, Screen.Y, TallBlocks));
		return bOk;
	};
	auto Fail = [&](int32 Stage, const TCHAR* Reason)
	{
		++Proof.Fails;
		ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF FAIL stage=%d reason=%s"), Stage, Reason));
	};
	auto QuitWhenPosted = [&](double Until)
	{
		if (Now >= Until && !FScreenshotRequest::IsScreenshotRequested())
		{
			ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF DONE result=%s fails=%d mode=%s"), Proof.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), Proof.Fails, *Mode));
			Proof.Stage = 100;
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
	};

	switch (Proof.Stage)
	{
	case 0:
	{
		if (!State->bRunStarted || State->Outcome != EWS2RunOutcome::InProgress || bMenuVisible || !HudWidget.IsValid() || State->bShopOpen)
		{
			return;
		}
		if (Proof.FirstReadyAt == 0.0)
		{
			Proof.FirstReadyAt = Now;
		}
		// Wait out the startup studio intro and title flash. Under software
		// rendering that overlay can otherwise swallow the first V key press.
		if (Now < Proof.FirstReadyAt + 8.0)
		{
			return;
		}
		if (UWS2WaveDirector* Director = Game->GetDirector())
		{
			Director->SetComponentTickEnabled(false);
		}
		if (AWS2Crowd* Crowd = Game->GetCrowd())
		{
			Crowd->ClearAll();
		}
		if (!FindOpenAnchor(300.f, Proof.Anchor))
		{
			Proof.Anchor = ProofPawn->GetArenaPos();
		}
		TeleportPawn(Proof.Anchor);
		ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF START mode=%s setting=%d thirdPerson=%d arena=%s extent=(%.0f,%.0f) anchor=(%.1f,%.1f)"),
			*Mode, WS2Settings::ThirdPersonCamera() ? 1 : 0, Camera->IsThirdPerson() ? 1 : 0,
			*Arena->GetDef().Id, Arena->GetExtent().X, Arena->GetExtent().Y, Proof.Anchor.X, Proof.Anchor.Y));
		if (bAlleyMode)
		{
			SendKey(EKeys::V, IE_Pressed);
			SendKey(EKeys::V, IE_Released);
			Proof.At = Now + 1.0;
			Proof.Stage = 20;
			return;
		}
		if (bPersistMode)
		{
			const bool bPersisted = WS2Settings::ThirdPersonCamera() && Camera->IsThirdPerson();
			if (!bPersisted)
			{
				Fail(0, TEXT("third_person_not_persisted"));
			}
			ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF PERSIST boot setting=%d thirdPerson=%d result=%s"),
				WS2Settings::ThirdPersonCamera() ? 1 : 0, Camera->IsThirdPerson() ? 1 : 0, bPersisted ? TEXT("PASS") : TEXT("FAIL")));
			RequestReleaseShot(ReleaseShotPath(TEXT("cam_persist_boot.png")), TEXT("cam_persist_boot"));
			Proof.At = Now + 1.0;
			Proof.Stage = 50;
		}
		else
		{
			if (WS2Settings::ThirdPersonCamera() || Camera->IsThirdPerson())
			{
				Fail(0, TEXT("initial_mode_not_off"));
			}
			ReleaseUiTrace(TEXT("CAMERA PROOF INITIAL result=PASS (fresh profile, third person off)"));
			Proof.At = Now + 0.5;
			Proof.Stage = 1;
		}
		return;
	}
	case 1:
		if (Now >= Proof.At)
		{
			CheckCameraState(TEXT("initial_topdown"));
			SendKey(EKeys::V, IE_Pressed);
			SendKey(EKeys::V, IE_Released);
			Proof.At = Now + 0.9;
			Proof.Stage = 2;
		}
		return;
	case 2:
		if (Now >= Proof.At)
		{
			const bool bModeOn = WS2Settings::ThirdPersonCamera() && Camera->IsThirdPerson();
			if (!bModeOn)
			{
				Fail(2, TEXT("key_did_not_enable"));
			}
			const bool bStateOk = CheckCameraState(TEXT("key_on"));
			ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF KEY action=on setting=%d thirdPerson=%d result=%s"),
				WS2Settings::ThirdPersonCamera() ? 1 : 0, Camera->IsThirdPerson() ? 1 : 0, bModeOn && bStateOk ? TEXT("PASS") : TEXT("FAIL")));
			RequestReleaseShot(ReleaseShotPath(TEXT("cam_key_on.png")), TEXT("cam_key_on"));
			Proof.At = Now + 0.5;
			Proof.Stage = 3;
		}
		return;
	case 3:
		if (Now >= Proof.At)
		{
			SendKey(EKeys::V, IE_Pressed);
			SendKey(EKeys::V, IE_Released);
			Proof.At = Now + 0.9;
			Proof.Stage = 4;
		}
		return;
	case 4:
		if (Now >= Proof.At)
		{
			// Top-down now sits near 1300 cm (20 % closer); third person stays near 190 cm.
			const bool bTopDown = !WS2Settings::ThirdPersonCamera() && !Camera->IsThirdPerson() && Camera->GetActorLocation().Z > WS2::CombatFraming::TopDownMinHeight;
			if (!bTopDown)
			{
				Fail(4, TEXT("key_did_not_disable"));
			}
			ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF KEY action=off setting=%d thirdPerson=%d cameraZ=%.1f result=%s"),
				WS2Settings::ThirdPersonCamera() ? 1 : 0, Camera->IsThirdPerson() ? 1 : 0, Camera->GetActorLocation().Z,
				bTopDown ? TEXT("PASS") : TEXT("FAIL")));
			Proof.At = Now + 0.35;
			Proof.Stage = 5;
		}
		return;
	case 5:
		if (Now >= Proof.At)
		{
			SendKey(EKeys::Escape, IE_Pressed);
			SendKey(EKeys::Escape, IE_Released);
			Proof.At = Now + 0.8;
			Proof.Stage = 6;
		}
		return;
	case 6:
		if (Now >= Proof.At)
		{
			if (!PauseWidget.IsValid())
			{
				Fail(6, TEXT("pause_menu_missing_after_escape"));
				// Continue through the direct pause path so the rest of the proof still runs.
				TogglePause();
				Proof.At = Now + 0.6;
				Proof.Stage = 6;
				return;
			}
			const TSharedPtr<SButton> Options = FindReleaseButton(PauseWidget, TEXT("Optionen"));
			LogReleaseButton(TEXT("pause_options"), Options);
			if (!Options.IsValid() || !ClickReleaseButton(Options, TEXT("pause_options")))
			{
				Fail(6, TEXT("pause_options_click_failed"));
				Proof.Stage = 99;
				Proof.At = Now + 0.5;
				return;
			}
			Proof.At = Now + 0.9;
			Proof.Stage = 7;
		}
		return;
	case 7:
		if (Now >= Proof.At)
		{
			if (!PauseWidget.IsValid() || !bRunOptionsOpen)
			{
				Fail(7, TEXT("run_options_missing"));
				Proof.Stage = 99;
				Proof.At = Now + 0.5;
				return;
			}
			if (TSharedPtr<SScrollBox> Scroll = FindReleaseScrollBox(PauseWidget.ToSharedRef()))
			{
				const TSharedPtr<SButton> CameraRow = FindReleaseSettingRow(PauseWidget, TEXT("ISO-ZOOM"));
				if (CameraRow.IsValid())
				{
					Scroll->ScrollDescendantIntoView(CameraRow, false, EDescendantScrollDestination::Center);
				}
				else
				{
					Scroll->ScrollToEnd();
				}
			}
			else
			{
				Fail(7, TEXT("options_scroll_missing"));
			}
			Proof.At = Now + 0.7;
			Proof.Stage = 8;
		}
		return;
	case 8:
		if (Now >= Proof.At)
		{
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(PauseWidget, TEXT("ISO-ZOOM"));
			LogReleaseButton(TEXT("options_camera_off"), Row);
			if (!Row.IsValid())
			{
				Fail(8, TEXT("camera_row_missing"));
				Proof.Stage = 99;
				Proof.At = Now + 0.5;
				return;
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("cam_options_off.png")), TEXT("cam_options_off"));
			Proof.At = Now + 0.55;
			Proof.Stage = 81;
		}
		return;
	case 81:
		if (Now >= Proof.At)
		{
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(PauseWidget, TEXT("ISO-ZOOM"));
			if (!Row.IsValid() || !ClickReleaseButton(Row, TEXT("options_camera_off")))
			{
				Fail(81, TEXT("camera_row_click_failed"));
				Proof.Stage = 99;
				Proof.At = Now + 0.5;
				return;
			}
			Proof.At = Now + 0.65;
			Proof.Stage = 9;
		}
		return;
	case 9:
		if (Now >= Proof.At)
		{
			const bool bOn = WS2Settings::ThirdPersonCamera() && Camera->IsThirdPerson();
			const TSharedPtr<SButton> Row = FindReleaseSettingRow(PauseWidget, TEXT("ISO-ZOOM"));
			LogReleaseButton(TEXT("options_camera_on"), Row);
			ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF OPTIONS action=on setting=%d thirdPerson=%d result=%s"),
				WS2Settings::ThirdPersonCamera() ? 1 : 0, Camera->IsThirdPerson() ? 1 : 0, bOn ? TEXT("PASS") : TEXT("FAIL")));
			if (!bOn)
			{
				Fail(9, TEXT("options_did_not_enable"));
			}
			Proof.At = Now + 0.5;
			Proof.Stage = 91;
		}
		return;
	case 91:
		if (Now >= Proof.At)
		{
			RequestReleaseShot(ReleaseShotPath(TEXT("cam_options_on.png")), TEXT("cam_options_on"));
			Proof.At = Now + 0.55;
			Proof.Stage = 92;
		}
		return;
	case 92:
		if (Now >= Proof.At)
		{
			const TSharedPtr<SButton> Back = FindReleaseButton(PauseWidget, TEXT("Zurück"));
			if (Back.IsValid())
			{
				ClickReleaseButton(Back, TEXT("options_back"));
			}
			else
			{
				Fail(92, TEXT("options_back_missing"));
			}
			Proof.At = Now + 0.8;
			Proof.Stage = 10;
		}
		return;
	case 10:
		if (Now >= Proof.At)
		{
			const TSharedPtr<SButton> Resume = FindReleaseButton(PauseWidget, TEXT("Weiterspielen"));
			LogReleaseButton(TEXT("pause_resume"), Resume);
			if (Resume.IsValid())
			{
				ClickReleaseButton(Resume, TEXT("pause_resume"));
			}
			else if (PauseWidget.IsValid())
			{
				Fail(10, TEXT("pause_resume_missing"));
				SendKey(EKeys::Escape, IE_Pressed);
				SendKey(EKeys::Escape, IE_Released);
			}
			Proof.At = Now + 1.0;
			Proof.Stage = 11;
		}
		return;
	case 11:
		if (Now >= Proof.At)
		{
			const bool bRunning = !World->IsPaused() && !PauseWidget.IsValid() && !bRunOptionsOpen;
			if (!bRunning)
			{
				Fail(11, TEXT("run_did_not_resume"));
			}
			if (!WS2Settings::ThirdPersonCamera() || !Camera->IsThirdPerson())
			{
				Fail(11, TEXT("third_person_lost_after_resume"));
			}
			CheckCameraState(TEXT("after_options_resume"));
			Proof.Stage = bPersistMode ? 12 : 12;
			Proof.At = Now + 0.1;
		}
		return;
	case 50:
		if (Now >= Proof.At && !FScreenshotRequest::IsScreenshotRequested())
		{
			CheckCameraState(TEXT("persist_boot"));
			Proof.At = Now + 0.2;
			Proof.Stage = 12;
		}
		return;
	case 12:
		if (Now >= Proof.At)
		{
			Proof.StartPawn = ProofPawn->GetActorLocation();
			Proof.StartCam = Camera->GetActorLocation();
			SendKey(EKeys::W, IE_Pressed);
			Proof.At = Now + 0.9;
			Proof.Stage = 13;
		}
		return;
	case 13:
		if (Now >= Proof.At)
		{
			SendKey(EKeys::W, IE_Released);
			const FVector EndPawn = ProofPawn->GetActorLocation();
			const FVector EndCam = Camera->GetActorLocation();
			const double Travel = FVector::Dist2D(EndPawn, Proof.StartPawn);
			const double CamTravel = FVector::Dist2D(EndCam, Proof.StartCam);
			const FVector PawnMove = EndPawn - Proof.StartPawn;
			const FVector CamMove = EndCam - Proof.StartCam;
			const double FollowDelta = FVector::Dist2D(PawnMove, CamMove);
			FVector2D Screen(0.0, 0.0);
			const bool bProjected = ProjectWorldLocationToScreen(EndPawn + FVector(0.0, 0.0, 70.0), Screen);
			const FVector2D View = ReleaseViewportSize();
			const bool bOnScreen = bProjected && Screen.X > 16.0 && Screen.X < View.X - 16.0 && Screen.Y > 16.0 && Screen.Y < View.Y - 16.0;
			const double CamDist = FVector::Dist2D(EndCam, EndPawn);
			const bool bPass = Travel >= 60.0 && FollowDelta <= 40.0 && bOnScreen;
			if (!bPass)
			{
				Fail(13, TEXT("follow_sample_failed"));
			}
			ReleaseUiTrace(FString::Printf(
				TEXT("CAMERA PROOF FOLLOW result=%s travel=%.1f camTravel=%.1f followDelta=%.1f camPlayerDist=%.1f onScreen=%d screen=(%.0f,%.0f)"),
				bPass ? TEXT("PASS") : TEXT("FAIL"), Travel, CamTravel, FollowDelta, CamDist, bOnScreen ? 1 : 0, Screen.X, Screen.Y));
			RequestReleaseShot(ReleaseShotPath(TEXT("cam_follow.png")), TEXT("cam_follow"));
			Proof.At = Now + 0.5;
			Proof.Stage = 14;
		}
		return;
	case 14:
		if (Now >= Proof.At && !FScreenshotRequest::IsScreenshotRequested())
		{
			const FVector2D Extent = Arena->GetExtent();
			FVector2D WallPos(70.f + ProofPawn->GetRadius() + 10.f, Extent.Y * 0.5f);
			Arena->ResolveCircle(WallPos, ProofPawn->GetRadius());
			TeleportPawn(WallPos);
			ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF WALL SETUP playerArena=(%.1f,%.1f) rawThirdArena=(%.1f,%.1f)"),
				WallPos.X, WallPos.Y, WallPos.X - 430.f, WallPos.Y + 70.f));
			Proof.At = Now + 1.1;
			Proof.Stage = 15;
		}
		return;
	case 15:
		if (Now >= Proof.At)
		{
			const bool bOk = CheckCameraState(TEXT("wall"));
			const FVector2D Raw = ProofPawn->GetArenaPos() + FVector2D(-430.f, 70.f);
			const FVector2D Extent = Arena->GetExtent();
			const bool bRawOutside = Raw.X < 70.f + 22.f;
			ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF COLLISION case=wall rawOutside=%d constrainedSafe=%d rawX=%.1f minX=%.1f extentX=%.0f"),
				bRawOutside ? 1 : 0, bOk ? 1 : 0, Raw.X, 70.f + 22.f, Extent.X));
			if (!bOk)
			{
				Fail(15, TEXT("wall_camera_clipped"));
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("cam_collision_wall.png")), TEXT("cam_collision_wall"));
			Proof.At = Now + 0.5;
			Proof.Stage = 16;
		}
		return;
	case 16:
		if (Now >= Proof.At && !FScreenshotRequest::IsScreenshotRequested())
		{
			const FVector2D Extent = Arena->GetExtent();
			const float Radius = ProofPawn->GetRadius();
			bool bFound = false;
			float BestHeight = 0.f;
			for (int32 Pass = 0; Pass < 2 && !bFound; ++Pass)
			{
				const float MinHeight = Pass == 0 ? 220.f : 110.f;
				for (const AWS2Arena::FBlock& Block : Arena->Blocks)
				{
					if (Block.Height < MinHeight || Block.bCover)
					{
						continue;
					}
					// Skip the four perimeter wall strips; the wall case already covers them.
					if (Block.Min.X <= 90.f || Block.Max.X >= Extent.X - 90.f || Block.Min.Y <= 90.f || Block.Max.Y >= Extent.Y - 90.f)
					{
						continue;
					}
					const float X = Block.Max.X + Radius + 6.f;
					if (X > Extent.X - 70.f - Radius)
					{
						continue;
					}
					const float YMid = (Block.Min.Y + Block.Max.Y) * 0.5f;
					FVector2D Spot = FVector2D::ZeroVector;
					bool bSpot = false;
					for (int32 Step = 0; Step <= 48 && !bSpot; ++Step)
					{
						const int32 K = (Step + 1) / 2;
						const float Dir = (Step % 2 == 0) ? -1.f : 1.f;
						const float Y = YMid + Dir * K * 14.f;
						if (Y < 70.f + Radius || Y > Extent.Y - 70.f - Radius)
						{
							continue;
						}
						FVector2D Candidate(X, Y);
						FVector2D Resolved = Candidate;
						if (!Arena->ResolveCircle(Resolved, Radius) && FVector2D::Distance(Resolved, Candidate) < 0.5f
							&& Arena->GetPoisonDpsAt(Candidate) <= 0.f)
						{
							bSpot = true;
							Spot = Candidate;
						}
					}
					if (bSpot && Block.Height > BestHeight)
					{
						BestHeight = Block.Height;
						Proof.BuildingMin = Block.Min;
						Proof.BuildingMax = Block.Max;
						Proof.BuildingHeight = Block.Height;
						Proof.Anchor = Spot;
						bFound = true;
					}
				}
			}
			if (!bFound)
			{
				Fail(16, TEXT("no_tall_building_spot"));
				ReleaseUiTrace(TEXT("CAMERA PROOF COLLISION case=building result=SKIP"));
				for (const AWS2Arena::FBlock& Block : Arena->Blocks)
				{
					if (Block.Height >= 110.f && !Block.bCover)
					{
						ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF BLOCK min=(%.0f,%.0f) max=(%.0f,%.0f) height=%.0f cover=%d"),
							Block.Min.X, Block.Min.Y, Block.Max.X, Block.Max.Y, Block.Height, Block.bCover ? 1 : 0));
					}
				}
				Proof.At = Now + 0.2;
				Proof.Stage = 18;
				return;
			}
			TeleportPawn(Proof.Anchor);
			ReleaseUiTrace(FString::Printf(
				TEXT("CAMERA PROOF BUILDING SETUP playerArena=(%.1f,%.1f) blockMin=(%.1f,%.1f) blockMax=(%.1f,%.1f) height=%.0f rawThirdArena=(%.1f,%.1f)"),
				Proof.Anchor.X, Proof.Anchor.Y, Proof.BuildingMin.X, Proof.BuildingMin.Y, Proof.BuildingMax.X, Proof.BuildingMax.Y,
				Proof.BuildingHeight, Proof.Anchor.X - 430.f, Proof.Anchor.Y + 70.f));
			Proof.At = Now + 1.1;
			Proof.Stage = 17;
		}
		return;
	case 17:
		if (Now >= Proof.At)
		{
			const bool bOk = CheckCameraState(TEXT("building"));
			ReleaseUiTrace(FString::Printf(
				TEXT("CAMERA PROOF COLLISION case=building constrainedSafe=%d blockMin=(%.1f,%.1f) blockMax=(%.1f,%.1f) height=%.0f"),
				bOk ? 1 : 0, Proof.BuildingMin.X, Proof.BuildingMin.Y, Proof.BuildingMax.X, Proof.BuildingMax.Y, Proof.BuildingHeight));
			if (!bOk)
			{
				Fail(17, TEXT("building_camera_clipped"));
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("cam_collision_building.png")), TEXT("cam_collision_building"));
			Proof.At = Now + 0.5;
			Proof.Stage = 20;
		}
		return;
	case 20:
		if (Now >= Proof.At && !FScreenshotRequest::IsScreenshotRequested())
		{
			// Tight gap between two tall blocks: the player stands in a narrow
			// alley and the follow lens must still keep the player in frame.
			const float Radius = ProofPawn->GetRadius();
			const FVector2D Extent = Arena->GetExtent();
			bool bFound = false;
			int32 BestOrientation = 0;
			float BestGap = TNumericLimits<float>::Max();
			FVector2D BestSpot = FVector2D::ZeroVector;
			auto IsTallBlock = [&](const AWS2Arena::FBlock& Blk) -> bool
			{
				return Blk.Height >= 110.f && !Blk.bCover
					&& Blk.Min.X >= -1.f && Blk.Max.X <= Extent.X + 1.f
					&& Blk.Min.Y >= -1.f && Blk.Max.Y <= Extent.Y + 1.f;
			};
			for (int32 Orientation = 0; Orientation < 2 && !bFound; ++Orientation)
			{
				const bool bVertical = Orientation == 1;
				for (int32 Pass = 0; Pass < 2 && !bFound; ++Pass)
				{
					const float MaxGap = Pass == 0 ? 220.f : 460.f;
					for (const AWS2Arena::FBlock& Back : Arena->Blocks)
					{
						if (!IsTallBlock(Back))
						{
							continue;
						}
						for (const AWS2Arena::FBlock& Front : Arena->Blocks)
						{
							if (!IsTallBlock(Front))
							{
								continue;
							}
							const float Gap = bVertical ? (Front.Min.Y - Back.Max.Y) : (Front.Min.X - Back.Max.X);
							if (Gap < 76.f || Gap > MaxGap || Gap >= BestGap)
							{
								continue;
							}
							const float OverlapMin = bVertical ? FMath::Max(Back.Min.X, Front.Min.X) : FMath::Max(Back.Min.Y, Front.Min.Y);
							const float OverlapMax = bVertical ? FMath::Min(Back.Max.X, Front.Max.X) : FMath::Min(Back.Max.Y, Front.Max.Y);
							if (OverlapMax - OverlapMin < 80.f)
							{
								continue;
							}
							const float MidGap = bVertical ? (Back.Max.Y + Front.Min.Y) * 0.5f : (Back.Max.X + Front.Min.X) * 0.5f;
							if (MidGap - (bVertical ? Back.Max.Y : Back.Max.X) < Radius + 3.f
								|| (bVertical ? Front.Min.Y : Front.Min.X) - MidGap < Radius + 3.f)
							{
								continue;
							}
							for (int32 Step = 0; Step <= 8 && !bFound; ++Step)
							{
								const int32 K = (Step + 1) / 2;
								const float Dir = (Step % 2 == 0) ? -1.f : 1.f;
								const float Along = Step == 0 ? (OverlapMin + OverlapMax) * 0.5f
									: (OverlapMin + OverlapMax) * 0.5f + Dir * K * 24.f;
								if (Along < OverlapMin + Radius || Along > OverlapMax - Radius)
								{
									continue;
								}
								FVector2D Spot = bVertical ? FVector2D(Along, MidGap) : FVector2D(MidGap, Along);
								FVector2D Resolved = Spot;
								if (!Arena->ResolveCircle(Resolved, Radius) && FVector2D::Distance(Resolved, Spot) < 0.5f
									&& Arena->GetPoisonDpsAt(Spot) <= 0.f)
								{
									bFound = true;
									BestOrientation = Orientation;
									BestGap = Gap;
									BestSpot = Spot;
								}
							}
						}
					}
				}
			}
			if (!bFound)
			{
				for (const AWS2Arena::FBlock& Blk : Arena->Blocks)
				{
					if (Blk.Height >= 110.f && !Blk.bCover)
					{
						ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF BLOCK min=(%.0f,%.0f) max=(%.0f,%.0f) h=%.0f"),
							Blk.Min.X, Blk.Min.Y, Blk.Max.X, Blk.Max.Y, Blk.Height));
					}
				}
				ReleaseUiTrace(TEXT("CAMERA PROOF COLLISION case=alley result=SKIP"));
				Proof.At = Now + 0.1;
				Proof.Stage = 18;
				return;
			}
			TeleportPawn(BestSpot);
			ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF ALLEY SETUP playerArena=(%.1f,%.1f) gap=%.0f axis=%s rawThirdArena=(%.1f,%.1f)"),
				BestSpot.X, BestSpot.Y, BestGap, BestOrientation == 1 ? TEXT("y") : TEXT("x"), BestSpot.X - 430.f, BestSpot.Y + 70.f));
			Proof.At = Now + 1.1;
			Proof.Stage = 21;
		}
		return;
	case 21:
		if (Now >= Proof.At)
		{
			const bool bOk = CheckCameraState(TEXT("alley"));
			ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF COLLISION case=alley constrainedSafe=%d"), bOk ? 1 : 0));
			if (!bOk)
			{
				Fail(21, TEXT("alley_camera_clipped"));
			}
			RequestReleaseShot(ReleaseShotPath(TEXT("cam_collision_alley.png")), TEXT("cam_collision_alley"));
			Proof.At = Now + 0.5;
			Proof.Stage = 18;
		}
		return;
	case 18:
		if (Now >= Proof.At && !FScreenshotRequest::IsScreenshotRequested())
		{
			if (bPersistMode)
			{
				SendKey(EKeys::V, IE_Pressed);
				SendKey(EKeys::V, IE_Released);
				Proof.At = Now + 0.9;
				Proof.Stage = 19;
			}
			else
			{
				ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF QUIT setting=%d thirdPerson=%d (persisted for restart check)"),
					WS2Settings::ThirdPersonCamera() ? 1 : 0, Camera->IsThirdPerson() ? 1 : 0));
				Proof.At = Now + 0.6;
				Proof.Stage = 99;
			}
		}
		return;
	case 19:
		if (Now >= Proof.At)
		{
			const bool bOff = !WS2Settings::ThirdPersonCamera() && !Camera->IsThirdPerson();
			if (!bOff)
			{
				Fail(19, TEXT("persisted_key_toggle_failed"));
			}
			ReleaseUiTrace(FString::Printf(TEXT("CAMERA PROOF KEY PERSISTED action=off setting=%d thirdPerson=%d cameraZ=%.1f result=%s"),
				WS2Settings::ThirdPersonCamera() ? 1 : 0, Camera->IsThirdPerson() ? 1 : 0, Camera->GetActorLocation().Z,
				bOff ? TEXT("PASS") : TEXT("FAIL")));
			Proof.At = Now + 0.5;
			Proof.Stage = 99;
		}
		return;
	case 99:
		QuitWhenPosted(Proof.At);
		return;
	default:
		return;
	}
}

#if !UE_BUILD_SHIPPING
void AWS2PlayerController::TickMobileHudStateProof()
{
	static const FString Dir = []()
	{
		FString Value;
		if (FParse::Value(FCommandLine::Get(), TEXT("ws2mobileuistatedir="), Value) && !Value.IsEmpty())
		{
			return FPaths::ConvertRelativePathToFull(Value);
		}
		return FString();
	}();
	if (Dir.IsEmpty() || !FParse::Param(FCommandLine::Get(), TEXT("ws2mobilehudproof")))
	{
		return;
	}
	UWorld* World = GetWorld();
	if (!World || !IsLocalController())
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	struct FMobileStateProofDriver
	{
		int32 Stage = 0;
		double At = 0.0;
		double ShotAt = 0.0;
		int32 StateIndex = -1;
		int32 Fails = 0;
		int32 Shots = 0;
		FString State;
		FString ShotPath;
		TArray<FString> Log;
		int32 RecipeTourPage = 0;
		bool bRecipeGoalSelected = false;
		bool bRecipeReturning = false;
		int32 RecipeShots = 0;
		FString PendingKind;
		FString PendingBefore;
		bool bLastClicked = false;
	};
	static FMobileStateProofDriver D;
	if (D.Stage == 101)
	{
		return;
	}
	const auto WriteLog = [&]()
	{
		TArray<FString> Lines = D.Log;
		Lines.Add(FString::Printf(TEXT("MOBILE UI STATE PROOF DONE result=%s fails=%d states=%d"),
			D.Fails == 0 ? TEXT("PASS") : TEXT("FAIL"), D.Fails, D.Shots));
		IFileManager::Get().MakeDirectory(*Dir, true);
		FFileHelper::SaveStringToFile(FString::Join(Lines, TEXT("\n")) + TEXT("\n"), *FPaths::Combine(Dir, TEXT("ui_state_proof.log")),
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		for (const FString& Line : Lines) ReleaseUiTrace(Line);
	};
	const auto FailProof = [&](const FString& Message)
	{
		++D.Fails;
		const FString Line = FString::Printf(TEXT("MOBILE UI STATE PROOF detail state=%s kind=issue msg=\"%s\""),
			*D.State, *Message.ReplaceCharWithEscapedChar());
		D.Log.Add(Line);
		ReleaseUiTrace(Line);
	};
	const auto LogAction = [&](const FString& Detail)
	{
		const FString Line = FString::Printf(TEXT("MOBILE UI STATE PROOF action %s"), *Detail);
		D.Log.Add(Line);
		ReleaseUiTrace(Line);
	};
	const auto BeginState = [&](const TCHAR* Name, double Delay)
	{
		D.State = Name;
		D.At = Now + Delay;
		D.Stage = 1;
	};
	const auto SwipeRecipeTouch = [this](const TSharedPtr<SWidget>& Widget, const FVector2D& Start, const FVector2D& End, const TCHAR* Tag) -> bool
	{
		if (!Widget.IsValid() || !FSlateApplication::IsInitialized()) return false;
		TSharedPtr<SWindow> Window = FSlateApplication::Get().FindWidgetWindow(Widget.ToSharedRef());
		if (!Window.IsValid() || !Window->GetNativeWindow().IsValid()) return false;
		const FVector2D View = ReleaseViewportSize();
		const bool bInside = Start.X >= 0.0 && Start.Y >= 0.0 && Start.X <= View.X && Start.Y <= View.Y
			&& End.X >= 0.0 && End.Y >= 0.0 && End.X <= View.X && End.Y <= View.Y;
		const FInputDeviceId Device = FInputDeviceId::CreateFromInternalId(0);
		const TSharedPtr<FGenericWindow> PlatformWindow = Window->GetNativeWindow();
		FPointerEvent Down(Device, 0, Start, Start, 1.f, true);
		FSlateApplication::Get().ProcessTouchStartedEvent(PlatformWindow, Down);
		FVector2D Last = Start;
		for (int32 Step = 1; Step <= 8; ++Step)
		{
			const FVector2D Point = FMath::Lerp(Start, End, static_cast<double>(Step) / 8.0);
			FPointerEvent Move(Device, 0, Point, Last, 1.f, true);
			FSlateApplication::Get().ProcessTouchMovedEvent(Move);
			Last = Point;
		}
		FPointerEvent Up(Device, 0, End, End, 0.f, true);
		FSlateApplication::Get().ProcessTouchEndedEvent(Up);
		ReleaseUiTrace(FString::Printf(TEXT("UI PROOF SWIPE tag=%s start=(%.1f,%.1f) end=(%.1f,%.1f) dx=%.1f inside=%d"),
			Tag, Start.X, Start.Y, End.X, End.Y, End.X - Start.X, bInside ? 1 : 0));
		return bInside;
	};
	AWS2GameMode* GameMode = World->GetAuthGameMode<AWS2GameMode>();
	AWS2PlayerPawn* BuyerPawn = Cast<AWS2PlayerPawn>(GetPawn());

	switch (D.Stage)
	{
	case 0:
	{
		if (!GameMode || !HudWidget.IsValid() || !HudState.IsValid() || !IsValid(BuyerPawn)) return;
		if (!HudWidget->IsMobileLayout() || !GameMode->IsShopOpen() || !HudState->bShopOpen || HudState->ShopOffers.Num() <= 0) return;
		bMobileUiProofForceWaiting = true;
#if !UE_BUILD_SHIPPING
		bMobileUiProofChat = false;
#endif
		D.StateIndex = 0;
		D.Fails = 0;
		D.Shots = 0;
		D.Log.Reset();
		const FVector2D ProofView = ReleaseViewportSize();
		D.Log.Add(FString::Printf(TEXT("MOBILE UI STATE PROOF config textPercent=%d interfaceScalePercent=%d highContrast=%d viewport=%.0fx%.0f"),
			WS2InterfaceStyle::TextPercent(), WS2InterfaceStyle::InterfaceScalePercent(),
			WS2InterfaceStyle::HighContrastActive() ? 1 : 0, ProofView.X, ProofView.Y));
		D.RecipeTourPage = 0;
		D.bRecipeGoalSelected = false;
		D.bRecipeReturning = false;
		D.RecipeShots = 0;
		ReleaseUiTrace(FString::Printf(TEXT("MOBILE UI STATE PROOF begin states=6 dir=%s"), *Dir));
		BeginState(TEXT("waiting"), 1.0);
		return;
	}
	case 1:
	{
		if (Now < D.At) return;
		if (!HudWidget.IsValid() || !HudState.IsValid())
		{
			FailProof(TEXT("hud_missing"));
			D.Stage = 100; D.At = Now + 0.5;
			return;
		}
		WS2HudLayout::FMobileStateSnapshot Snapshot;
		BuildMobileStateSnapshot(D.State, HudWidget, MobileTouchWidget, HudState, LanChatWidget, Snapshot);
		if (Snapshot.bLanChatCornerVisible)
		{
			const FString ChatLine = FString::Printf(TEXT("MOBILE UI STATE PROOF chat state=%s visible=1 rect=%.1f,%.1f,%.1f,%.1f"),
				*D.State, Snapshot.LanChatCorner.X, Snapshot.LanChatCorner.Y, Snapshot.LanChatCorner.W, Snapshot.LanChatCorner.H);
			D.Log.Add(ChatLine);
			ReleaseUiTrace(ChatLine);
		}
		WS2HudLayout::FSnapshotCheckResult Result;
		WS2HudLayout::CheckMobileStateSnapshot(Snapshot, Result);
		for (const FString& Line : Result.Lines)
		{
			D.Log.Add(Line);
			ReleaseUiTrace(Line);
		}
		D.Fails += Result.Fails;
		// Real offer-card fusion partner lines: visible, complete and inside the card.
		if (HudWidget.IsValid())
		{
			TArray<TSharedPtr<SWidget>> ProofCards;
			HudWidget->GetMobileProofCardWidgets(ProofCards);
			int32 PartnerCards = 0, PreviewCards = 0, MissingCards = 0, BadLines = 0;
			for (int32 CardIndex = 0; CardIndex < 4; ++CardIndex)
			{
				const auto CheckWidget = [&](const TSharedPtr<STextBlock>& Block, const TCHAR* LineRole, FString& OutText, bool& bOutOk)
				{
					OutText = Block.IsValid() ? Block->GetText().ToString().TrimStartAndEnd() : FString();
					bOutOk = true;
					if (!Block.IsValid() || OutText.IsEmpty()) return;
					const bool bVisible = Block->GetVisibility().IsVisible();
					const FGeometry Geo = Block->GetTickSpaceGeometry();
					const FVector2D Pos = Geo.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
					const FVector2D Size = Geo.GetAbsoluteSize();
					const FVector2D Desired = Block->GetDesiredSize() * Geo.GetAccumulatedLayoutTransform().GetScale();
					const bool bFits = ReleaseDesiredFits(Size, Desired);
					bool bInside = Size.X > 1.f && Size.Y > 1.f && ProofCards.IsValidIndex(CardIndex) && ProofCards[CardIndex].IsValid();
					if (bInside)
					{
						const FGeometry CardGeo = ProofCards[CardIndex]->GetTickSpaceGeometry();
						const FVector2D CardPos = CardGeo.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
						const FVector2D CardSize = CardGeo.GetAbsoluteSize();
						bInside = Pos.X >= CardPos.X - 1.5f && Pos.Y >= CardPos.Y - 1.5f
							&& Pos.X + Size.X <= CardPos.X + CardSize.X + 1.5f
							&& Pos.Y + Size.Y <= CardPos.Y + CardSize.Y + 1.5f;
					}
					bOutOk = bVisible && bFits && bInside;
					const FString FusionLine = FString::Printf(TEXT("MOBILE UI STATE PROOF fusion_offer state=%s card=%d role=%s text=\"%s\" rect=%.1f,%.1f,%.1fx%.1f desired=%.1fx%.1f visible=%d fits=%d insideCard=%d"),
						*D.State, CardIndex, LineRole, *OutText.ReplaceCharWithEscapedChar(), Pos.X, Pos.Y, Size.X, Size.Y,
						Desired.X, Desired.Y, bVisible ? 1 : 0, bFits ? 1 : 0, bInside ? 1 : 0);
					D.Log.Add(FusionLine);
					ReleaseUiTrace(FusionLine);
				};
				FString TagText, PreviewText, MissingText;
				bool bTagOk = true, bPreviewOk = true, bMissingOk = true;
				CheckWidget(HudWidget->GetShopFusionTagWidgetForTest(CardIndex), TEXT("tag"), TagText, bTagOk);
				CheckWidget(HudWidget->GetShopFusionPreviewWidgetForTest(CardIndex), TEXT("preview"), PreviewText, bPreviewOk);
				CheckWidget(HudWidget->GetShopFusionMissingWidgetForTest(CardIndex), TEXT("missing"), MissingText, bMissingOk);
				if (!TagText.IsEmpty() && !bTagOk) ++BadLines;
				if (!PreviewText.IsEmpty() && !bPreviewOk) ++BadLines;
				if (!MissingText.IsEmpty() && !bMissingOk) ++BadLines;
				const bool bPartner = TagText == TEXT("FUSION MIT DEINER WAFFE") && bTagOk;
				if (bPartner) ++PartnerCards;
				if (bPartner && PreviewText.StartsWith(TEXT("Wird ")) && PreviewText.Len() > 10 && bPreviewOk) ++PreviewCards;
				if (bPartner && PreviewText.StartsWith(TEXT("Wird ")) && MissingText.StartsWith(TEXT("Fehlt")) && bMissingOk) ++MissingCards;
			}
			if (D.State == TEXT("fusion_partner"))
			{
				const bool bOfferOk = PartnerCards >= 1 && PreviewCards >= 1 && MissingCards >= 1 && BadLines == 0;
				if (!bOfferOk) ++D.Fails;
				const FString CheckLine = FString::Printf(
					TEXT("MOBILE UI STATE PROOF fusion_offer_check state=%s partner_cards=%d preview_cards=%d missing_cards=%d bad_lines=%d result=%s"),
					*D.State, PartnerCards, PreviewCards, MissingCards, BadLines, bOfferOk ? TEXT("PASS") : TEXT("FAIL"));
				D.Log.Add(CheckLine);
				ReleaseUiTrace(CheckLine);
			}
		}
		D.ShotPath = FPaths::Combine(Dir, D.State + TEXT(".png"));
		IFileManager::Get().MakeDirectory(*Dir, true);
		if (!RequestReleaseShot(D.ShotPath, *D.State)) FailProof(TEXT("shot_request_failed"));
		D.ShotAt = Now;
		D.Stage = 2;
		return;
	}
	case 2:
	{
		if (Now - D.ShotAt < 0.45 || FScreenshotRequest::IsScreenshotRequested() || !IFileManager::Get().FileExists(*D.ShotPath))
		{
			if (Now - D.ShotAt > 12.0)
			{
				FailProof(FString::Printf(TEXT("shot_timeout path=%s"), *D.ShotPath));
				D.Stage = 100; D.At = Now + 0.5;
			}
			return;
		}
		++D.Shots;
		ReleaseUiTrace(FString::Printf(TEXT("MOBILE UI STATE PROOF shot state=%s path=%s"), *D.State, *D.ShotPath));
		if (D.StateIndex == 0)
		{
			bMobileUiProofForceWaiting = false;
#if !UE_BUILD_SHIPPING
			bMobileUiProofChat = FParse::Param(FCommandLine::Get(), TEXT("ws2mobileuistatechat"));
#endif
			PickShop(1);
			D.Stage = 4;
			D.At = Now + 0.5;
		}
		else if (D.StateIndex == 1)
		{
			if (GameMode && IsValid(BuyerPawn) && HudWidget.IsValid())
			{
				if (!GameMode->ApplyProofFusionPartnerOffers(BuyerPawn)) FailProof(TEXT("fusion_partner_offers_failed"));
			}
			else FailProof(TEXT("fusion_setup_missing"));
			++D.StateIndex;
			BeginState(TEXT("fusion_partner"), 1.0);
			return;
		}
		else if (D.StateIndex == 2)
		{
			if (GameMode && IsValid(BuyerPawn) && HudWidget.IsValid())
			{
				if (!GameMode->RestoreProofShopOffers(BuyerPawn)) FailProof(TEXT("fusion_offers_restore_failed"));
				if (!GameMode->GrantProofFusionPartner(BuyerPawn)) FailProof(TEXT("fusion_partner_grant_failed"));
			}
			else FailProof(TEXT("fusion_setup_missing"));
			++D.StateIndex;
			D.Stage = 10;
			D.At = Now + 0.6;
		}
		else if (D.StateIndex == 3)
		{
			if (HudWidget.IsValid()) HudWidget->CloseShopInventory();
			if (HudState.IsValid() && !HudState->bWavePreviewValid) FailProof(TEXT("contract_preview_invalid"));
			ChooseWaveContract(1);
			++D.StateIndex;
			BeginState(TEXT("contract"), 1.0);
		}
		else if (D.StateIndex == 4)
		{
			if (HudWidget.IsValid()) HudWidget->CloseShopInventory();
			if (GameMode && IsValid(BuyerPawn))
			{
				if (!GameMode->OpenProofLevelUpShop(BuyerPawn)) FailProof(TEXT("levelup_open_failed"));
			}
			else FailProof(TEXT("levelup_setup_missing"));
			++D.StateIndex;
			BeginState(TEXT("levelup"), 1.0);
		}
		else
		{
			D.Stage = 100;
			D.At = Now + 0.6;
		}
		return;
	}
	case 4:
	{
		if (Now < D.At) return;
		ToggleShopReservation(0);
		++D.StateIndex;
		BeginState(TEXT("reserved_sold"), 1.0);
		return;
	}
	case 10:
	{
		if (Now < D.At) return;
		if (!HudWidget.IsValid() || !HudState.IsValid() || !HudState->bShopOpen)
		{
			FailProof(TEXT("fusion_button_missing"));
			D.Stage = 100; D.At = Now + 0.5;
			return;
		}
		const TSharedPtr<SButton> FuseButton = HudWidget->GetShopFuseButton();
		D.PendingBefore = FuseButton.IsValid() ? ReleaseButtonText(FuseButton) : FString();
		D.bLastClicked = ClickReleaseButton(FuseButton, TEXT("fusion-enter"));
		D.PendingKind = TEXT("enter");
		D.At = Now + 0.4;
		D.Stage = 11;
		return;
	}
	case 11:
	{
		if (Now < D.At) return;
		if (!HudWidget.IsValid()) { FailProof(TEXT("fusion_enter_verify_missing")); D.Stage = 100; D.At = Now + 0.5; return; }
		const FString After = HudWidget->GetShopFuseButton().IsValid() ? ReleaseButtonText(HudWidget->GetShopFuseButton()) : FString();
		const bool bActive = HudWidget->IsMobileFusionSelectionActive();
		if (!D.bLastClicked || !D.PendingBefore.Contains(TEXT("Waffen fusionieren")) || !bActive)
		{
			FailProof(FString::Printf(TEXT("fusion_enter_failed clicked=%d before=\"%s\" after=\"%s\" active=%d"),
				D.bLastClicked ? 1 : 0, *D.PendingBefore, *After, bActive ? 1 : 0));
		}
		LogAction(FString::Printf(TEXT("state=fusion name=fusion_enter clicked=%d label_before=\"%s\" label_after=\"%s\" active=%d"),
			D.bLastClicked ? 1 : 0, *D.PendingBefore, *After, bActive ? 1 : 0));
		const TSharedPtr<SButton> BaseButton = HudWidget->GetShopInventoryButton(0);
		D.PendingBefore = BaseButton.IsValid() ? ReleaseButtonText(BaseButton) : FString();
		D.bLastClicked = ClickReleaseButton(BaseButton, TEXT("fusion-base"));
		D.PendingKind = TEXT("base");
		D.At = Now + 0.35;
		D.Stage = 12;
		return;
	}
	case 12:
	{
		if (Now < D.At) return;
		if (!HudWidget.IsValid()) { FailProof(TEXT("fusion_base_verify_missing")); D.Stage = 100; D.At = Now + 0.5; return; }
		const FString After = HudWidget->GetShopInventoryButton(0).IsValid() ? ReleaseButtonText(HudWidget->GetShopInventoryButton(0)) : FString();
		if (!D.bLastClicked || !After.Contains(TEXT("Basis gewählt")))
		{
			FailProof(FString::Printf(TEXT("fusion_base_failed clicked=%d before=\"%s\" after=\"%s\""), D.bLastClicked ? 1 : 0, *D.PendingBefore, *After));
		}
		LogAction(FString::Printf(TEXT("state=fusion name=fusion_base slot=0 clicked=%d label_before=\"%s\" label_after=\"%s\""),
			D.bLastClicked ? 1 : 0, *D.PendingBefore, *After));
		const TSharedPtr<SButton> SourceButton = HudWidget->GetShopInventoryButton(1);
		D.PendingBefore = SourceButton.IsValid() ? ReleaseButtonText(SourceButton) : FString();
		D.bLastClicked = ClickReleaseButton(SourceButton, TEXT("fusion-ingredient"));
		D.PendingKind = TEXT("ingredient");
		D.At = Now + 0.4;
		D.Stage = 13;
		return;
	}
	case 13:
	{
		if (Now < D.At) return;
		if (!HudWidget.IsValid()) { FailProof(TEXT("fusion_ingredient_verify_missing")); D.Stage = 100; D.At = Now + 0.5; return; }
		const FString SourceAfter = HudWidget->GetShopInventoryButton(1).IsValid() ? ReleaseButtonText(HudWidget->GetShopInventoryButton(1)) : FString();
		const FString FuseAfter = HudWidget->GetShopFuseButton().IsValid() ? ReleaseButtonText(HudWidget->GetShopFuseButton()) : FString();
		if (!D.bLastClicked || !SourceAfter.Contains(TEXT("Zutat gewählt")) || !FuseAfter.Contains(TEXT("Fusion bestätigen")))
		{
			FailProof(FString::Printf(TEXT("fusion_ingredient_failed clicked=%d before=\"%s\" after=\"%s\" fuse=\"%s\""),
				D.bLastClicked ? 1 : 0, *D.PendingBefore, *SourceAfter, *FuseAfter));
		}
		LogAction(FString::Printf(TEXT("state=fusion name=fusion_ingredient slot=1 clicked=%d label_before=\"%s\" label_after=\"%s\" fuse_label=\"%s\""),
			D.bLastClicked ? 1 : 0, *D.PendingBefore, *SourceAfter, *FuseAfter));
		D.RecipeTourPage = 0;
		D.bRecipeGoalSelected = false;
		D.bRecipeReturning = false;
		D.RecipeShots = 0;
		D.At = Now + 0.45;
		D.Stage = 20;
		return;
	}
	case 20:
	{
		if (Now < D.At) return;
		if (!HudWidget.IsValid()) { FailProof(TEXT("fusion_recipe_panel_missing")); D.Stage = 100; D.At = Now + 0.5; return; }
		const int32 Count = HudWidget->GetMobileRecipeCount();
		const int32 ActualPage = HudWidget->GetMobileRecipePage();
		if (Count < 2 || ActualPage != D.RecipeTourPage)
		{
			FailProof(FString::Printf(TEXT("fusion_recipe_page_desync expected=%d actual=%d count=%d"), D.RecipeTourPage, ActualPage, Count));
		}
		WS2HudLayout::FSnapshotRect PanelRect;
		const bool bPanel = MobileStateVisibleRect(HudWidget->GetMobileProofRecipePanel(), TEXT("recipes"), PanelRect);
		FString Formula, Description;
		int32 FormulaFits = 0, FormulaInside = 0, DescriptionFits = 0, DescriptionInside = 0;
		TArray<TPair<FString, TSharedPtr<STextBlock>>> RecipeTexts;
		HudWidget->GetMobileProofRecipeTexts(RecipeTexts);
		for (const TPair<FString, TSharedPtr<STextBlock>>& Pair : RecipeTexts)
		{
			const TSharedPtr<STextBlock>& Block = Pair.Value;
			if (!Block.IsValid() || !Block->GetVisibility().IsVisible()) continue;
			const FGeometry Geo = Block->GetTickSpaceGeometry();
			const FVector2D Pos = Geo.GetAbsolutePositionAtCoordinates(FVector2D(0.0, 0.0));
			const FVector2D Size = Geo.GetAbsoluteSize();
			const FVector2D Desired = Block->GetDesiredSize() * Geo.GetAccumulatedLayoutTransform().GetScale();
			const int32 bFit = ReleaseDesiredFits(Size, Desired) ? 1 : 0;
			const int32 bIn = bPanel && Size.X > 1.f && Size.Y > 1.f
				&& Pos.X >= PanelRect.X - 1.5f && Pos.Y >= PanelRect.Y - 1.5f
				&& Pos.X + Size.X <= PanelRect.X + PanelRect.W + 1.5f
				&& Pos.Y + Size.Y <= PanelRect.Y + PanelRect.H + 1.5f ? 1 : 0;
			const FString Text = Block->GetText().ToString().TrimStartAndEnd();
			if (Pair.Key == TEXT("recipe_formula")) { Formula = Text; FormulaFits = bFit; FormulaInside = bIn; }
			else if (Pair.Key == TEXT("recipe_description")) { Description = Text; DescriptionFits = bFit; DescriptionInside = bIn; }
		}
		const bool bComplete = !Formula.IsEmpty() && !Description.IsEmpty()
			&& !Formula.Contains(TEXT("\u2026")) && !Description.Contains(TEXT("\u2026"))
			&& FormulaFits == 1 && FormulaInside == 1 && DescriptionFits == 1 && DescriptionInside == 1;
		if (!bComplete) FailProof(FString::Printf(TEXT("fusion_recipe_text_clipped page=%d name=\"%s\""), D.RecipeTourPage + 1, *HudWidget->GetMobileRecipeNameForPage(D.RecipeTourPage)));
		const FString RecipeLine = FString::Printf(
			TEXT("MOBILE UI STATE PROOF recipe_page state=fusion page=%d/%d name=\"%s\" formula=\"%s\" description=\"%s\" formulaFits=%d formulaInside=%d descriptionFits=%d descriptionInside=%d clipped=%d"),
			D.RecipeTourPage + 1, Count, *HudWidget->GetMobileRecipeNameForPage(D.RecipeTourPage).ReplaceCharWithEscapedChar(),
			*Formula.ReplaceCharWithEscapedChar(), *Description.ReplaceCharWithEscapedChar(),
			FormulaFits, FormulaInside, DescriptionFits, DescriptionInside, bComplete ? 0 : 1);
		D.Log.Add(RecipeLine);
		ReleaseUiTrace(RecipeLine);
		const FString RelShot = FString::Printf(TEXT("fusion_recipes/recipe_%d.png"), D.RecipeTourPage + 1);
		D.ShotPath = FPaths::Combine(Dir, RelShot);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(D.ShotPath), true);
		if (!RequestReleaseShot(D.ShotPath, *FString::Printf(TEXT("fusion-recipe-%d"), D.RecipeTourPage + 1))) FailProof(TEXT("recipe_shot_request_failed"));
		D.ShotAt = Now;
		D.Stage = 21;
		return;
	}
	case 21:
	{
		if (Now - D.ShotAt < 0.45 || FScreenshotRequest::IsScreenshotRequested() || !IFileManager::Get().FileExists(*D.ShotPath))
		{
			if (Now - D.ShotAt > 12.0)
			{
				FailProof(FString::Printf(TEXT("recipe_shot_timeout path=%s"), *D.ShotPath));
				D.Stage = 100; D.At = Now + 0.5;
			}
			return;
		}
		++D.RecipeShots;
		ReleaseUiTrace(FString::Printf(TEXT("MOBILE UI STATE PROOF recipe_shot page=%d path=%s"), D.RecipeTourPage + 1, *D.ShotPath));
		D.At = Now + 0.05;
		D.Stage = 22;
		return;
	}
	case 22:
	{
		if (Now < D.At) return;
		if (!HudWidget.IsValid()) { FailProof(TEXT("fusion_tour_missing_hud")); D.Stage = 100; D.At = Now + 0.5; return; }
		if (D.RecipeTourPage == 1 && !D.bRecipeGoalSelected)
		{
			const TSharedPtr<SButton> GoalButton = HudWidget->GetShopFusionGoalButton(0);
			D.PendingBefore = GoalButton.IsValid() ? ReleaseButtonText(GoalButton) : FString();
			D.bLastClicked = ClickReleaseButton(GoalButton, TEXT("fusion-recipe-goal"));
			D.PendingKind = TEXT("goal");
			D.bRecipeGoalSelected = true;
			D.At = Now + 0.35;
			D.Stage = 25;
			return;
		}
		const int32 Count = HudWidget->GetMobileRecipeCount();
		if (D.RecipeTourPage < Count - 1)
		{
			if (D.RecipeTourPage == 0)
			{
				WS2HudLayout::FSnapshotRect PanelRect;
				const bool bPanel = MobileStateVisibleRect(HudWidget->GetMobileProofRecipePanel(), TEXT("recipes"), PanelRect);
				const FVector2D Start(PanelRect.X + PanelRect.W * 0.40f, PanelRect.Y + PanelRect.H * 0.5f);
				const FVector2D End(Start.X - 180.f, Start.Y);
				D.PendingKind = TEXT("swipe");
				D.PendingBefore = FString::Printf(TEXT("page=%d"), HudWidget->GetMobileRecipePage() + 1);
				D.bLastClicked = bPanel && SwipeRecipeTouch(HudWidget->GetMobileProofRecipePanel(), Start, End, TEXT("fusion-recipe-swipe"));
				++D.RecipeTourPage;
				D.At = Now + 0.55;
				D.Stage = 26;
				return;
			}
			const TSharedPtr<SButton> NextButton = HudWidget->GetShopFusionNextButton();
			D.PendingKind = TEXT("next");
			D.PendingBefore = NextButton.IsValid() ? ReleaseButtonText(NextButton) : FString();
			D.bLastClicked = ClickReleaseButton(NextButton, TEXT("fusion-recipe-next"));
			++D.RecipeTourPage;
			D.At = Now + 0.35;
			D.Stage = 26;
			return;
		}
		if (D.RecipeTourPage > 1)
		{
			const TSharedPtr<SButton> PrevButton = HudWidget->GetShopFusionPrevButton();
			D.PendingKind = TEXT("prev");
			D.PendingBefore = PrevButton.IsValid() ? ReleaseButtonText(PrevButton) : FString();
			D.bLastClicked = ClickReleaseButton(PrevButton, TEXT("fusion-recipe-prev"));
			--D.RecipeTourPage;
			D.At = Now + 0.3;
			D.Stage = 27;
			return;
		}
		BeginState(TEXT("fusion"), 0.8);
		return;
	}
	case 25:
	{
		if (Now < D.At) return;
		if (!HudWidget.IsValid()) { FailProof(TEXT("fusion_goal_verify_missing")); D.Stage = 100; D.At = Now + 0.5; return; }
		const TSharedPtr<SButton> GoalButton = HudWidget->GetShopFusionGoalButton(0);
		const FString After = GoalButton.IsValid() ? ReleaseButtonText(GoalButton) : FString();
		const FString GoalId = HudWidget->GetMobileFusionGoalId();
		const FString RecipeName = HudWidget->GetMobileRecipeNameForPage(1);
		if (!D.bLastClicked || !After.Contains(TEXT("ZIEL LÖSEN")) || GoalId.IsEmpty())
		{
			FailProof(FString::Printf(TEXT("fusion_goal_click_failed clicked=%d before=\"%s\" after=\"%s\" goal=\"%s\""),
				D.bLastClicked ? 1 : 0, *D.PendingBefore, *After, *GoalId));
		}
		LogAction(FString::Printf(TEXT("state=fusion name=fusion_recipe_goal page=2 recipe=\"%s\" clicked=%d label_before=\"%s\" label_after=\"%s\" goal=\"%s\""),
			*RecipeName.ReplaceCharWithEscapedChar(), D.bLastClicked ? 1 : 0, *D.PendingBefore, *After, *GoalId));
		D.At = Now + 0.1;
		D.Stage = 22;
		return;
	}
	case 26:
	{
		if (Now < D.At) return;
		if (!HudWidget.IsValid()) { FailProof(TEXT("fusion_nav_verify_missing")); D.Stage = 100; D.At = Now + 0.5; return; }
		const int32 Actual = HudWidget->GetMobileRecipePage();
		if (Actual != D.RecipeTourPage)
		{
			FailProof(FString::Printf(TEXT("fusion_recipe_navigation_failed kind=%s expected=%d actual=%d"), *D.PendingKind, D.RecipeTourPage, Actual));
		}
		if (D.PendingKind == TEXT("swipe"))
		{
			// handled reflects the measured page change; inside reflects the touch bounds.
			const bool bPageChanged = Actual != 0;
			LogAction(FString::Printf(TEXT("state=fusion name=fusion_recipe_swipe side=left handled=%d inside=%d page_before=\"%s\" page_after=%d dx=-180"),
				bPageChanged ? 1 : 0, D.bLastClicked ? 1 : 0, *D.PendingBefore, Actual + 1));
		}
		else
		{
			LogAction(FString::Printf(TEXT("state=fusion name=fusion_recipe_%s clicked=%d label_before=\"%s\" page_after=%d"),
				*D.PendingKind, D.bLastClicked ? 1 : 0, *D.PendingBefore, Actual + 1));
		}
		D.At = Now;
		D.Stage = 20;
		return;
	}
	case 27:
	{
		if (Now < D.At) return;
		if (!HudWidget.IsValid()) { FailProof(TEXT("fusion_prev_verify_missing")); D.Stage = 100; D.At = Now + 0.5; return; }
		const int32 Actual = HudWidget->GetMobileRecipePage();
		if (Actual != D.RecipeTourPage)
		{
			FailProof(FString::Printf(TEXT("fusion_recipe_prev_failed expected=%d actual=%d"), D.RecipeTourPage, Actual));
		}
		LogAction(FString::Printf(TEXT("state=fusion name=fusion_recipe_prev clicked=%d label_before=\"%s\" page_after=%d"),
			D.bLastClicked ? 1 : 0, *D.PendingBefore, Actual + 1));
		if (D.RecipeTourPage > 1)
		{
			const TSharedPtr<SButton> PrevButton = HudWidget->GetShopFusionPrevButton();
			D.PendingKind = TEXT("prev");
			D.PendingBefore = PrevButton.IsValid() ? ReleaseButtonText(PrevButton) : FString();
			D.bLastClicked = ClickReleaseButton(PrevButton, TEXT("fusion-recipe-prev"));
			--D.RecipeTourPage;
			D.At = Now + 0.3;
			D.Stage = 27;
			return;
		}
		if (HudWidget->GetMobileFusionGoalId().IsEmpty()) FailProof(TEXT("fusion_goal_lost_on_return"));
		BeginState(TEXT("fusion"), 0.8);
		return;
	}
	case 100:
	{
		if (Now < D.At || FScreenshotRequest::IsScreenshotRequested()) return;
		WriteLog();
		D.Stage = 101;
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		return;
	}
	default:
		return;
	}
}
#else
void AWS2PlayerController::TickMobileHudStateProof()
{
}
#endif
