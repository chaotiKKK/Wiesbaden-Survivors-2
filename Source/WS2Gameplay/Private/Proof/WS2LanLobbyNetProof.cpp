#include "WS2LanLobbyNetProof.h"
#include "WS2PlayerController.h"

#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "IPAddress.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "WS2GameState.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerState.h"

namespace
{
	bool bGuestRejected = false;
	bool bAttemptUnexpectedlyAllowed = false;
	bool bHostStartAccepted = false;
	void WriteLobbyProofMarker(const TCHAR* Message)
	{
		WS2PackageTrace::Write(FString::Printf(TEXT("LOBBYPROOF %s"), Message));
	}
}

bool WS2LanLobbyNetProof::IsRequested()
{
	static const bool bRequested = []
	{
		int32 Value = 0;
		return FParse::Value(FCommandLine::Get(), TEXT("ws2lobbyproof="), Value) && Value > 0;
	}();
	return bRequested;
}

void WS2LanLobbyNetProof::RecordStartAttempt(bool bLocalController, bool bAllowed)
{
	if (!IsRequested()) { return; }
	if (!bLocalController)
	{
		if (bAllowed) { bAttemptUnexpectedlyAllowed = true; WriteLobbyProofMarker(TEXT("FAIL guest_start_allowed")); }
		else { bGuestRejected = true; WriteLobbyProofMarker(TEXT("GUEST_REJECTED")); }
	}
	else if (bAllowed)
	{
		bHostStartAccepted = true;
		WriteLobbyProofMarker(TEXT("HOST_START_ACCEPTED"));
	}
	else
	{
		WriteLobbyProofMarker(TEXT("HOST_ALONE_REJECTED"));
	}
}

// Invoke after the normal Tick has processed bRunStarted and HideMenu, so the
// pass markers prove both the replicated state and the actual HUD transition.
void AWS2PlayerController::UpdateLanLobbyNetProof(const AWS2GameState* NetState)
{
	if (!WS2LanLobbyNetProof::IsRequested() || !IsLocalController() || !NetState) { return; }
	static uint8 Stage = 0;
	static double Since = 0.0;
	static bool bUserDirectoryChecked = false;
	static bool bHostBindingChecked = false;
	if (Stage == 255) { return; }
	const double Now = FPlatformTime::Seconds();
	const bool bHost = HasAuthority() && GetNetMode() == NM_ListenServer;
	const bool bClient = GetNetMode() == NM_Client;
	if (!bHost && !bClient) { return; }
	if (!bUserDirectoryChecked)
	{
		FString RequestedUserDir;
		const bool bHasUserDir = FParse::Value(FCommandLine::Get(), TEXT("UserDir="), RequestedUserDir);
		FString ActualUserDir = FPaths::ProjectUserDir();
		FPaths::NormalizeDirectoryName(RequestedUserDir);
		FPaths::NormalizeDirectoryName(ActualUserDir);
		if (!bHasUserDir || RequestedUserDir.IsEmpty() ||
			!FPaths::IsSamePath(ActualUserDir, RequestedUserDir) ||
			!FPaths::IsUnderDirectory(FPaths::ProjectSavedDir(), RequestedUserDir))
		{
			WriteLobbyProofMarker(TEXT("FAIL unsafe_userdir")); Stage = 255; return;
		}
		WS2PackageTrace::Write(FString::Printf(TEXT("LOBBYPROOF USERDIR role=%s path=%s saved=%s"),
			bHost ? TEXT("host") : TEXT("client"), *FPaths::ProjectUserDir(), *FPaths::ProjectSavedDir()));
		bUserDirectoryChecked = true;
	}
	if (bHost && !bHostBindingChecked)
	{
		UNetDriver* Driver = GetWorld() ? GetWorld()->GetNetDriver() : nullptr;
		const TSharedPtr<const FInternetAddr> Address = Driver ? Driver->GetLocalAddr() : nullptr;
		if (!Address.IsValid()) { return; }
		int32 ProofPort = 0;
		if (!FParse::Value(FCommandLine::Get(), TEXT("Port="), ProofPort) || ProofPort < 1024 || ProofPort > 65535 ||
			ProofPort == 7777 || ProofPort == 7779 || Address->ToString(false) != TEXT("127.0.0.1") ||
			Address->GetPort() != ProofPort)
		{
			WS2PackageTrace::Write(FString::Printf(TEXT("LOBBYPROOF FAIL unsafe_actual_bind address=%s port=%d"),
				*Address->ToString(false), Address->GetPort()));
			Stage = 255; return;
		}
		WS2PackageTrace::Write(FString::Printf(TEXT("LOBBYPROOF HOST_BOUND address=127.0.0.1 port=%d"), ProofPort));
		bHostBindingChecked = true;
	}
	if (bAttemptUnexpectedlyAllowed)
	{
		WriteLobbyProofMarker(TEXT("FAIL guest_was_allowed")); Stage = 255; return;
	}
	if (bHost)
	{
		if (Stage < 3 && NetState->bRunStarted)
		{
			WriteLobbyProofMarker(TEXT("FAIL host_started_early")); Stage = 255; return;
		}
		if (Stage == 0 && bLanWaitingLobbyShown && bMenuVisible && NetState->NumPlayers() == 1)
		{
			ServerSetLobbyReady(true);
			ServerStartRun();
			Since = Now; Stage = 1;
		}
		else if (Stage == 1 && Now - Since >= 1.0)
		{
			if (NetState->NumPlayers() != 1) { WriteLobbyProofMarker(TEXT("FAIL guest_arrived_before_wait_check")); Stage = 255; return; }
			WriteLobbyProofMarker(TEXT("HOST_WAIT_PASS")); Stage = 2;
		}
		else if (Stage == 2 && NetState->NumPlayers() == 2 && bGuestRejected)
		{
			Since = Now; Stage = 3;
		}
		else if (Stage == 3 && Now - Since >= 1.0)
		{
			if (NetState->bRunStarted || NetState->NumPlayers() != 2)
			{
				WriteLobbyProofMarker(TEXT("FAIL guest_changed_lobby")); Stage = 255; return;
			}
			// The guest's reliable Ready RPC may arrive later than its rejected
			// start attempt. Wait for the authoritative state, not an arbitrary
			// delay, before the one start attempt in this proof.
			int32 Controllers = 0;
			bool bAllReady = true;
			for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
			{
				const APlayerController* PC = It->Get();
				if (!IsValid(PC)) { continue; }
				++Controllers;
				const AWS2PlayerState* PS = PC->GetPlayerState<AWS2PlayerState>();
				bAllReady &= IsValid(PC->GetPawn()) && IsValid(PS) && PS->bLobbyReady;
			}
			if (Controllers != 2 || !bAllReady)
			{
				if (Now - Since >= 15.0) { WriteLobbyProofMarker(TEXT("FAIL ready_timeout")); Stage = 255; }
				return;
			}
			ServerStartRun(); Stage = 4;
		}
		else if (Stage == 4 && NetState->bRunStarted && !bMenuVisible && bHudCreated)
		{
			if (!bHostStartAccepted || NetState->NumPlayers() != 2)
			{
				WriteLobbyProofMarker(TEXT("FAIL invalid_host_transition")); Stage = 255; return;
			}
			WriteLobbyProofMarker(TEXT("HOST_RUN_PASS"));
			Stage = FParse::Param(FCommandLine::Get(), TEXT("ws2hostexitproof")) ? 5 : 255;
			Since = Now;
		}
		else if (Stage == 5 && NetState->NumPlayers() == 2 && Now - Since >= 2.0)
		{
			Stage = 255;
			BeginLocalDeparture(true);
		}
	}
	else if (Stage == 0 && bLanWaitingLobbyShown && bMenuVisible && NetState->NumPlayers() == 2)
	{
		if (NetState->bRunStarted) { WriteLobbyProofMarker(TEXT("FAIL client_started_early")); Stage = 255; return; }
		WriteLobbyProofMarker(TEXT("GUEST_ATTEMPT"));
		ServerStartRun();
		ServerSetLobbyReady(true);
		Stage = 1;
	}
	else if (Stage == 1 && NetState->bRunStarted && !bMenuVisible && bHudCreated)
	{
		if (NetState->NumPlayers() != 2) { WriteLobbyProofMarker(TEXT("FAIL client_missing_peer")); }
		else { WriteLobbyProofMarker(TEXT("CLIENT_RUN_PASS")); }
		Stage = 255;
	}
}
