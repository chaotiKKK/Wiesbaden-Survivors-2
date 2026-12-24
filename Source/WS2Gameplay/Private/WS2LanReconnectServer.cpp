#include "WS2GameMode.h"
#include "WS2ProofCompat.h"

#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/Parse.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerController.h"
#include "WS2PlayerPawn.h"
#include "WS2PlayerState.h"
#include "WS2SaveGame.h"

#if defined(WS2_WITH_RECONNECT_CSPRNG)
THIRD_PARTY_INCLUDES_START
// OpenSSL's legacy UI typedef collides with Unreal's UI namespace.
#pragma push_macro("UI")
#undef UI
#define UI WS2OpenSSLUI
#include <openssl/rand.h>
#pragma pop_macro("UI")
THIRD_PARTY_INCLUDES_END
#endif

namespace
{
	constexpr double ParkedLifetime = 60.0;
	constexpr int32 MaximumParkedPlayers = 16;
	constexpr int32 CredentialBytes = 16;
	constexpr int32 CredentialHexLength = 2 * CredentialBytes;

	bool IsCanonicalCredential(const FString& Token)
	{
		if (Token.Len() != CredentialHexLength) return false;
		for (const TCHAR Char : Token)
		{
			if (!(Char >= '0' && Char <= '9') && !(Char >= 'A' && Char <= 'F')) return false;
		}
		return true;
	}

	FString CreateLanCredential()
	{
#if defined(WS2_WITH_RECONNECT_CSPRNG)
		uint8 Bytes[CredentialBytes];
		if (RAND_bytes(Bytes, sizeof(Bytes)) == 1) return BytesToHex(Bytes, UE_ARRAY_COUNT(Bytes));
#endif
		// A secure random source is required to issue a ticket.
		return {};
	}
}

bool AWS2GameMode::HasActiveLanReconnectRun() const
{
	return GetWorld() && !GetWorld()->bIsTearingDown && GetNetMode() == NM_ListenServer
		&& bWorldReady && bRunStarted && !HasFinishedRun() && SoloRunId.IsValid();
}

void AWS2GameMode::IssueLanReconnectCredential(APlayerController* Controller)
{
	AWS2PlayerController* Remote = Cast<AWS2PlayerController>(Controller);
	if (!HasActiveLanReconnectRun() || !IsValid(Remote) || Remote->IsLocalController()
		|| !Remote->GetNetConnection() || !GetPlayerPawnFor(Remote)) return;

	const FString Token = CreateLanCredential();
	if (Token.IsEmpty() || ParkedLanReconnectPlayers.Contains(Token) || ActiveLanReconnectCredentials.FindKey(Token)) return;

	// This owner RPC keeps the ticket out of travel URLs, logs and saves.
	// The existing LAN net driver does not encrypt this transport.
	ActiveLanReconnectCredentials.Add(TWeakObjectPtr<APlayerController>(Remote), Token);
	Remote->ClientReceiveReconnectCredential(SoloRunId, Token);
}

bool AWS2GameMode::TryParkLanReconnectPawn(AWS2PlayerController* Controller)
{
	if (!HasActiveLanReconnectRun() || !IsValid(Controller)
		|| ParkedLanReconnectPlayers.Num() >= MaximumParkedPlayers) return false;

	const TWeakObjectPtr<APlayerController> PlayerKey(Controller);
	const AWS2PlayerState* PS = Controller->GetPlayerState<AWS2PlayerState>();
	AWS2PlayerPawn* Pawn = GetPlayerPawnFor(Controller);
	FString Token;
	if (!PS || !IsValid(Pawn) || Controller->GetPawn() != Pawn || !PlayerPawns.Contains(Pawn)
		|| !ActiveLanReconnectCredentials.RemoveAndCopyValue(PlayerKey, Token)) return false;

	FParkedLanPlayer Seat;
	Seat.Pawn = Pawn;
	Seat.RunId = SoloRunId;
	Seat.Slot = PS->Slot;
	Seat.ExpiresAt = FPlatformTime::Seconds() + ParkedLifetime;
	Seat.MerchantPhase = CurrentMerchantPhase;
	Seat.bHasMerchant = bShopOpen && !bLevelUpShop && PersonalShops.RemoveAndCopyValue(Pawn, Seat.Merchant);
	if (!Seat.bHasMerchant) PersonalShops.Remove(Pawn);
	if (const double* ReviveAt = PlayerRespawnTimers.Find(Pawn))
	{
		Seat.ReviveSecondsLeft = FMath::Max(0.0, *ReviveAt - GetWorld()->GetTimeSeconds());
	}
	PlayerRespawnTimers.Remove(Pawn);
	RewardQueue.Remove(TWeakObjectPtr<AWS2PlayerPawn>(Pawn));
	ControllerPawns.Remove(Controller);
	PlayerPawns.Remove(Pawn);
	if (Crowd) Crowd->RemovePlayer(Pawn);
	if (PlayerPawn == Pawn) PlayerPawn = PlayerPawns.IsEmpty() ? nullptr : PlayerPawns[0];

	Pawn->SetLanReconnectParked(true);
	Controller->UnPossess();
	TraceLanReconnect(TEXT("PARKED"), Pawn, Seat.Slot);
	ParkedLanReconnectPlayers.Add(MoveTemp(Token), MoveTemp(Seat));
	return true;
}

void AWS2GameMode::ResolveLanReconnectAsFresh(AWS2PlayerController* Controller, const TCHAR* Reason)
{
	if (!IsValid(Controller)) return;
	PendingLanReconnectClaims.Remove(TWeakObjectPtr<APlayerController>(Controller));
	TraceLanReconnect(TEXT("REJECTED"), nullptr, INDEX_NONE, Reason);
	Controller->ClientReconnectClaimResult(false);
	EnsurePlayerForController(Controller);
}

void AWS2GameMode::ClaimLanReconnect(AWS2PlayerController* Controller, const FGuid& RunId, const FString& Token)
{
	if (!IsValid(Controller) || Controller->IsLocalController() || Controller->GetPawn()) return;
	const double* Deadline = PendingLanReconnectClaims.Find(TWeakObjectPtr<APlayerController>(Controller));
	if (!Deadline || *Deadline <= 0.0) return;

	const double Now = FPlatformTime::Seconds();
	if (!HasActiveLanReconnectRun() || Now >= *Deadline || RunId != SoloRunId || !IsCanonicalCredential(Token))
	{
		ResolveLanReconnectAsFresh(Controller, TEXT("claim_unavailable"));
		return;
	}
	const FParkedLanPlayer* Parked = ParkedLanReconnectPlayers.Find(Token);
	AWS2PlayerPawn* Pawn = Parked ? Parked->Pawn.Get() : nullptr;
	AWS2PlayerState* PS = Controller->GetPlayerState<AWS2PlayerState>();
	if (!Parked || Parked->RunId != SoloRunId || Now >= Parked->ExpiresAt || !PS || PS->IsOnlyASpectator() || !IsValid(Pawn)
		|| Pawn->GetController() || PlayerPawns.Contains(Pawn) || !IsValid(Arena))
	{
		ResolveLanReconnectAsFresh(Controller, TEXT("seat_unavailable"));
		return;
	}

	FParkedLanPlayer Seat;
	ParkedLanReconnectPlayers.RemoveAndCopyValue(Token, Seat);
	PendingLanReconnectClaims.Remove(TWeakObjectPtr<APlayerController>(Controller));
	Controller->Possess(Pawn);
	if (!IsValid(Pawn) || Controller->GetPawn() != Pawn || Pawn->GetController() != Controller)
	{
		if (IsValid(Pawn))
		{
			if (Controller->GetPawn() == Pawn) Controller->UnPossess();
			if (Pawn->GetController() == Controller) Pawn->UnPossessed();
			Pawn->SetActorTickEnabled(false);
			ParkedLanReconnectPlayers.Add(Token, MoveTemp(Seat));
		}
		else PersonalMaterialBalances.Remove(TWeakObjectPtr<const AWS2PlayerPawn>(Seat.Pawn));
		ResolveLanReconnectAsFresh(Controller, TEXT("possession_failed"));
		return;
	}

	// A moving wall may have overtaken the saved position while it was vacant.
	const FVector2D OriginalPosition = Pawn->GetArenaPos();
	FVector2D Position = Arena->ClampToBounds(OriginalPosition, Pawn->GetRadius());
	Arena->ResolveCircle(Position, Pawn->GetRadius());
	if (!Position.Equals(OriginalPosition))
	{
		Pawn->SetActorLocation(FVector(Arena->ArenaToWorld(Position), Pawn->GetActorLocation().Z),
			false, nullptr, ETeleportType::TeleportPhysics);
	}
	PS->Slot = Seat.Slot;
	PS->HeroId = Pawn->HeroId;
	PS->HeroName = Pawn->GetHeroName();
	ControllerPawns.Add(Controller, Pawn);
	PlayerPawns.Add(Pawn);
	if (Crowd) Crowd->AddPlayer(Pawn);
	if (Pawn->bDown && Seat.ReviveSecondsLeft >= 0.0)
	{
		PlayerRespawnTimers.Add(Pawn, GetWorld()->GetTimeSeconds() + Seat.ReviveSecondsLeft);
	}
	Pawn->SetLanReconnectParked(false);
	if (bShopOpen && !bLevelUpShop && Seat.bHasMerchant && Seat.MerchantPhase == CurrentMerchantPhase)
	{
		Seat.Merchant.Revision = ++ShopRevisionCounter;
		for (FWS2ShopOffer& Offer : Seat.Merchant.Offers) Offer.Revision = Seat.Merchant.Revision;
		PersonalShops.Add(Pawn, MoveTemp(Seat.Merchant));
	}
	else AddMerchantParticipant(Pawn);

	TraceLanReconnect(TEXT("RESTORED"), Pawn, Seat.Slot);
	Controller->ClientReconnectClaimResult(true);
	IssueLanReconnectCredential(Controller);
	UpdateNetState();
}

void AWS2GameMode::AbandonLanReconnect(AWS2PlayerController* Controller)
{
	if (!IsValid(Controller) || Controller->IsLocalController()) return;
	const TWeakObjectPtr<APlayerController> PlayerKey(Controller);
	ActiveLanReconnectCredentials.Remove(PlayerKey);
	PendingLanReconnectClaims.Remove(PlayerKey);
	Controller->ClientAcknowledgeReconnectAbandon();
}

void AWS2GameMode::TickLanReconnect(double Now)
{
	const bool bActive = HasActiveLanReconnectRun();
	if (!bActive) ActiveLanReconnectCredentials.Reset();
	for (auto It = ParkedLanReconnectPlayers.CreateIterator(); It; ++It)
	{
		FParkedLanPlayer& Seat = It.Value();
		if (bActive && Seat.RunId == SoloRunId && Now < Seat.ExpiresAt && Seat.Pawn.IsValid()) continue;
		PersonalMaterialBalances.Remove(TWeakObjectPtr<const AWS2PlayerPawn>(Seat.Pawn));
		if (AWS2PlayerPawn* Pawn = Seat.Pawn.Get())
		{
			Pawn->Destroy();
		}
		It.RemoveCurrent();
	}

	TArray<TWeakObjectPtr<APlayerController>, TInlineAllocator<4>> ExpiredClaims;
	for (const auto& Entry : PendingLanReconnectClaims)
	{
		if (!Entry.Key.IsValid() || !bActive || (Entry.Value > 0.0 && Now >= Entry.Value)) ExpiredClaims.Add(Entry.Key);
	}
	for (const TWeakObjectPtr<APlayerController>& PlayerKey : ExpiredClaims)
	{
		if (AWS2PlayerController* Controller = Cast<AWS2PlayerController>(PlayerKey.Get()))
		{
			ResolveLanReconnectAsFresh(Controller, TEXT("claim_timeout"));
		}
		else PendingLanReconnectClaims.Remove(PlayerKey);
	}
}

void AWS2GameMode::TraceLanReconnect(const TCHAR* Event, const AWS2PlayerPawn* Pawn, int32 Slot, const TCHAR* Reason) const
{
	if (!WS2_PROOF_FLAG("ws2reconnectstateproof")) return;
	if (!IsValid(Pawn))
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("LAN RECONNECT %s run=%s reason=%s"),
			Event, *SoloRunId.ToString(EGuidFormats::Digits), Reason));
		return;
	}

	FWS2SoloPawnCheckpoint TracePawn;
	Pawn->CaptureSoloCheckpoint(TracePawn);
	FString Inventory;
	int32 Weapons = 0;
	for (const FWS2SoloWeaponCheckpoint& Weapon : TracePawn.Weapons)
	{
		Weapons += !Weapon.Id.IsEmpty() ? 1 : 0;
		Inventory += FString::Printf(TEXT("%s/%d;"), *Weapon.Id, Weapon.Tier);
	}
	WS2PackageTrace::Write(FString::Printf(
		TEXT("LAN RECONNECT %s run=%s slot=%d pawn=%s wallet=%d hp=%.3f cumtaken=%.1f wavetaken=%.1f weapons=%d wave=%d loadout=%08x"),
		Event, *SoloRunId.ToString(EGuidFormats::Digits), Slot, *GetNameSafe(Pawn), GetMaterialBalance(Pawn),
		Pawn->Hp, Pawn->GetTotalDamageTaken(), Pawn->GetWaveDamageTakenTotal(), Weapons, State.Wave, FCrc::StrCrc32(*Inventory)));
}

void AWS2PlayerController::PawnLeavingGame()
{
	AWS2GameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;
	if (!Mode || !Mode->TryParkLanReconnectPawn(this)) Super::PawnLeavingGame();
}

void AWS2PlayerController::ServerClaimReconnect_Implementation(FGuid RunId, const FString& Token)
{
	if (AWS2GameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		Mode->ClaimLanReconnect(this, RunId, Token);
	}
}

void AWS2PlayerController::ServerAbandonReconnect_Implementation()
{
	if (AWS2GameMode* Mode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr)
	{
		Mode->AbandonLanReconnect(this);
	}
}
