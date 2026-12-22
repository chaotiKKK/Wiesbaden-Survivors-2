#include "WS2UpgradeFeel.h"

namespace WS2UpgradeFeel
{
	namespace
	{
		const FTierStyle TierStyles[TierCount] = {
			// Stufe 1: neutraler Start, klare Silberkante.
			{ 1, FLinearColor(0.82f, 0.85f, 0.92f, 1.f), 0.90f, 1.05f },
			// Stufe 2: erste Aufwertung, gruener Aufwind.
			{ 2, FLinearColor(0.42f, 0.92f, 0.62f, 1.f), 1.00f, 1.12f },
			// Stufe 3: blaue Kernelinie.
			{ 3, FLinearColor(0.36f, 0.76f, 1.00f, 1.f), 1.08f, 1.20f },
			// Stufe 4: goldene Meisterstufe.
			{ 4, FLinearColor(1.00f, 0.74f, 0.26f, 1.f), 1.16f, 1.28f },
			// Stufe 5: maximale Stufe, heller Magenta-Kern.
			{ 5, FLinearColor(1.00f, 0.44f, 0.74f, 1.f), 1.26f, 1.36f }
		};

		const FFusionStyle FusionStyles[FusionCount] = {
			{ TEXT("dart_thermoschock"), TEXT("Thermoschock-Darts"), EEmblem::Thermo,
				FLinearColor(1.00f, 0.58f, 0.72f, 1.f), 1.32f, 1.65f },
			{ TEXT("dart_glut"), TEXT("Glutpfeile"), EEmblem::Flame,
				FLinearColor(1.00f, 0.42f, 0.18f, 1.f), 1.22f, 1.50f },
			{ TEXT("dart_frost"), TEXT("Frostpfeile"), EEmblem::Frost,
				FLinearColor(0.56f, 0.88f, 1.00f, 1.f), 1.24f, 1.58f },
			{ TEXT("wasser_tesla"), TEXT("Gewitterstrahl"), EEmblem::Storm,
				FLinearColor(0.68f, 0.72f, 1.00f, 1.f), 1.30f, 1.62f },
			{ TEXT("schrot_frost"), TEXT("Eisschrot"), EEmblem::Splinter,
				FLinearColor(0.76f, 0.94f, 1.00f, 1.f), 1.26f, 1.60f }
		};

		const FFusionStyle Fallback = {
			TEXT(""), TEXT(""), EEmblem::GenericFusion,
			FLinearColor(0.94f, 0.80f, 0.52f, 1.f), 1.18f, 1.45f
		};

		FString CleanWeaponName(const FString& WeaponName)
		{
			return WeaponName.IsEmpty() || WeaponName == TEXT("-") ? FString(TEXT("Waffe")) : WeaponName;
		}
	}

	bool Validate(FString* OutError)
	{
		auto Fail = [OutError](const FString& Message)
		{
			if (OutError)
			{
				*OutError = Message;
			}
			return false;
		};
		TSet<FString> Ids;
		TSet<FString> Names;
		TSet<uint8> Emblems;
		for (int32 Index = 0; Index < TierCount; ++Index)
		{
			const FTierStyle& Style = TierStyles[Index];
			if (Style.Pips != Index + 1)
			{
				return Fail(FString::Printf(TEXT("Tier %d has %d pips"), Index, Style.Pips));
			}
			if (Style.PulseScale <= 0.f || Style.Duration <= 0.f)
			{
				return Fail(FString::Printf(TEXT("Tier %d has an invalid pulse or duration"), Index));
			}
			if (Style.Accent.A <= 0.f)
			{
				return Fail(FString::Printf(TEXT("Tier %d has an invisible accent"), Index));
			}
		}
		for (int32 Index = 0; Index < FusionCount; ++Index)
		{
			const FFusionStyle& Style = FusionStyles[Index];
			const FString Id(Style.Id);
			const FString Name(Style.Name);
			if (Id.IsEmpty() || Name.IsEmpty())
			{
				return Fail(FString::Printf(TEXT("Fusion %d has an empty id or name"), Index));
			}
			if (Ids.Contains(Id)) { return Fail(FString::Printf(TEXT("Duplicate fusion id %s"), *Id)); }
			if (Names.Contains(Name)) { return Fail(FString::Printf(TEXT("Duplicate fusion name %s"), *Name)); }
			if (Emblems.Contains(static_cast<uint8>(Style.Emblem)))
			{
				return Fail(FString::Printf(TEXT("Duplicate fusion emblem on %s"), *Id));
			}
			if (Style.Emblem == EEmblem::GenericFusion || Style.Emblem == EEmblem::TierDiamond)
			{
				return Fail(FString::Printf(TEXT("Fusion %s uses a reserved emblem"), *Id));
			}
			if (Style.PulseScale <= 0.f || Style.Duration <= 0.f || Style.Accent.A <= 0.f)
			{
				return Fail(FString::Printf(TEXT("Fusion %s has invalid presentation values"), *Id));
			}
			Ids.Add(Id);
			Names.Add(Name);
			Emblems.Add(static_cast<uint8>(Style.Emblem));
		}
		// Non-const copy keeps the runtime validation reachable for the
		// compiler even though the table above is a compile-time constant.
		FFusionStyle FallbackCheck = Fallback;
		if (FallbackCheck.Duration <= 0.f || FallbackCheck.PulseScale <= 0.f || FallbackCheck.Accent.A <= 0.f)
		{
			return Fail(TEXT("Fallback fusion style is invalid"));
		}
		static_assert(ReduceFlashPulseScale > 0.f && ReduceFlashPulseScale < 1.f,
			"ReduceFlash pulse scale must stay visible and below full strength");
		if (OutError)
		{
			OutError->Reset();
		}
		return true;
	}

	int32 ClampTier(int32 TierIndex)
	{
		return FMath::Clamp(TierIndex, 0, TierCount - 1);
	}

	const FTierStyle& TierStyle(int32 TierIndex)
	{
		return TierStyles[ClampTier(TierIndex)];
	}

	const FFusionStyle& FusionAt(int32 FusionIndex)
	{
		if (FusionIndex < 0 || FusionIndex >= FusionCount)
		{
			return Fallback;
		}
		return FusionStyles[FusionIndex];
	}

	const FFusionStyle& FallbackFusion()
	{
		return Fallback;
	}

	const FFusionStyle* FindFusion(const FString& RecipeId)
	{
		for (const FFusionStyle& Style : FusionStyles)
		{
			if (RecipeId == Style.Id)
			{
				return &Style;
			}
		}
		return nullptr;
	}

	int32 FindFusionIndex(const FString& RecipeId)
	{
		for (int32 Index = 0; Index < FusionCount; ++Index)
		{
			if (RecipeId == FusionStyles[Index].Id)
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	FLinearColor AccentForEvent(bool bFusion, int32 TierIndex, const FString& RecipeId)
	{
		if (bFusion)
		{
			if (const FFusionStyle* Style = FindFusion(RecipeId))
			{
				return Style->Accent;
			}
			return Fallback.Accent;
		}
		return TierStyle(TierIndex).Accent;
	}

	float DurationForEvent(bool bFusion, int32 TierIndex, const FString& RecipeId)
	{
		if (bFusion)
		{
			if (const FFusionStyle* Style = FindFusion(RecipeId))
			{
				return Style->Duration;
			}
			return Fallback.Duration;
		}
		return TierStyle(TierIndex).Duration;
	}

	float PulseAmplitude(bool bReduceFlash)
	{
		return bReduceFlash ? ReduceFlashPulseScale : 1.f;
	}

	float PulseEnvelope(float AgeSeconds, float DurationSeconds, bool bReduceFlash)
	{
		if (!FMath::IsFinite(AgeSeconds) || !FMath::IsFinite(DurationSeconds)
			|| DurationSeconds <= 0.f || AgeSeconds < 0.f || AgeSeconds >= DurationSeconds)
		{
			return 0.f;
		}
		const float Progress = AgeSeconds / DurationSeconds;
		const float Shape = FMath::Sin(Progress * PI);
		return FMath::Clamp(Shape, 0.f, 1.f) * PulseAmplitude(bReduceFlash);
	}

	float BannerOpacity(float TimeLeft, float DurationSeconds, bool bReduceFlash)
	{
		if (!FMath::IsFinite(TimeLeft) || !FMath::IsFinite(DurationSeconds)
			|| DurationSeconds <= 0.f || TimeLeft <= 0.f)
		{
			return 0.f;
		}
		const float Progress = FMath::Clamp(1.f - TimeLeft / DurationSeconds, 0.f, 1.f);
		const float Appear = FMath::Clamp(Progress / 0.12f, 0.f, 1.f);
		const float Disappear = FMath::Clamp((1.f - Progress) / 0.22f, 0.f, 1.f);
		const float Alpha = FMath::Min(Appear, Disappear);
		return Alpha * (bReduceFlash ? 0.72f : 1.f);
	}

	FString TierLabel(int32 TierIndex)
	{
		if (TierIndex == INDEX_NONE)
		{
			return FString();
		}
		return FString::Printf(TEXT("Stufe %d"), ClampTier(TierIndex) + 1);
	}

	FString TierTransition(int32 OldTierIndex, int32 NewTierIndex)
	{
		if (NewTierIndex == INDEX_NONE)
		{
			return FString();
		}
		if (OldTierIndex == INDEX_NONE || OldTierIndex == NewTierIndex)
		{
			return TierLabel(NewTierIndex);
		}
		return FString::Printf(TEXT("Stufe %d auf %d"), ClampTier(OldTierIndex) + 1, ClampTier(NewTierIndex) + 1);
	}

	FString BuildTierHeadline(const FString& WeaponName, int32 OldTierIndex, int32 NewTierIndex)
	{
		const FString Clean = CleanWeaponName(WeaponName);
		if (OldTierIndex == INDEX_NONE)
		{
			return FString::Printf(TEXT("NEUE WAFFE · %s"), *Clean);
		}
		return FString::Printf(TEXT("STUFENAUFSTIEG · %s"), *Clean);
	}

	FString BuildFusionHeadline(const FString& RecipeId, const FString& RecipeName)
	{
		FString Name = RecipeName;
		if (Name.IsEmpty())
		{
			if (const FFusionStyle* Style = FindFusion(RecipeId))
			{
				Name = Style->Name;
			}
		}
		return Name.IsEmpty()
			? FString(TEXT("FUSION · Waffen verschmolzen"))
			: FString::Printf(TEXT("FUSION · %s"), *Name);
	}

	FString BuildFusionSubline(const FString& WeaponName, int32 TierIndex)
	{
		const FString Clean = CleanWeaponName(WeaponName);
		return TierIndex == INDEX_NONE
			? Clean
			: FString::Printf(TEXT("%s · %s"), *Clean, *TierLabel(TierIndex));
	}

	FString BuildWeaponBadge(int32 TierIndex, const FString& RecipeName)
	{
		if (TierIndex == INDEX_NONE)
		{
			return FString();
		}
		const FString Base = FString::Printf(TEXT("STUFE %d"), ClampTier(TierIndex) + 1);
		return RecipeName.IsEmpty() ? Base : FString::Printf(TEXT("%s · %s"), *Base, *RecipeName);
	}

	FString BuildFusionToast(const FString& RecipeName, const FString& WeaponName)
	{
		const FString Clean = CleanWeaponName(WeaponName);
		if (RecipeName.IsEmpty())
		{
			return FString::Printf(TEXT("Waffen verschmolzen · %s"), *Clean);
		}
		return FString::Printf(TEXT("FUSION · %s · %s"), *RecipeName, *Clean);
	}

	FString PipMarks(int32 Pips)
	{
		const int32 Count = FMath::Clamp(Pips, 0, TierCount);
		FString Result;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (!Result.IsEmpty())
			{
				Result += TEXT(" ");
			}
			Result += TEXT("■");
		}
		return Result;
	}
}
