#include "WS2UpgradeFeel.h"

#include "WS2GroundMarkers.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace WS2UpgradeFeel
{
	namespace
	{
		using WS2GroundMarkers::Color;
		using WS2GroundMarkers::EColor;
		const FTierStyle TierStyles[TierCount] = {
			// Stufe 1: neutraler Start, klare Silberkante.
			{ 1, Color(EColor::UpgradeTier1), 0.90f, 1.05f },
			// Stufe 2: erste Aufwertung, gruener Aufwind.
			{ 2, Color(EColor::UpgradeTier2), 1.00f, 1.12f },
			// Stufe 3: blaue Kernelinie.
			{ 3, Color(EColor::UpgradeTier3), 1.08f, 1.20f },
			// Stufe 4: violette Meisterstufe.
			{ 4, Color(EColor::UpgradeTier4), 1.16f, 1.28f },
			// Stufe 5: maximale Stufe, heller Magenta-Kern.
			{ 5, Color(EColor::UpgradeTier5), 1.26f, 1.36f }
		};

		const FFusionStyle Fallback = {
			TEXT(""), TEXT(""), EEmblem::GenericFusion,
			Color(EColor::UpgradeFusionFallback), 1.18f, 1.45f
		};

		// Fusion names, tints and emblems come from Content/Data/fusion_recipes.json;
		// only the non-data animation timing is derived from the emblem class.
		EEmblem EmblemForRecipe(const FString& Base, const FString& Element)
		{
			TArray<FString> Parts;
			Element.ParseIntoArray(Parts, TEXT("_"), true);
			if (Parts.Contains(TEXT("fire")) && Parts.Contains(TEXT("ice"))) return EEmblem::Thermo;
			if (Parts.Contains(TEXT("ice"))) return Base == TEXT("dart") ? EEmblem::Frost : EEmblem::Splinter;
			if (Parts.Contains(TEXT("fire"))) return EEmblem::Flame;
			if (Parts.Contains(TEXT("shock"))) return EEmblem::Storm;
			return EEmblem::GenericFusion;
		}

		void TimingForEmblem(EEmblem Emblem, float& PulseScale, float& Duration)
		{
			switch (Emblem)
			{
			case EEmblem::Thermo: PulseScale = 1.32f; Duration = 1.65f; break;
			case EEmblem::Flame: PulseScale = 1.22f; Duration = 1.50f; break;
			case EEmblem::Frost: PulseScale = 1.24f; Duration = 1.58f; break;
			case EEmblem::Storm: PulseScale = 1.30f; Duration = 1.62f; break;
			case EEmblem::Splinter: PulseScale = 1.26f; Duration = 1.60f; break;
			default: PulseScale = 1.18f; Duration = 1.45f; break;
			}
		}

		TArray<FFusionStyle> LoadFusionStyles()
		{
			TArray<FFusionStyle> Result;
			FString Text;
			if (!FFileHelper::LoadFileToString(Text, *FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/fusion_recipes.json")))) return Result;
			TSharedPtr<FJsonObject> Root;
			if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid()) return Result;
			int32 Version = 0;
			const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
			if (!Root->TryGetNumberField(TEXT("version"), Version) || Version != 1
				|| !Root->TryGetArrayField(TEXT("recipes"), Rows) || !Rows) return Result;
			for (const TSharedPtr<FJsonValue>& Value : *Rows)
			{
				const TSharedPtr<FJsonObject> Row = Value.IsValid() ? Value->AsObject() : nullptr;
				if (!Row.IsValid()) continue;
				FFusionStyle Style;
				FString Base;
				FString Element;
				FString TintHex;
				Row->TryGetStringField(TEXT("id"), Style.Id);
				Row->TryGetStringField(TEXT("name"), Style.Name);
				Row->TryGetStringField(TEXT("base"), Base);
				Row->TryGetStringField(TEXT("element"), Element);
				if (!Row->TryGetStringField(TEXT("tint"), TintHex)) continue;
				TintHex.RemoveFromStart(TEXT("#"));
				if (Style.Id.IsEmpty() || Style.Name.IsEmpty() || TintHex.Len() != 6) continue;
				Style.Emblem = EmblemForRecipe(Base, Element);
				TimingForEmblem(Style.Emblem, Style.PulseScale, Style.Duration);
				Style.Accent = FLinearColor(
					FParse::HexNumber(*TintHex.Mid(0, 2)) / 255.f,
					FParse::HexNumber(*TintHex.Mid(2, 2)) / 255.f,
					FParse::HexNumber(*TintHex.Mid(4, 2)) / 255.f, 1.f);
				Result.Add(MoveTemp(Style));
			}
			return Result;
		}

		const TArray<FFusionStyle>& FusionStyles()
		{
			static const TArray<FFusionStyle> Styles = LoadFusionStyles();
			return Styles;
		}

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
		const TArray<FFusionStyle>& LoadedStyles = FusionStyles();
		if (LoadedStyles.Num() != FusionCount)
		{
			return Fail(FString::Printf(TEXT("Fusion recipe data has %d entries, expected %d"), LoadedStyles.Num(), FusionCount));
		}
		for (int32 Index = 0; Index < LoadedStyles.Num(); ++Index)
		{
			const FFusionStyle& Style = LoadedStyles[Index];
			const FString& Id = Style.Id;
			const FString& Name = Style.Name;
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
		const TArray<FFusionStyle>& Styles = FusionStyles();
		if (!Styles.IsValidIndex(FusionIndex))
		{
			return Fallback;
		}
		return Styles[FusionIndex];
	}

	const FFusionStyle& FallbackFusion()
	{
		return Fallback;
	}

	const FFusionStyle* FindFusion(const FString& RecipeId)
	{
		for (const FFusionStyle& Style : FusionStyles())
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
		const TArray<FFusionStyle>& Styles = FusionStyles();
		for (int32 Index = 0; Index < Styles.Num(); ++Index)
		{
			if (RecipeId == Styles[Index].Id)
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
