#pragma once

namespace WS2LanLobbyNetProof
{
	bool IsRequested();
	// Call on the authority immediately after applying the real start gate.
	void RecordStartAttempt(bool bLocalController, bool bAllowed);
}
