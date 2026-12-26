#include "WS2CoopSignals.h"
#include "WS2GroundMarkers.h"

namespace WS2CoopSignals
{
	namespace
	{
		const FStyle Styles[KindCount] =
		{
			{ EKind::Down, TEXT("down"), TEXT("K. O."), TEXT("coop_down"),
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopDown), 2.60f, 1.20f, 0, EEmblem::DownCross },
			{ EKind::Revive, TEXT("revive"), TEXT("WIEDER DA"), TEXT("coop_revive"),
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopRevive), 1.60f, 0.98f, 1, EEmblem::RevivePlus },
			{ EKind::Ready, TEXT("ready"), TEXT("BEREIT"), TEXT("coop_ready"),
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopReady), 1.40f, 0.92f, 2, EEmblem::ReadyCheck },
			{ EKind::Slap, TEXT("slap"), TEXT("SCHELLE"), TEXT("coop_slap"),
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopSlap), 1.15f, 1.08f, 3, EEmblem::SlapRings },
			{ EKind::Ability, TEXT("ability"), TEXT("FÄHIGKEIT"), TEXT("coop_ability"),
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopAbility), 1.10f, 0.95f, 4, EEmblem::AbilityBurst },
			{ EKind::ZugabeReady, TEXT("zugabe_ready"), TEXT("ZUGABE BEREIT"), TEXT("coop_zugabe_ready"),
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopZugabeReady), 1.90f, 1.22f, 5, EEmblem::ZugabeReadyCrown },
			{ EKind::Zugabe, TEXT("zugabe"), TEXT("ZUGABE"), TEXT("coop_zugabe"),
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopZugabe), 1.65f, 1.25f, 6, EEmblem::ZugabeFlare },
			{ EKind::Evade, TEXT("evade"), TEXT("AUSWEICHEN"), TEXT("coop_evade"),
				WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopEvade), 1.00f, 0.88f, 7, EEmblem::EvadeSwish }
		};

		const FLinearColor SlotColors[SlotCount] =
		{
			WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopSlot1),
			WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopSlot2),
			WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopSlot3),
			WS2GroundMarkers::Color(WS2GroundMarkers::EColor::CoopSlot4)
		};

		FString CleanSubject(const FString& SubjectName)
		{
			const FString Name = SubjectName.TrimStartAndEnd().ToUpper();
			return Name.IsEmpty() ? FString(TEXT("MITSPIELER")) : Name;
		}
	}

	bool IsValidKind(EKind Kind)
	{
		return IsValidKind(static_cast<int32>(Kind));
	}

	bool IsValidKind(int32 RawKind)
	{
		return RawKind >= 0 && RawKind < KindCount;
	}

	const FStyle& Style(EKind Kind)
	{
		return Styles[FMath::Clamp(static_cast<int32>(Kind), 0, KindCount - 1)];
	}

	const FStyle& StyleAt(int32 RawKind)
	{
		return Styles[FMath::Clamp(RawKind, 0, KindCount - 1)];
	}

	bool Validate(FString* OutError)
	{
		const auto Fail = [OutError](const FString& Message)
		{
			if (OutError)
			{
				*OutError = Message;
			}
			return false;
		};
		if (Styles[0].Kind != EKind::Down || static_cast<int32>(Styles[KindCount - 1].Kind) != KindCount - 1)
		{
			return Fail(TEXT("table order does not match EKind"));
		}
		for (int32 Index = 0; Index < KindCount; ++Index)
		{
			const FStyle& Entry = Styles[Index];
			if (static_cast<int32>(Entry.Kind) != Index)
			{
				return Fail(FString::Printf(TEXT("kind order mismatch at %d"), Index));
			}
			if (!Entry.Id[0] || !Entry.Label[0] || !Entry.CueName[0])
			{
				return Fail(FString::Printf(TEXT("empty id, label or cue name at %d"), Index));
			}
			if (Entry.Duration < 0.6f || Entry.Duration > 3.0f)
			{
				return Fail(FString::Printf(TEXT("duration out of range at %d"), Index));
			}
			if (Entry.PulseScale < 0.5f || Entry.PulseScale > 1.5f)
			{
				return Fail(FString::Printf(TEXT("pulse scale out of range at %d"), Index));
			}
			if (Entry.CueSlot != Index || static_cast<int32>(Entry.Emblem) != Index)
			{
				return Fail(FString::Printf(TEXT("cue slot or emblem mismatch at %d"), Index));
			}
			if (Entry.Accent.A < 0.99f || Entry.Accent.GetLuminance() < 0.2f)
			{
				return Fail(FString::Printf(TEXT("accent too dim or transparent at %d"), Index));
			}
			for (int32 Other = 0; Other < Index; ++Other)
			{
				const FStyle& Prev = Styles[Other];
				if (FCString::Strcmp(Entry.Id, Prev.Id) == 0 || FCString::Strcmp(Entry.Label, Prev.Label) == 0
					|| FCString::Strcmp(Entry.CueName, Prev.CueName) == 0 || Entry.Emblem == Prev.Emblem)
				{
					return Fail(FString::Printf(TEXT("duplicate style entry at %d"), Index));
				}
				const FLinearColor Diff = Entry.Accent - Prev.Accent;
				if (FMath::Abs(Diff.R) + FMath::Abs(Diff.G) + FMath::Abs(Diff.B) < 0.12f)
				{
					return Fail(FString::Printf(TEXT("accents too close at %d/%d"), Index, Other));
				}
			}
		}
		for (int32 A = 0; A < SlotCount; ++A)
		{
			if (SlotColors[A].A < 0.99f)
			{
				return Fail(FString::Printf(TEXT("slot color %d is not opaque"), A));
			}
			for (int32 B = 0; B < A; ++B)
			{
				const FLinearColor Diff = SlotColors[A] - SlotColors[B];
				if (FMath::Abs(Diff.R) + FMath::Abs(Diff.G) + FMath::Abs(Diff.B) < 0.12f)
				{
					return Fail(FString::Printf(TEXT("slot colors too close at %d/%d"), A, B));
				}
			}
		}
		if (OutError)
		{
			OutError->Reset();
		}
		return true;
	}

	FLinearColor SlotColor(int32 Slot)
	{
		return SlotColors[FMath::Clamp(Slot, 0, SlotCount - 1)];
	}

	FString BuildHeadline(EKind Kind, const FString& SubjectName, bool bSelf)
	{
		const FString Who = CleanSubject(SubjectName);
		switch (Kind)
		{
		case EKind::Down:
			return bSelf ? FString(TEXT("DU BIST AUSGESCHALTET")) : FString::Printf(TEXT("%s IST AUSGESCHALTET"), *Who);
		case EKind::Revive:
			return bSelf ? FString(TEXT("DU BIST WIEDER DA")) : FString::Printf(TEXT("%s IST WIEDER DA"), *Who);
		case EKind::Ready:
			return bSelf ? FString(TEXT("DU BIST BEREIT")) : FString::Printf(TEXT("%s IST BEREIT"), *Who);
		case EKind::Slap:
			return bSelf ? FString(TEXT("DU GIBST EINE SCHELLE")) : FString::Printf(TEXT("%s GIBT EINE SCHELLE"), *Who);
		case EKind::Ability:
			return bSelf ? FString(TEXT("DU SETZT FÄHIGKEIT EIN")) : FString::Printf(TEXT("%s SETZT FÄHIGKEIT EIN"), *Who);
		case EKind::ZugabeReady:
			return bSelf ? FString(TEXT("DEINE ZUGABE IST BEREIT")) : FString::Printf(TEXT("%s: ZUGABE BEREIT"), *Who);
		case EKind::Zugabe:
			return bSelf ? FString(TEXT("DU ZÜNDEST ZUGABE")) : FString::Printf(TEXT("%s ZÜNDET ZUGABE"), *Who);
		case EKind::Evade:
			return bSelf ? FString(TEXT("DU WEICHST PERFEKT AUS")) : FString::Printf(TEXT("%s WEICHT PERFEKT AUS"), *Who);
		default:
			return FString();
		}
	}

	FString BuildSubline(EKind Kind, const FString& Detail)
	{
		const FString CleanDetail = Detail.TrimStartAndEnd();
		const FString UpperDetail = CleanDetail.ToUpper();
		switch (Kind)
		{
		case EKind::Down:
			return FString::Printf(TEXT("WIEDERBELEBUNG IN %.1f s"), DownReviveSeconds);
		case EKind::Revive:
			return FString(TEXT("WIEDER IM KAMPF"));
		case EKind::Ready:
			return FString(TEXT("SHOP ABGESCHLOSSEN"));
		case EKind::Slap:
			return UpperDetail.IsEmpty() ? FString(TEXT("SCHELLE IM SHOP")) : FString::Printf(TEXT("AN %s"), *UpperDetail);
		case EKind::Ability:
			return CleanDetail.IsEmpty() ? FString(TEXT("HELDENFÄHIGKEIT")) : CleanDetail;
		case EKind::ZugabeReady:
			return FString(TEXT("FÄHIGKEIT OHNE ABKLINGZEIT"));
		case EKind::Zugabe:
			return CleanDetail.IsEmpty() ? FString(TEXT("ZUGABE VERBRAUCHT")) : CleanDetail;
		case EKind::Evade:
			return FString(TEXT("SCHADEN VERMIEDEN"));
		default:
			return FString();
		}
	}

	FString BuildPartyState(bool bDown, float ReviveSecondsLeft, bool bShopDone, bool bZugabeReady, bool bShopOpen)
	{
		if (bDown)
		{
			return ReviveSecondsLeft > 0.05f
				? FString::Printf(TEXT("K. O. · %.1f s"), ReviveSecondsLeft)
				: FString(TEXT("K. O."));
		}
		if (bShopOpen && bShopDone)
		{
			return FString(TEXT("BEREIT"));
		}
		if (bZugabeReady)
		{
			return FString(TEXT("ZUGABE"));
		}
		if (bShopOpen)
		{
			return FString(TEXT("SHOP"));
		}
		return FString();
	}

	FString BuildDownMarkerLabel(float ReviveSecondsLeft)
	{
		return ReviveSecondsLeft > 0.05f
			? FString::Printf(TEXT("K. O. · %.1f s"), ReviveSecondsLeft)
			: FString(TEXT("K. O."));
	}

	float PulseAmplitude(bool bReduceFlash)
	{
		return bReduceFlash ? ReduceFlashPulseScale : 1.f;
	}

	float PulseEnvelope(float Age, float Duration, bool bReduceFlash)
	{
		if (Age < 0.f || Duration <= 0.f || Age >= Duration)
		{
			return 0.f;
		}
		const float T = FMath::Clamp(Age / Duration, 0.f, 1.f);
		const float Attack = FMath::Min(1.f, T / 0.18f);
		const float Release = FMath::Min(1.f, (1.f - T) / 0.25f);
		return FMath::Clamp(Attack * Release * PulseAmplitude(bReduceFlash), 0.f, 1.f);
	}

	float BannerOpacity(float TimeLeft, float Duration, bool bReduceFlash)
	{
		if (TimeLeft <= 0.f || Duration <= 0.f)
		{
			return 0.f;
		}
		const float T = FMath::Clamp(1.f - TimeLeft / Duration, 0.f, 1.f);
		const float Attack = FMath::Min(1.f, T / 0.12f);
		const float Release = FMath::Min(1.f, (1.f - T) / 0.22f);
		return FMath::Clamp(Attack * Release * (bReduceFlash ? ReduceFlashBannerScale : 1.f), 0.f, 1.f);
	}

	bool ShouldPlayCueForLocal(EKind Kind, int32 SignalSlot, int32 TargetSlot, int32 LocalSlot)
	{
		if (!IsValidKind(Kind))
		{
			return false;
		}
		if (LocalSlot >= 0 && TargetSlot >= 0 && TargetSlot == LocalSlot)
		{
			return false;
		}
		if (LocalSlot < 0)
		{
			return true;
		}
		if (SignalSlot == LocalSlot)
		{
			return Kind == EKind::Ready || Kind == EKind::Slap;
		}
		return true;
	}
}
