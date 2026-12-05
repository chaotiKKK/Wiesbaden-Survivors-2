#pragma once

class AWS2GameState;
class AWS2PlayerController;

// Test-only, explicitly requested by -ws2shopindependentproof=1. The proof
// drives the same public controller methods as the HUD, including client RPCs.
namespace WS2ShopIndependentNetProof
{
	bool IsRequested();
	void Tick(AWS2PlayerController& Controller, const AWS2GameState* State);
}
