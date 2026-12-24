#include "WS2FirstSteps.h"

namespace WS2FirstSteps
{
	int32 StepBit(EStep Step)
	{
		const int32 Index = static_cast<int32>(Step);
		return Index >= 0 && Index < StepCount ? (1 << Index) : 0;
	}

	int32 Complete(int32 Mask, EStep Step)
	{
		return Mask | StepBit(Step);
	}

	bool IsCompleted(int32 Mask, EStep Step)
	{
		return (Mask & StepBit(Step)) != 0;
	}

	int32 CompletedCount(int32 Mask)
	{
		int32 Count = 0;
		for (int32 Index = 0; Index < StepCount; ++Index)
		{
			if ((Mask & (1 << Index)) != 0)
			{
				++Count;
			}
		}
		return Count;
	}

	bool IsAllCompleted(int32 Mask)
	{
		return CompletedCount(Mask) >= StepCount;
	}

	EStep CurrentStep(int32 Mask)
	{
		for (int32 Index = 0; Index < StepCount; ++Index)
		{
			if ((Mask & (1 << Index)) == 0)
			{
				return static_cast<EStep>(Index);
			}
		}
		return EStep::Count;
	}

	int32 Advance(int32 Mask, EStep Step)
	{
		if (Step == EStep::Count || CurrentStep(Mask) != Step)
		{
			return Mask;
		}
		return Complete(Mask, Step);
	}

	void NormalizeLegacy(int32& InOutVersion, int32 Runs, int32 BestWave, bool& bInOutDone)
	{
		if (InOutVersion >= 1)
		{
			return;
		}
		InOutVersion = 1;
		if (Runs > 0 || BestWave > 0)
		{
			bInOutDone = true;
		}
	}

	bool IsEligible(int32 Mask, bool bDone, int32 Runs, int32 BestWave, int32 Version)
	{
		if (bDone || IsAllCompleted(Mask))
		{
			return false;
		}
		if (Version <= 0 && (Runs > 0 || BestWave > 0))
		{
			return false;
		}
		return true;
	}

	const TCHAR* StepKey(EStep Step)
	{
		switch (Step)
		{
		case EStep::Move: return TEXT("move");
		case EStep::Collect: return TEXT("collect");
		case EStep::Shop: return TEXT("shop");
		case EStep::Fuse: return TEXT("fuse");
		default: return TEXT("none");
		}
	}

	FString BuildHeader(int32 Mask)
	{
		const int32 Current = FMath::Clamp(static_cast<int32>(CurrentStep(Mask)) + 1, 1, StepCount);
		return FString::Printf(TEXT("ERSTE SCHRITTE · %d/%d"), Current, StepCount);
	}

	FString BuildStepText(EStep Step, bool bMobile, const FString& MovementShortcut)
	{
		switch (Step)
		{
		case EStep::Move:
			if (bMobile)
			{
				return TEXT("BEWEGUNG · Bewege dich mit Stick / Steuerkreuz.");
			}
			return FString::Printf(TEXT("BEWEGUNG · Bewege dich mit %s."),
				MovementShortcut.IsEmpty() ? TEXT("WASD / Pfeiltasten") : *MovementShortcut);
		case EStep::Collect:
			return TEXT("MATERIAL · Sammle Material ein, das Gegner fallen lassen.");
		case EStep::Shop:
			return TEXT("LADEN · Nach der Welle öffnet der Händler den Laden.");
		case EStep::Fuse:
			return TEXT("FUSION · Kombiniere im Laden zwei Waffen zu einer Fusion.");
		default:
			return FString();
		}
	}

	FString BuildShopStepText(int32 Mask, bool bMobile, const FString& MovementShortcut)
	{
		const EStep Step = CurrentStep(Mask);
		if (Step == EStep::Count)
		{
			return FString();
		}
		const int32 Current = FMath::Clamp(static_cast<int32>(Step) + 1, 1, StepCount);
		return FString::Printf(TEXT("ERSTE SCHRITTE · %d/%d — %s"),
			Current, StepCount, *BuildStepText(Step, bMobile, MovementShortcut));
	}

	float Progress(int32 Mask)
	{
		return FMath::Clamp(static_cast<float>(CompletedCount(Mask)) / static_cast<float>(StepCount), 0.f, 1.f);
	}
}
