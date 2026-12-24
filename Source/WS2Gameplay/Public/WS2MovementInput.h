#pragma once

#include "CoreMinimal.h"

/** One local button edge. Only the server starts a dash and grants its i-frames. */
struct FWS2EvadeInput
{
	static constexpr float BufferSeconds = 0.12f;

	void Press(float CooldownLeft, double LocalTime)
	{
		if (CooldownLeft <= BufferSeconds + KINDA_SMALL_NUMBER)
		{
			// Allow one slower mobile frame to cross the ready boundary.
			ExpiresAt = LocalTime + CooldownLeft + 0.075;
		}
	}

	bool IsPending() const { return ExpiresAt >= 0.0; }
	void Reset() { ExpiresAt = -1.0; }

	bool Consume(float CooldownLeft, double LocalTime, bool bCanEvade)
	{
		if (!IsPending() || !bCanEvade || LocalTime > ExpiresAt)
		{
			Reset();
			return false;
		}
		if (CooldownLeft > KINDA_SMALL_NUMBER)
		{
			return false;
		}
		Reset();
		return true;
	}

private:
	double ExpiresAt = -1.0;
};

/**
 * One local ability press shortly before the cooldown ends. The press fires
 * once the server-side cooldown is ready, so a key press between two frames or
 * during the last HUD tick is not lost. An overlay or down state cancels it.
 */
struct FWS2AbilityInput
{
	static constexpr float BufferSeconds = 0.15f;

	void Press(float CooldownLeft, double LocalTime)
	{
		if (CooldownLeft <= BufferSeconds + KINDA_SMALL_NUMBER)
		{
			// One slower mobile frame may cross the ready boundary.
			ExpiresAt = LocalTime + FMath::Max(0.f, CooldownLeft) + 0.10;
		}
	}

	bool IsPending() const { return ExpiresAt >= 0.0; }
	void Reset() { ExpiresAt = -1.0; }

	bool Consume(float CooldownLeft, double LocalTime, bool bCanCast)
	{
		if (!IsPending() || !bCanCast || LocalTime > ExpiresAt)
		{
			Reset();
			return false;
		}
		if (CooldownLeft > KINDA_SMALL_NUMBER)
		{
			return false;
		}
		Reset();
		return true;
	}

private:
	double ExpiresAt = -1.0;
};

/** Send steering edges immediately, independently of the rendering frame rate. */
struct FWS2MoveCadence
{
	bool ShouldSend(const FVector2D& Input, float DeltaSeconds)
	{
		// The RPC is unreliable. Repeat a change on the next frame and refresh
		// movement well before the host's 200 ms lost-input timeout.
		Elapsed += DeltaSeconds;
		const bool bChanged = !Input.Equals(LastSent, 0.002) || Input.IsZero() != LastSent.IsZero();
		if (!bChanged && !bRepeatEdge && (Input.IsZero() || Elapsed < 0.05f))
		{
			return false;
		}
		bRepeatEdge = bChanged;
		LastSent = Input;
		Elapsed = 0.f;
		return true;
	}

private:
	FVector2D LastSent = FVector2D::ZeroVector;
	float Elapsed = 0.f;
	bool bRepeatEdge = false;
};
