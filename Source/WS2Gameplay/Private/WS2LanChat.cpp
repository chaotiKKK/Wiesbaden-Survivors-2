#include "WS2PlayerController.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerInput.h"
#include "Misc/DateTime.h"
#include "Styling/CoreStyle.h"
#include "SWS2FocusButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "WS2GameState.h"
#include "WS2Hud.h"
#include "WS2InterfaceStyle.h"
#include "WS2LanChatRules.h"
#include "WS2PlayerState.h"

namespace
{
	constexpr double PreviewSeconds = 9.0;
	const FLinearColor PanelColor(0.015f, 0.075f, 0.105f, 0.96f);
}

bool AWS2PlayerController::IsLanChatAvailable() const
{
#if !UE_BUILD_SHIPPING
	// Proof-only: render the real floating touch Chat overlay in the offline
	// mobile-state run so the footer/"Fertig" clearance is measured live.
	if (bMobileUiProofChat)
	{
		return true;
	}
#endif
	return GetNetMode() != NM_Standalone && !bLanDeparturePending && !bLeavingFinishedRun
		&& GetWorld() && GetWorld()->GetGameState<AWS2GameState>()
		&& (HasAuthority() || HasLiveServerLink());
}

void AWS2PlayerController::UpdateLanChat(const AWS2GameState* NetState)
{
#if !UE_BUILD_SHIPPING
	const bool bProofTouch = bMobileUiProofChat;
#else
	const bool bProofTouch = false;
#endif
	const bool bChatTouch = PLATFORM_ANDROID != 0 || bProofTouch;
	if (HudWidget.IsValid())
	{
		// Touch co-op always offers the floating chat button. The HUD footer
		// keeps its right end clear so "Fertig" stays fully visible and tappable.
		HudWidget->SetLanChatCornerVisible(bChatTouch && !PauseWidget.IsValid() && IsLanChatAvailable()
			&& NetState && !bLanChatOpen);
	}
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

	const bool bTouch = PLATFORM_ANDROID != 0 || bProofTouch;
	const float TextSize = bTouch ? 26.f : 17.f;
	const float ButtonHeight = bTouch ? 66.f : 37.f;
	const FMargin ButtonPadding(bTouch ? 16.f : 9.f, 3.f);
	const auto Font = [TextSize] { return WS2InterfaceStyle::Font(TextSize); };
	const auto StackedButton = [ButtonHeight, ButtonPadding, Font](const TCHAR* Label, FOnClicked Action)
	{
		return SNew(SBox).MinDesiredHeight(ButtonHeight)
		[
			SNew(SWS2FocusButton)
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
					&& !(HudState.IsValid() && HudState->bShopOpen)
					? EVisibility::HitTestInvisible : EVisibility::Collapsed;
			})
			[
				SNew(STextBlock).Text_Lambda([this] { return LanChatLatest; }).AutoWrapText(true)
				.WrapTextAt(bTouch ? 520.f : 420.f).Font_Lambda(Font).ColorAndOpacity(WS2InterfaceStyle::Text)
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(18.f)
		[
			SNew(SBox).WidthOverride_Lambda([bTouch]()
			{
				float MaxWidth = bTouch ? 650.f : 510.f;
				if (GEngine && GEngine->GameViewport)
				{
					FVector2D ViewportSize(0.f, 0.f);
					GEngine->GameViewport->GetViewportSize(ViewportSize);
					if (ViewportSize.X > 0.f)
					{
						MaxWidth = FMath::Min(MaxWidth, ViewportSize.X * (bTouch ? 0.92f : 0.85f));
					}
				}
				return FOptionalSize(MaxWidth);
			})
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
							.ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll)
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

TSharedRef<SWidget> AWS2PlayerController::MakeLobbyChatPanel(bool bTouch)
{
	const float FontSize = bTouch ? 26.f : 17.f;
	const float ButtonHeight = bTouch ? 64.f : 38.f;
	const FMargin ButtonPadding(bTouch ? 16.f : 9.f, 3.f);
	const auto Font = [FontSize] { return WS2InterfaceStyle::Font(FontSize); };

	// The field is a member, so a late click or Enter always finds the live
	// widget instead of a null copy taken before SAssignNew ran.
	const auto Submit = [this]()
	{
		if (!LobbyChatInput.IsValid())
		{
			return;
		}
		if (SubmitLanChatText(LobbyChatInput->GetText().ToString()))
		{
			LobbyChatInput->SetText(FText::GetEmpty());
		}
	};
	const auto ActionButton = [ButtonHeight, ButtonPadding, Font](const TCHAR* Label, FOnClicked ClickHandler)
	{
		return SNew(SBox).MinDesiredHeight(ButtonHeight)
		[
			SNew(SWS2FocusButton)
			.ButtonStyle(&WS2InterfaceStyle::Button())
			.ContentPadding(ButtonPadding)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.OnClicked(MoveTemp(ClickHandler))
			[
				SNew(STextBlock).Text(FText::FromString(Label)).Font_Lambda(Font)
			]
		];
	};

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 0.f)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(PanelColor)
			.Padding(bTouch ? FMargin(16.f, 12.f) : FMargin(12.f, 9.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("CHATVERLAUF")))
						.Font_Lambda([FontSize] { return WS2InterfaceStyle::Font(FontSize); })
						.ColorAndOpacity(WS2InterfaceStyle::Accent)
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						ActionButton(TEXT("ANFANG"), FOnClicked::CreateWeakLambda(this, [this]
						{
							if (LobbyChatScroll.IsValid())
							{
								LobbyChatScroll->ScrollToStart();
							}
							return FReply::Handled();
						}))
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)
					[
						ActionButton(TEXT("AKTUELL"), FOnClicked::CreateWeakLambda(this, [this]
						{
							if (LobbyChatScroll.IsValid())
							{
								LobbyChatScroll->ScrollToEnd();
							}
							return FReply::Handled();
						}))
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).HeightOverride(bTouch ? 250.f : 180.f)
					[
						SAssignNew(LobbyChatScroll, SScrollBox)
						.ScrollWhenFocusChanges(EScrollWhenFocusChanges::AnimatedScroll)
						.NavigationDestination(EDescendantScrollDestination::Center)
						+ SScrollBox::Slot()
						[
							SNew(STextBlock)
							.Text_Lambda([this]()
							{
								return LanChatHistory.Num() == 0
									? FText::FromString(TEXT("Noch keine Nachrichten. Der Verlauf bleibt beim Menüwechsel erhalten."))
									: LanChatTranscript;
							})
							.AutoWrapText(true)
							.Font_Lambda(Font)
							.ColorAndOpacity(WS2InterfaceStyle::Text)
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						SAssignNew(LobbyChatInput, SEditableTextBox)
						.HintText(FText::FromString(TEXT("Nachricht an die Lobby")))
						.Font_Lambda(Font)
						.ClearKeyboardFocusOnCommit(false)
						.VirtualKeyboardTrigger(EVirtualKeyboardTrigger::OnAllFocusEvents)
						.OnTextCommitted_Lambda([Submit](const FText&, ETextCommit::Type Commit)
						{
							if (Commit == ETextCommit::OnEnter)
							{
								Submit();
							}
						})
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f, 0.f, 0.f)
					[
						ActionButton(TEXT("SENDEN"), FOnClicked::CreateWeakLambda(this, [Submit]
						{
							Submit();
							return FReply::Handled();
						}))
					]
				]
			]
		];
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
	if (HudWidget.IsValid())
	{
		HudWidget->SetLanChatCornerVisible(false);
	}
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
	if (!bLanChatOpen || !LanChatInput.IsValid())
	{
		return;
	}
	// Preserve rate-limited or empty input instead of discarding it.
	if (SubmitLanChatText(LanChatInput->GetText().ToString()))
	{
		LanChatInput->SetText(FText::GetEmpty());
		if (!bMenuVisible)
		{
			CloseLanChat();
		}
	}
}

bool AWS2PlayerController::SubmitLanChatText(const FString& Raw)
{
	if (!IsLanChatAvailable())
	{
		return false;
	}
	const double Now = FPlatformTime::Seconds();
	if (!WS2LanChat::MaySend(Now, LanChatLastSentAt))
	{
		// Rate-limited: keep the draft so the user can resend.
		return false;
	}
	const FString Text = WS2LanChat::CleanText(Raw);
	if (Text.IsEmpty())
	{
		return false;
	}
	LanChatLastSentAt = Now;
	ServerSendLanChat(Text);
	return true;
}

void AWS2PlayerController::ReplayLanChatTo(AWS2PlayerController* Recipient)
{
	if (!HasAuthority() || !IsValid(Recipient) || Recipient == this) { return; }
	for (const WS2LanChat::FLine& Line : LanChatHistory)
	{
		Recipient->ClientReceiveLanChat(Line.Sender, Line.Text);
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
	FString Sender = WS2LanChat::CleanText(SenderState->GetPlayerName(), WS2LanChat::MaxSenderLength);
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
	if (Text.IsEmpty())
	{
		return;
	}
	const FString Time = FDateTime::Now().ToString(TEXT("%H:%M"));
	WS2LanChat::Append(LanChatHistory, Sender, Text, Time);
	LanChatTranscript = FText::FromString(WS2LanChat::FormatHistory(LanChatHistory));
	LanChatLatest = FText::FromString(WS2LanChat::FormatLine(LanChatHistory.Last()));
	LanChatLastReceivedAt = FPlatformTime::Seconds();
	// Only force scroll-to-end when the user is already at the bottom; otherwise
	// keep the current reading position so history stays readable.
	const bool bLanAtBottom = !LanChatScroll.IsValid() || LanChatScroll->GetScrollOffset() >= LanChatScroll->GetScrollOffsetOfEnd() - 4.f;
	if (bLanChatOpen && LanChatScroll.IsValid() && bLanAtBottom)
	{
		LanChatScroll->ScrollToEnd();
	}
	const bool bLobbyAtBottom = !LobbyChatScroll.IsValid() || LobbyChatScroll->GetScrollOffset() >= LobbyChatScroll->GetScrollOffsetOfEnd() - 4.f;
	if (LobbyChatScroll.IsValid() && bLobbyAtBottom)
	{
		LobbyChatScroll->ScrollToEnd();
	}
}
