#include "WS2PlayerController.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerInput.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "WS2GameState.h"
#include "WS2InterfaceStyle.h"
#include "WS2LanChatRules.h"
#include "WS2PlayerState.h"

namespace
{
	constexpr int32 HistoryLength = 32;
	constexpr double PreviewSeconds = 9.0;
	const FLinearColor PanelColor(0.015f, 0.075f, 0.105f, 0.96f);
}

bool AWS2PlayerController::IsLanChatAvailable() const
{
	return GetNetMode() != NM_Standalone && !bLanDeparturePending && !bLeavingFinishedRun
		&& GetWorld() && GetWorld()->GetGameState<AWS2GameState>()
		&& (HasAuthority() || HasLiveServerLink());
}

void AWS2PlayerController::UpdateLanChat(const AWS2GameState* NetState)
{
	if (!IsLocalController() || !GEngine || !GEngine->GameViewport || !NetState || !IsLanChatAvailable())
	{
		if (IsLocalController() && GEngine && GEngine->GameViewport)
		{
			CloseLanChat();
		}
		RemoveLanChat();
		return;
	}
	if (LanChatWidget.IsValid())
	{
		return;
	}

	const bool bTouch = PLATFORM_ANDROID != 0;
	const float TextSize = bTouch ? 26.f : 17.f;
	const float ButtonHeight = bTouch ? 66.f : 37.f;
	const FMargin ButtonPadding(bTouch ? 16.f : 9.f, 3.f);
	const auto Font = [TextSize] { return WS2InterfaceStyle::Font(TextSize); };
	const auto StackedButton = [ButtonHeight, ButtonPadding, Font](const TCHAR* Label, FOnClicked Action)
	{
		return SNew(SBox).MinDesiredHeight(ButtonHeight)
		[
			SNew(SButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.ContentPadding(ButtonPadding)
			.VAlign(VAlign_Center)
			.HAlign(HAlign_Center)
			.OnClicked(MoveTemp(Action))
			[
				SNew(STextBlock).Text(FText::FromString(Label)).Font_Lambda(Font)
			]
		];
	};

	LanChatWidget = SNew(SSafeZone).Visibility(EVisibility::SelfHitTestInvisible)
	[
		SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(18.f)
		[
			SNew(SBox).Visibility_Lambda([this, bTouch]
			{
				return !bLanChatOpen && !PauseWidget.IsValid() && (bMenuVisible || bTouch)
					? EVisibility::Visible : EVisibility::Collapsed;
			})
			[
				StackedButton(TEXT("Chat"), FOnClicked::CreateWeakLambda(this, [this]
				{
					OpenLanChat();
					return FReply::Handled();
				}))
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(110.f, 0.f, 110.f, 15.f)
		[
			SNew(SBorder).BorderBackgroundColor(PanelColor).Padding(FMargin(12.f, 5.f))
			.Visibility_Lambda([this]
			{
				return !bLanChatOpen && !PauseWidget.IsValid() && LanChatLastReceivedAt >= 0.0
					&& FPlatformTime::Seconds() < LanChatLastReceivedAt + PreviewSeconds
					? EVisibility::HitTestInvisible : EVisibility::Collapsed;
			})
			[
				SNew(STextBlock).Text_Lambda([this] { return LanChatLatest; }).AutoWrapText(true)
				.WrapTextAt(bTouch ? 520.f : 420.f).Font_Lambda(Font).ColorAndOpacity(WS2InterfaceStyle::Text)
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(18.f)
		[
			SNew(SBox).WidthOverride(bTouch ? 650.f : 510.f)
			.Visibility_Lambda([this] { return bLanChatOpen ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				SNew(SBorder).BorderBackgroundColor(PanelColor).Padding(14.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("LAN-Chat"))).Font_Lambda(Font)
						.ColorAndOpacity(WS2InterfaceStyle::Accent)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
					[
						SNew(SBox).HeightOverride(bTouch ? 136.f : 180.f)
						[
							SAssignNew(LanChatScroll, SScrollBox)
							+ SScrollBox::Slot()
							[
								SNew(STextBlock).Text_Lambda([this] { return LanChatTranscript; })
								.AutoWrapText(true).Font_Lambda(Font).ColorAndOpacity(WS2InterfaceStyle::Text)
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f)
						[
							SAssignNew(LanChatInput, SEditableTextBox)
							.HintText(FText::FromString(TEXT("Nachricht schreiben")))
							.Font_Lambda(Font)
							.ClearKeyboardFocusOnCommit(false)
							.VirtualKeyboardTrigger(EVirtualKeyboardTrigger::OnAllFocusEvents)
							.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type Commit)
							{
								if (Commit == ETextCommit::OnEnter)
								{
									SendLanChat();
								}
							})
							.OnKeyDownHandler_Lambda([this](const FGeometry&, const FKeyEvent& Event)
							{
								if (Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::Android_Back)
								{
									CloseLanChat();
									return FReply::Handled();
								}
								return FReply::Unhandled();
							})
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)
						[
							StackedButton(TEXT("Senden"), FOnClicked::CreateWeakLambda(this, [this]
							{
								SendLanChat();
								return FReply::Handled();
							}))
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)
						[
							StackedButton(TEXT("Schließen"), FOnClicked::CreateWeakLambda(this, [this]
							{
								CloseLanChat();
								return FReply::Handled();
							}))
						]
					]
				]
			]
		]
	];
	GEngine->GameViewport->AddViewportWidgetContent(LanChatWidget.ToSharedRef(), 32);
}

void AWS2PlayerController::OpenLanChat()
{
	if (bLanChatOpen || !IsLocalController() || !IsLanChatAvailable() || !LanChatInput.IsValid()
		|| PauseWidget.IsValid() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	if (const ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		const int32 User = FSlateApplication::Get().GetUserIndexForController(LocalPlayer->GetControllerId());
		if (User >= 0)
		{
			LanChatPreviousFocus = FSlateApplication::Get().GetUserFocusedWidget(User);
		}
	}
	bLanChatOpen = true;
	if (PlayerInput)
	{
		PlayerInput->FlushPressedKeys();
	}
	LanChatScroll->ScrollToEnd();
	bShowMouseCursor = true;
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(LanChatInput);
	SetInputMode(Mode);
}

void AWS2PlayerController::CloseLanChat()
{
	if (!bLanChatOpen)
	{
		return;
	}
	bLanChatOpen = false;
	if (bMenuVisible)
	{
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(LanChatPreviousFocus.IsValid() ? LanChatPreviousFocus.Pin() : MenuWidget);
		SetInputMode(Mode);
	}
	else
	{
		bShowMouseCursor = false;
		SetInputMode(FInputModeGameOnly());
		bHudOverlayHasInput = false;
		UpdateHudOverlayInput();
	}
	LanChatPreviousFocus.Reset();
}

void AWS2PlayerController::RemoveLanChat()
{
	if (LanChatWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(LanChatWidget.ToSharedRef());
	}
	bLanChatOpen = false;
	LanChatPreviousFocus.Reset();
	LanChatInput.Reset();
	LanChatScroll.Reset();
	LanChatWidget.Reset();
}

void AWS2PlayerController::SendLanChat()
{
	const double Now = FPlatformTime::Seconds();
	if (!bLanChatOpen || !LanChatInput.IsValid() || !IsLanChatAvailable()
		|| !WS2LanChat::MaySend(Now, LanChatLastSentAt))
	{
		return;
	}
	const FString Text = WS2LanChat::CleanText(LanChatInput->GetText().ToString());
	if (Text.IsEmpty())
	{
		return;
	}
	LanChatLastSentAt = Now;
	ServerSendLanChat(Text);
	LanChatInput->SetText(FText::GetEmpty());
	if (!bMenuVisible)
	{
		CloseLanChat();
	}
}

void AWS2PlayerController::ServerSendLanChat_Implementation(const FString& Text)
{
	const AWS2PlayerState* SenderState = GetPlayerState<AWS2PlayerState>();
	const double Now = FPlatformTime::Seconds();
	if (!SenderState || GetNetMode() == NM_Standalone || Text.Len() > WS2LanChat::MaxTextLength
		|| !WS2LanChat::MaySend(Now, LanChatLastAcceptedAt))
	{
		return;
	}
	const FString Clean = WS2LanChat::CleanText(Text);
	if (Clean.IsEmpty())
	{
		return;
	}
	LanChatLastAcceptedAt = Now;
	FString Sender = WS2LanChat::CleanText(SenderState->GetPlayerName(), 24);
	if (Sender.IsEmpty())
	{
		Sender = FString::Printf(TEXT("Spieler %d"), FMath::Max(1, SenderState->Slot + 1));
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AWS2PlayerController* Recipient = Cast<AWS2PlayerController>(It->Get());
		if (Recipient && Recipient->GetPlayerState<AWS2PlayerState>())
		{
			Recipient->ClientReceiveLanChat(Sender, Clean);
		}
	}
}

void AWS2PlayerController::ClientReceiveLanChat_Implementation(const FString& Sender, const FString& Text)
{
	const FString Line = FString::Printf(TEXT("%s: %s"), *Sender, *Text);
	if (LanChatHistory.Num() == HistoryLength)
	{
		LanChatHistory.RemoveAt(0, EAllowShrinking::No);
	}
	LanChatHistory.Add(Line);
	LanChatTranscript = FText::FromString(FString::Join(LanChatHistory, TEXT("\n")));
	LanChatLatest = FText::FromString(Line);
	LanChatLastReceivedAt = FPlatformTime::Seconds();
	if (bLanChatOpen && LanChatScroll.IsValid())
	{
		LanChatScroll->ScrollToEnd();
	}
}
