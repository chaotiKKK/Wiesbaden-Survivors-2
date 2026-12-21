#include "WS2LobbyMiniGame.h"

#include "HAL/PlatformTime.h"
#include "Styling/CoreStyle.h"
#include "SWS2FocusButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "WS2InterfaceStyle.h"

void SWS2LobbyMiniGame::Construct(const FArguments& InArgs)
{
	bTouchLayout = InArgs._TouchLayout;
	Board = MakeShared<WS2LobbyMiniGame::FBoard>();
	Board->Reset(WS2LobbyMiniGame::ShuffledDeck(static_cast<uint32>(FPlatformTime::Cycles())));

	const float CardSize = bTouchLayout ? 104.f : 70.f;
	const float CaptionSize = bTouchLayout ? 25.f : 16.f;

	TSharedRef<SVerticalBox> Cards = SNew(SVerticalBox);
	for (int32 Row = 0; Row < 2; ++Row)
	{
		TSharedRef<SHorizontalBox> RowBox = SNew(SHorizontalBox);
		for (int32 Column = 0; Column < 3; ++Column)
		{
			const int32 Index = Row * 3 + Column;
			RowBox->AddSlot().AutoWidth().Padding(Column == 0 ? 0.f : 6.f, Row == 0 ? 0.f : 6.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(CardSize).HeightOverride(CardSize)
				[ MakeCard(Index) ]
			];
		}
		Cards->AddSlot().AutoHeight().HAlign(HAlign_Left)[ RowBox ];
	}

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("WARTEZEIT · KURPARK-MEMORY")))
			.Font_Lambda([CaptionSize] { return WS2InterfaceStyle::Font(CaptionSize); })
			.ColorAndOpacity(WS2InterfaceStyle::Accent)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Optional, ohne Vorteil. Start und Chat laufen weiter. Paare: Rathaus, Brunnen und Rad.")))
			.Font_Lambda([CaptionSize] { return WS2InterfaceStyle::Font(CaptionSize * 0.86f, false, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Muted)
			.AutoWrapText(true)
			.WrapTextAt(bTouchLayout ? 640.f : 460.f)
		]
		+ SVerticalBox::Slot().AutoHeight()[ Cards ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			MakeStatusRow()
		]
	];
}

TSharedRef<SWidget> SWS2LobbyMiniGame::MakeCard(int32 Index)
{
	const float GlyphSize = bTouchLayout ? 46.f : 30.f;
	return SNew(SWS2FocusButton)
		.ButtonStyle(&WS2InterfaceStyle::Button())
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(0.f))
		.IsFocusable(true)
		.OnClicked_Lambda([this, Index]()
		{
			if (Board.IsValid())
			{
				Board->Flip(Index);
			}
			return FReply::Handled();
		})
		[
			SNew(SScaleBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
			[
				SNew(STextBlock)
				.Text_Lambda([this, Index]()
				{
					if (!Board.IsValid() || !Board->IsFaceUp(Index))
					{
						return FText::FromString(TEXT("?"));
					}
					return FText::FromString(WS2LobbyMiniGame::SymbolLabel(Board->Cards[Index]));
				})
				.Justification(ETextJustify::Center)
				.Font_Lambda([GlyphSize] { return WS2InterfaceStyle::Font(GlyphSize * 0.62f); })
				.ColorAndOpacity_Lambda([this, Index]()
				{
					if (Board.IsValid() && Board->Matched.IsValidIndex(Index) && Board->Matched[Index])
					{
						return FLinearColor(0.55f, 1.f, 0.72f);
					}
					return FLinearColor::White;
				})
			]
		];
}

TSharedRef<SWidget> SWS2LobbyMiniGame::MakeStatusRow() const
{
	const float CaptionSize = bTouchLayout ? 24.f : 15.f;
	TWeakPtr<WS2LobbyMiniGame::FBoard> WeakBoard = Board;
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text_Lambda([WeakBoard]()
			{
				const TSharedPtr<WS2LobbyMiniGame::FBoard> State = WeakBoard.Pin();
				if (!State.IsValid())
				{
					return FText::GetEmpty();
				}
				if (State->IsSolved())
				{
					return FText::FromString(FString::Printf(TEXT("Gelöst in %d Zügen. Gut gemacht."), State->Moves));
				}
				return FText::FromString(FString::Printf(TEXT("Züge %d  ·  Paare %d / %d"),
					State->Moves, State->MatchedPairs, WS2LobbyMiniGame::PairCount));
			})
			.Font_Lambda([CaptionSize] { return WS2InterfaceStyle::Font(CaptionSize, false, false); })
			.ColorAndOpacity(WS2InterfaceStyle::Muted)
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).MinDesiredHeight(bTouchLayout ? 62.f : 38.f)
			[
				SNew(SWS2FocusButton)
				.ButtonStyle(&WS2InterfaceStyle::Button())
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.ContentPadding(bTouchLayout ? FMargin(18.f, 10.f) : FMargin(10.f, 5.f))
				.OnClicked_Lambda([this]()
				{
					if (Board.IsValid())
					{
						Board->Reset(WS2LobbyMiniGame::ShuffledDeck(static_cast<uint32>(FPlatformTime::Cycles())));
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("NEU MISCHEN")))
					.Font_Lambda([CaptionSize] { return WS2InterfaceStyle::Font(CaptionSize); })
				]
			]
		];
}
