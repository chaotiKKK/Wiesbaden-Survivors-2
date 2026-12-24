#include "WS2Crowd.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "WS2CoopSignals.h"
#include "WS2GameState.h"
#include "WS2GroundBars.h"
#include "WS2InterfaceStyle.h"

namespace
{
	using namespace WS2CoopSignals;

	constexpr int32 AccentLayers = KindCount + SlotCount;
	constexpr double GroundZ = 8.1;
	constexpr double Plate = 0.035;

	void BuildCoopEmblem(WS2GroundBars::FBarSink& Sink, WS2CoopSignals::EEmblem Emblem, const FVector2D& Center, double Radius,
		double Rotation, double Z, double Height)
	{
		switch (Emblem)
		{
		case WS2CoopSignals::EEmblem::DownCross:
			WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.62, Rotation + PI * 0.25),
				WS2GroundBars::Polar(Center, Radius * 0.62, Rotation + PI * 1.25), 5.4, Z, Height);
			WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.62, Rotation - PI * 0.25),
				WS2GroundBars::Polar(Center, Radius * 0.62, Rotation + PI * 0.75), 5.4, Z, Height);
			break;
		case WS2CoopSignals::EEmblem::RevivePlus:
			WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.72, Rotation),
				WS2GroundBars::Polar(Center, Radius * 0.72, Rotation + PI), 5.2, Z, Height);
			WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.72, Rotation + PI * 0.5),
				WS2GroundBars::Polar(Center, Radius * 0.72, Rotation - PI * 0.5), 5.2, Z, Height);
			break;
		case WS2CoopSignals::EEmblem::ReadyCheck:
		{
			const FVector2D A = WS2GroundBars::Polar(Center, Radius * 0.62, Rotation + PI * 1.10);
			const FVector2D B = WS2GroundBars::Polar(Center, Radius * 0.50, Rotation + PI * 1.48);
			const FVector2D C = WS2GroundBars::Polar(Center, Radius * 0.82, Rotation + PI * 1.85);
			WS2GroundBars::AddBar(Sink, A, B, 5.4, Z, Height);
			WS2GroundBars::AddBar(Sink, B, C, 5.4, Z, Height);
			break;
		}
		case WS2CoopSignals::EEmblem::SlapRings:
			for (int32 Ring = 0; Ring < 3; ++Ring)
			{
				WS2GroundBars::AddArc(Sink, Center, Radius * (0.42 + 0.23 * Ring), Rotation + 0.25, Rotation + PI * 1.35,
					4.0 - Ring * 0.4, Z + Ring * 0.15, Height, 8);
			}
			WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.18, Rotation),
				WS2GroundBars::Polar(Center, Radius * 0.52, Rotation), 5.0, Z + 0.3, Height);
			break;
		case WS2CoopSignals::EEmblem::AbilityBurst:
			for (int32 Ray = 0; Ray < 6; ++Ray)
			{
				const double Angle = Rotation + Ray * PI / 3.0;
				WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.34, Angle),
					WS2GroundBars::Polar(Center, Radius * (Ray % 2 ? 0.92 : 1.08), Angle), 4.6, Z, Height);
			}
			WS2GroundBars::AddArc(Sink, Center, Radius * 0.40, Rotation, Rotation + 2.0 * PI, 3.4, Z + 0.2, Height, 10);
			break;
		case WS2CoopSignals::EEmblem::ZugabeReadyCrown:
			for (int32 Pip = 0; Pip < 4; ++Pip)
			{
				const double Angle = Rotation + Pip * PI * 0.5 + PI * 0.25;
				WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.72, Angle),
					WS2GroundBars::Polar(Center, Radius * 1.10, Angle), 4.6, Z, Height);
			}
			WS2GroundBars::AddArc(Sink, Center, Radius * 0.52, Rotation, Rotation + 2.0 * PI, 3.4, Z + 0.2, Height, 12);
			break;
		case WS2CoopSignals::EEmblem::ZugabeFlare:
			for (int32 Chevron = 0; Chevron < 2; ++Chevron)
			{
				const double Offset = Radius * (0.22 + Chevron * 0.34);
				WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Offset, Rotation + PI * 1.25),
					WS2GroundBars::Polar(Center, Offset * 1.25, Rotation + PI * 1.5), 5.0, Z + Chevron * 0.15, Height);
				WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Offset * 1.25, Rotation + PI * 1.5),
					WS2GroundBars::Polar(Center, Offset, Rotation + PI * 1.75), 5.0, Z + Chevron * 0.15, Height);
			}
			WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.92, Rotation + 0.15),
				WS2GroundBars::Polar(Center, Radius * 1.14, Rotation + 0.15), 3.8, Z + 0.2, Height);
			WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.92, Rotation - 0.15),
				WS2GroundBars::Polar(Center, Radius * 1.14, Rotation - 0.15), 3.8, Z + 0.2, Height);
			break;
		case WS2CoopSignals::EEmblem::EvadeSwish:
			WS2GroundBars::AddArc(Sink, Center, Radius * 0.88, Rotation + PI * 0.72, Rotation + PI * 1.35, 4.6, Z, Height, 9);
			WS2GroundBars::AddArc(Sink, Center, Radius * 0.60, Rotation + PI * 0.85, Rotation + PI * 1.30, 3.6, Z + 0.15, Height, 7);
			WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.28, Rotation + PI * 0.40),
				WS2GroundBars::Polar(Center, Radius * 0.84, Rotation + PI * 0.40), 4.2, Z + 0.1, Height);
			break;
		default:
			break;
		}
	}
}

double AWS2Crowd::CoopSignalNow() const
{
	const UWorld* World = GetWorld();
	if (HasAuthority())
	{
		return World ? World->GetTimeSeconds() : 0.0;
	}
	const AWS2GameState* State = World ? World->GetGameState<AWS2GameState>() : nullptr;
	return State ? State->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}

void AWS2Crowd::InitCoopSignalMeshes()
{
	if (!CoopSignalMeshes.IsEmpty())
	{
		return;
	}
	USceneComponent* SceneRoot = GetRootComponent();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
	if (!SceneRoot || !Cube || !Material)
	{
		return;
	}
	CoopSignalMeshes.Add(WS2GroundBars::CreateMesh(*this, SceneRoot, Cube, Material, TEXT("CoopSignalOutline"),
		FLinearColor(0.015f, 0.02f, 0.03f, 1.f)));
	for (int32 KindIndex = 0; KindIndex < KindCount; ++KindIndex)
	{
		const FString MeshName = FString::Printf(TEXT("CoopSignalKind%d"), KindIndex);
		CoopSignalMeshes.Add(WS2GroundBars::CreateMesh(*this, SceneRoot, Cube, Material, *MeshName, StyleAt(KindIndex).Accent));
	}
	for (int32 SlotIndex = 0; SlotIndex < SlotCount; ++SlotIndex)
	{
		const FString MeshName = FString::Printf(TEXT("CoopSignalSlot%d"), SlotIndex);
		CoopSignalMeshes.Add(WS2GroundBars::CreateMesh(*this, SceneRoot, Cube, Material, *MeshName, SlotColor(SlotIndex)));
	}
}

void AWS2Crowd::ClearCoopSignalRender()
{
	for (UInstancedStaticMeshComponent* Mesh : CoopSignalMeshes)
	{
		if (Mesh && Mesh->GetInstanceCount() > 0)
		{
			Mesh->ClearInstances();
		}
	}
}

void AWS2Crowd::EmitCoopSignalCue(WS2CoopSignals::EKind Kind, int32 Slot, const FVector& WorldOrigin)
{
	if (!HasAuthority() || !GetWorld() || !IsValidKind(Kind))
	{
		return;
	}
	const double Now = CoopSignalNow();
	FWS2CoopSignalCue& Cue = CoopSignalCues.AddDefaulted_GetRef();
	Cue.Serial = ++NextCoopSignalSerial;
	Cue.Kind = static_cast<uint8>(Kind);
	Cue.Slot = static_cast<uint8>(FMath::Clamp(Slot, 0, SlotCount - 1));
	Cue.Origin = FVector(WorldOrigin.X, WorldOrigin.Y, 0.0);
	Cue.StartedAt = static_cast<float>(Now);
	Cue.EndsAt = static_cast<float>(Now + Style(Kind).Duration);
	ForceNetUpdate();
}

void AWS2Crowd::RenderCoopSignals()
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer || CoopSignalMeshes.Num() != 1 + AccentLayers)
	{
		return;
	}
	const double Now = CoopSignalNow();
	const AWS2GameState* State = World->GetGameState<AWS2GameState>();
	const bool bActiveRun = State && State->bRunStarted && State->Outcome == EWS2RunOutcome::InProgress;
	const bool bCoopRoster = bActiveRun && State->Players.Num() > 1;
	bool bHasPersistentMarker = false;
	if (bCoopRoster)
	{
		for (const FWS2CoopPlayer& MarkerRow : State->Players)
		{
			if (MarkerRow.bDown || MarkerRow.bZugabeReady || !MarkerRow.WorldPos.IsNearlyZero(1.0))
			{
				bHasPersistentMarker = true;
				break;
			}
		}
	}
	if ((!bActiveRun || CoopSignalCues.IsEmpty()) && !bHasPersistentMarker)
	{
		if (!CoopSignalMeshes.IsEmpty() && CoopSignalMeshes[0] && CoopSignalMeshes[0]->GetInstanceCount() > 0)
		{
			ClearCoopSignalRender();
		}
		return;
	}
	const bool bReduceFlash = WS2InterfaceStyle::ReduceFlashEnabled();
	TArray<FTransform> Outline;
	Outline.Reserve(64);
	TArray<FTransform> Accents[AccentLayers];
	for (int32 Layer = 0; Layer < AccentLayers; ++Layer)
	{
		Accents[Layer].Reserve(24);
	}

	if (bActiveRun)
	for (const FWS2CoopSignalCue& Cue : CoopSignalCues)
	{
		const float Start = Cue.StartedAt;
		const float End = Cue.EndsAt;
		if (End <= Start || Now < Start || Now >= End || !IsValidKind(static_cast<int32>(Cue.Kind)))
		{
			continue;
		}
		const EKind Kind = static_cast<EKind>(Cue.Kind);
		const FStyle& Entry = Style(Kind);
		const int32 KindIndex = FMath::Clamp(static_cast<int32>(Kind), 0, KindCount - 1);
		const int32 SlotIndex = FMath::Clamp(static_cast<int32>(Cue.Slot), 0, SlotCount - 1);
		const float Age = static_cast<float>(Now - Start);
		const float Duration = End - Start;
		const float Progress = FMath::Clamp(Age / Duration, 0.f, 1.f);
		const float Envelope = PulseEnvelope(Age, Duration, bReduceFlash);
		const float Pulse = 1.f + (Entry.PulseScale - 1.f) * Envelope;
		const FVector2D Center(Cue.Origin.X, Cue.Origin.Y);
		const double Rotation = Progress * 0.9 + KindIndex * 0.6;
		const double Radius = 58.0 * Pulse;
		const double BeamHeight = FMath::Max(0.08, (0.22 + 0.68 * Envelope) * Entry.PulseScale);
		WS2GroundBars::FBarSink Sink{Outline, Accents[KindIndex]};
		WS2GroundBars::AddArc(Sink, Center, Radius + 20.0 + 46.0 * Progress, 0.0, 2.0 * PI, 4.6, GroundZ, Plate, 16);
		BuildCoopEmblem(Sink, Entry.Emblem, Center, Radius * 0.80, Rotation, GroundZ + 0.04, Plate);
		switch (Kind)
		{
		case EKind::Down:
			WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.30, Rotation + PI * 0.25),
				WS2GroundBars::Polar(Center, Radius * 0.96, Rotation + PI * 0.25), 5.2, GroundZ + 0.05, BeamHeight);
			WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.30, Rotation - PI * 0.25),
				WS2GroundBars::Polar(Center, Radius * 0.96, Rotation - PI * 0.25), 5.2, GroundZ + 0.05, BeamHeight);
			break;
		case EKind::Revive:
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const double Angle = Rotation + Index * PI * 0.5 + PI * 0.25;
				WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.72, Angle),
					WS2GroundBars::Polar(Center, Radius * 1.40, Angle), 4.4, GroundZ + 0.05, BeamHeight * 0.88);
			}
			break;
		case EKind::Ready:
			for (int32 Index = 0; Index < 3; ++Index)
			{
				const double Angle = Rotation + Index * PI / 3.0;
				WS2GroundBars::AddArc(Sink, Center, Radius * (1.05 + 0.10 * Index), Angle, Angle + PI * 0.55,
					4.2, GroundZ + 0.05, BeamHeight * 0.72, 6);
			}
			break;
		case EKind::Slap:
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const double Angle = Rotation + Index * PI * 0.5;
				WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.55, Angle),
					WS2GroundBars::Polar(Center, Radius * 1.48, Angle), 4.8, GroundZ + 0.05, BeamHeight * 0.95);
			}
			break;
		case EKind::Ability:
			WS2GroundBars::AddArc(Sink, Center, Radius * 1.30, 0.0, 2.0 * PI, 4.4, GroundZ + 0.05, BeamHeight * 0.70, 14);
			for (int32 Index = 0; Index < 6; ++Index)
			{
				const double Angle = Rotation + Index * PI / 3.0;
				WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 1.30, Angle),
					WS2GroundBars::Polar(Center, Radius * 1.72, Angle), 4.0, GroundZ + 0.05, BeamHeight);
			}
			break;
		case EKind::ZugabeReady:
			for (int32 Index = 0; Index < 8; ++Index)
			{
				const double Angle = Rotation + Index * PI * 0.25;
				const double Ray = Radius * (1.10 + 0.16 * (Index % 2));
				WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Ray, Angle), WS2GroundBars::Polar(Center, Ray + 22.0, Angle),
					4.4, GroundZ + 0.05, BeamHeight);
			}
			break;
		case EKind::Zugabe:
			WS2GroundBars::AddArc(Sink, Center, Radius * 1.18, 0.0, 2.0 * PI, 5.6, GroundZ + 0.05, BeamHeight * 0.80, 14);
			WS2GroundBars::AddArc(Sink, Center, Radius * 1.62, Rotation, Rotation + PI * 1.4, 5.0, GroundZ + 0.05, BeamHeight, 10);
			WS2GroundBars::AddBar(Sink, WS2GroundBars::Polar(Center, Radius * 0.20, Rotation + PI * 0.5),
				WS2GroundBars::Polar(Center, Radius * 1.62, Rotation + PI * 0.5), 5.2, GroundZ + 0.05, BeamHeight * 1.05);
			break;
		case EKind::Evade:
			WS2GroundBars::AddArc(Sink, Center, Radius * 1.25, Rotation + 0.3, Rotation + PI * 0.95, 4.6,
				GroundZ + 0.05, BeamHeight * 0.78, 9);
			WS2GroundBars::AddArc(Sink, Center, Radius * 1.55, Rotation + 0.7, Rotation + PI * 1.15, 4.0,
				GroundZ + 0.05, BeamHeight * 0.90, 9);
			break;
		default:
			break;
		}
		const double SlotRadius = Radius + 58.0;
		WS2GroundBars::FBarSink SlotSink{Outline, Accents[KindCount + SlotIndex]};
		for (int32 Segment = 0; Segment < 4; ++Segment)
		{
			const double SegmentStart = Segment * PI * 0.5 + 0.18;
			WS2GroundBars::AddArc(SlotSink, Center, SlotRadius, SegmentStart, SegmentStart + PI * 0.5 - 0.36,
				3.8, GroundZ + 0.02, BeamHeight * 0.45, 5);
		}
	}

	if (bCoopRoster)
	{
		for (const FWS2CoopPlayer& PlayerRow : State->Players)
		{
			const FVector2D Center(PlayerRow.WorldPos.X, PlayerRow.WorldPos.Y);
			const int32 SlotIndex = FMath::Clamp(PlayerRow.Slot, 0, SlotCount - 1);
			WS2GroundBars::FBarSink SlotSink{Outline, Accents[KindCount + SlotIndex]};
			WS2GroundBars::AddArc(SlotSink, Center, 64.0, 0.0, 2.0 * PI, 3.6, GroundZ, Plate, 18);
			if (PlayerRow.bDown)
			{
				const float Remaining = FMath::Max(0.f, static_cast<float>(PlayerRow.ReviveAt - Now));
				const float Progress = FMath::Clamp(1.f - Remaining / FMath::Max(0.01f, DownReviveSeconds), 0.f, 1.f);
				WS2GroundBars::FBarSink DownSink{Outline, Accents[static_cast<int32>(EKind::Down)]};
				WS2GroundBars::AddArc(DownSink, Center, 92.0, 0.0, 2.0 * PI, 1.8, GroundZ + 0.02, Plate, 20);
				WS2GroundBars::AddArc(DownSink, Center, 82.0, 0.0, 2.0 * PI, 5.0, GroundZ + 0.02, Plate, 20);
				if (Progress > 0.001f)
				{
					WS2GroundBars::AddArc(DownSink, Center, 92.0, -PI * 0.5, -PI * 0.5 + 2.0 * PI * Progress,
						6.2, GroundZ + 0.03, Plate, FMath::Max(2, FMath::CeilToInt(20 * Progress)));
				}
				BuildCoopEmblem(DownSink, WS2CoopSignals::EEmblem::DownCross, Center, 56.0, 0.0, GroundZ + 0.04, Plate);
			}
			if (PlayerRow.bZugabeReady && !PlayerRow.bDown)
			{
				WS2GroundBars::FBarSink ZugabeSink{Outline, Accents[static_cast<int32>(EKind::ZugabeReady)]};
				WS2GroundBars::AddArc(ZugabeSink, Center, 78.0, 0.0, 2.0 * PI, 3.4, GroundZ + 0.02, Plate, 18);
				for (int32 Pip = 0; Pip < 4; ++Pip)
				{
					const double Angle = Pip * PI * 0.5 + PI * 0.25;
					WS2GroundBars::AddBar(ZugabeSink, WS2GroundBars::Polar(Center, 82.0, Angle), WS2GroundBars::Polar(Center, 98.0, Angle),
						5.0, GroundZ + 0.03, 0.10);
				}
			}
		}
	}

	WS2GroundBars::FlushMesh(CoopSignalMeshes[0], Outline);
	for (int32 Layer = 0; Layer < AccentLayers; ++Layer)
	{
		WS2GroundBars::FlushMesh(CoopSignalMeshes[1 + Layer], Accents[Layer]);
	}
}
