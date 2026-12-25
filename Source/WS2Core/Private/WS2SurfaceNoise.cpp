#include "WS2SurfaceNoise.h"

namespace WS2SurfaceNoise
{
	namespace
	{
		float Hash(int32 X, int32 Y)
		{
			uint32 H = static_cast<uint32>(X) * 374761393u + static_cast<uint32>(Y) * 668265263u;
			H = (H ^ (H >> 13)) * 1274126177u;
			H ^= H >> 16;
			return static_cast<float>(H & 0x00FFFFFFu) / static_cast<float>(0x00FFFFFFu);
		}

		float Smooth(float T)
		{
			return T * T * (3.f - 2.f * T);
		}

		float Mix(float A, float B, float T)
		{
			return A + (B - A) * T;
		}
	}

	float Value(float X, float Y)
	{
		const int32 IX = FMath::FloorToInt(X);
		const int32 IY = FMath::FloorToInt(Y);
		const float TX = Smooth(X - static_cast<float>(IX));
		const float TY = Smooth(Y - static_cast<float>(IY));
		const float Top = Mix(Hash(IX, IY), Hash(IX + 1, IY), TX);
		const float Bottom = Mix(Hash(IX, IY + 1), Hash(IX + 1, IY + 1), TX);
		return Mix(Top, Bottom, TY);
	}

	float Fbm(float X, float Y)
	{
		return 0.62f * Value(X, Y) + 0.38f * Value(X * 2.13f + 17.3f, Y * 2.13f + 9.7f);
	}

	float WashAlphaScale(float U, float V)
	{
		// 4.5 and 9 cycles across the arena: organic blotches, no visible grid.
		const float Broad = Value(U * 4.5f + 3.1f, V * 4.5f + 7.7f);
		const float Fine = Value(U * 9.0f + 11.4f, V * 9.0f + 2.6f);
		return 0.80f + 0.20f * (0.65f * Broad + 0.35f * Fine);
	}

	float WashTintShift(float U, float V)
	{
		return Fbm(U * 5.0f + 1.9f, V * 5.0f + 4.4f) * 2.f - 1.f;
	}
}
