#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "EngineUtils.h"

#include "WS2Arena.h"
#include "WS2ArenaAtmosphere.h"
#include "WS2ArenaCamera.h"
#include "WS2Data.h"
#include "WS2SurfaceNoise.h"

/** Private-member access for the look tests (friend of AWS2Arena). */
struct FWS2ArenaLookTestAccess
{
	static void Build(AWS2Arena& Arena) { Arena.Build(); }
	static void BuildAtmosphere(AWS2Arena& Arena) { Arena.BuildAtmosphere(); }
	static void EndPlay(AWS2Arena& Arena) { Arena.EndPlay(EEndPlayReason::Destroyed); }
	static AExponentialHeightFog* Fog(const AWS2Arena& Arena) { return Arena.AtmosphereFog; }
};

namespace
{
	struct FLookWorldCleanup
	{
		UWorld* World = nullptr;
		~FLookWorldCleanup()
		{
			if (World)
			{
				World->DestroyWorld(false);
			}
		}
	};

	bool LookColorNear(const FLinearColor& A, const FLinearColor& B, float Tolerance = 0.004f)
	{
		return FMath::Abs(A.R - B.R) <= Tolerance && FMath::Abs(A.G - B.G) <= Tolerance
			&& FMath::Abs(A.B - B.B) <= Tolerance;
	}

	int32 CountFogActors(UWorld* World)
	{
		int32 Count = 0;
		for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
		{
			++Count;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2VisualLookFilmicTest, "WS2.Visual.Look.FilmicBloom",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2VisualLookFilmicTest::RunTest(const FString&)
{
	AWS2ArenaCamera* CameraActor = NewObject<AWS2ArenaCamera>(GetTransientPackage());
	UCameraComponent* Camera = CameraActor ? CameraActor->FindComponentByClass<UCameraComponent>() : nullptr;
	if (!TestNotNull(TEXT("arena camera component exists"), Camera))
	{
		return false;
	}
	const FPostProcessSettings& PP = Camera->PostProcessSettings;
	TestTrue(TEXT("film slope is overridden"), PP.bOverride_FilmSlope != 0);
	TestTrue(TEXT("film slope matches the shipped look"),
		FMath::IsNearlyEqual(PP.FilmSlope, 0.92f, 0.0001f));
	TestTrue(TEXT("film toe is overridden"), PP.bOverride_FilmToe != 0);
	TestTrue(TEXT("film toe matches the shipped look"),
		FMath::IsNearlyEqual(PP.FilmToe, 0.50f, 0.0001f));
	TestTrue(TEXT("film shoulder is overridden"), PP.bOverride_FilmShoulder != 0);
	TestTrue(TEXT("film shoulder matches the shipped look"),
		FMath::IsNearlyEqual(PP.FilmShoulder, 0.30f, 0.0001f));
	TestTrue(TEXT("bloom intensity is overridden"), PP.bOverride_BloomIntensity != 0);
	TestTrue(TEXT("bloom intensity matches the shipped look"),
		FMath::IsNearlyEqual(PP.BloomIntensity, 0.60f, 0.0001f));
	TestTrue(TEXT("bloom threshold is overridden"), PP.bOverride_BloomThreshold != 0);
	TestTrue(TEXT("bloom threshold selects only bright pixels"),
		FMath::IsNearlyEqual(PP.BloomThreshold, 0.10f, 0.0001f));
	TestTrue(TEXT("ACES film curve stays active"), FMath::IsNearlyEqual(PP.ToneCurveAmount, 1.f, 0.0001f));
	TestTrue(TEXT("no chromatic fringe"), PP.SceneFringeIntensity <= 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2VisualLookSurfaceNoiseTest, "WS2.Visual.Look.SurfaceNoise",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2VisualLookSurfaceNoiseTest::RunTest(const FString&)
{
	TestEqual(TEXT("value noise is deterministic"),
		WS2SurfaceNoise::Value(3.25f, 7.5f), WS2SurfaceNoise::Value(3.25f, 7.5f));
	float MinValue = 1.f;
	float MaxValue = 0.f;
	float MinAlpha = 10.f;
	float MaxAlpha = 0.f;
	float MinShift = 10.f;
	float MaxShift = -10.f;
	bool bInRange = true;
	for (int32 Y = 0; Y < 32; ++Y)
	{
		for (int32 X = 0; X < 32; ++X)
		{
			const float U = (X + 0.5f) / 32.f;
			const float V = (Y + 0.5f) / 32.f;
			const float Sample = WS2SurfaceNoise::Value(U * 9.f, V * 9.f);
			const float F = WS2SurfaceNoise::Fbm(U * 5.f, V * 5.f);
			const float Alpha = WS2SurfaceNoise::WashAlphaScale(U, V);
			const float Shift = WS2SurfaceNoise::WashTintShift(U, V);
			MinValue = FMath::Min(MinValue, Sample);
			MaxValue = FMath::Max(MaxValue, Sample);
			MinAlpha = FMath::Min(MinAlpha, Alpha);
			MaxAlpha = FMath::Max(MaxAlpha, Alpha);
			MinShift = FMath::Min(MinShift, Shift);
			MaxShift = FMath::Max(MaxShift, Shift);
			bInRange = bInRange && F >= 0.f && F <= 1.f && Alpha >= 0.799f && Alpha <= 1.0001f
				&& Shift >= -1.0001f && Shift <= 1.0001f;
		}
	}
	TestTrue(TEXT("noise stays in its documented ranges"), bInRange);
	TestTrue(TEXT("value noise stays in the unit range"), MinValue >= 0.f && MaxValue <= 1.f);
	TestTrue(TEXT("value noise varies across the arena"), MaxValue - MinValue > 0.2f);
	TestTrue(TEXT("wash alpha varies gently"), MaxAlpha - MinAlpha > 0.05f);
	TestTrue(TEXT("wash alpha keeps the readability floor"), MinAlpha * 34.f >= 27.f);
	TestTrue(TEXT("wash tint shift varies"), MaxShift - MinShift > 0.2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2VisualLookArenaFogTest, "WS2.Visual.Look.ArenaFog",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2VisualLookArenaFogTest::RunTest(const FString&)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("database loads"), Db.EnsureLoaded()))
	{
		return false;
	}
	const WS2::FArenaDef* Kurpark = Db.FindArena(TEXT("kurpark"));
	const WS2::FArenaDef* Ufer = Db.FindArena(TEXT("rheinufer"));
	const WS2::FArenaDef* Proberaum = Db.FindArena(TEXT("proberaum"));
	if (!TestTrue(TEXT("kurpark, rheinufer and proberaum exist"), Kurpark && Ufer && Proberaum))
	{
		return false;
	}
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("test world"), World))
	{
		return false;
	}
	FLookWorldCleanup Cleanup{ World };
	World->SetGameInstance(NewObject<UGameInstance>(GetTransientPackage()));

	AWS2Arena* MoodArena = World->SpawnActor<AWS2Arena>();
	if (!TestNotNull(TEXT("mood arena spawns"), MoodArena))
	{
		return false;
	}
	MoodArena->Configure(*Kurpark);
	FWS2ArenaLookTestAccess::Build(*MoodArena);
	AExponentialHeightFog* Fog = FWS2ArenaLookTestAccess::Fog(*MoodArena);
	if (!TestNotNull(TEXT("kurpark builds its mood fog"), Fog))
	{
		return false;
	}
	const UExponentialHeightFogComponent* FogComponent = Fog->GetComponent();
	if (!TestNotNull(TEXT("mood fog has a component"), FogComponent))
	{
		return false;
	}
	const WS2ArenaAtmosphere::FMood& Mood = WS2ArenaAtmosphere::FindOrFallback(Kurpark->Id);
	TestTrue(TEXT("mood fog density follows the arena haze"),
		FMath::IsNearlyEqual(FogComponent->FogDensity, 0.10f + 0.20f * Mood.HazeDensity, 0.0001f));
	TestTrue(TEXT("mood fog uses a gentle height falloff"),
		FMath::IsNearlyEqual(FogComponent->FogHeightFalloff, 0.12f, 0.0001f));
	TestTrue(TEXT("mood fog uses the arena haze colour"),
		LookColorNear(FogComponent->FogInscatteringLuminance, Mood.HazeColor));
	TestTrue(TEXT("mood fog stays a subtle background tint"),
		FMath::IsNearlyEqual(FogComponent->FogMaxOpacity, 0.35f, 0.0001f));
	TestTrue(TEXT("mood fog starts away from the hero"),
		FMath::IsNearlyEqual(FogComponent->StartDistance, 1000.f, 0.5f));
	TestTrue(TEXT("mood fog has no cutoff distance"),
		FMath::IsNearlyEqual(FogComponent->FogCutoffDistance, 0.f, 0.0001f));
	TestEqual(TEXT("one fog actor exists for kurpark"), CountFogActors(World), 1);
	FWS2ArenaLookTestAccess::BuildAtmosphere(*MoodArena);
	TestTrue(TEXT("rebuilding the atmosphere reuses the fog actor"),
		FWS2ArenaLookTestAccess::Fog(*MoodArena) == Fog);
	TestEqual(TEXT("rebuilding the atmosphere adds no second fog"), CountFogActors(World), 1);

	AWS2Arena* SecondArena = World->SpawnActor<AWS2Arena>();
	if (TestNotNull(TEXT("second mood arena spawns"), SecondArena))
	{
		SecondArena->Configure(*Ufer);
		FWS2ArenaLookTestAccess::Build(*SecondArena);
		AExponentialHeightFog* SecondFog = FWS2ArenaLookTestAccess::Fog(*SecondArena);
		if (TestNotNull(TEXT("rheinufer builds its mood fog"), SecondFog) && SecondFog->GetComponent())
		{
			const WS2ArenaAtmosphere::FMood& UferMood = WS2ArenaAtmosphere::FindOrFallback(Ufer->Id);
			TestTrue(TEXT("second mood fog density follows its own haze"),
				FMath::IsNearlyEqual(SecondFog->GetComponent()->FogDensity,
					0.10f + 0.20f * UferMood.HazeDensity, 0.0001f));
			TestTrue(TEXT("second mood fog differs from kurpark"),
				!FMath::IsNearlyEqual(SecondFog->GetComponent()->FogDensity, FogComponent->FogDensity, 0.001f));
		}
	}

	AWS2Arena* PlainArena = World->SpawnActor<AWS2Arena>();
	if (!TestNotNull(TEXT("plain arena spawns"), PlainArena))
	{
		return false;
	}
	PlainArena->Configure(*Proberaum);
	FWS2ArenaLookTestAccess::Build(*PlainArena);
	TestNull(TEXT("plain arena stays fog-free"), FWS2ArenaLookTestAccess::Fog(*PlainArena));

	FWS2ArenaLookTestAccess::EndPlay(*MoodArena);
	TestFalse(TEXT("fog is destroyed with its arena"), IsValid(Fog));
	TestNull(TEXT("arena forgets its fog on end play"), FWS2ArenaLookTestAccess::Fog(*MoodArena));
	return true;
}
