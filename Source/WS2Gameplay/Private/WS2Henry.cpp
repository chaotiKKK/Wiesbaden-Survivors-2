#include "WS2Henry.h"
#include "WS2ProofCompat.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"
#include "UnrealClient.h"
#include "WS2Arena.h"
#include "WS2Crowd.h"
#include "WS2GameMode.h"
#include "WS2HeroRigMaterial.h"
#include "WS2PackageTrace.h"
#include "WS2PlayerPawn.h"

DEFINE_LOG_CATEGORY_STATIC(LogWS2Henry, Log, All);

namespace
{
	constexpr float HenryFollowDistance = 68.f;
	constexpr float HenryFollowSide = 24.f;
	constexpr float HenryMoveSpeed = 280.f;
	constexpr float HenryChaseRange = 520.f;
	constexpr float HenryBiteRange = 30.f;
	constexpr float HenryBiteDamage = 6.f;
	constexpr float HenryBiteCooldown = 1.5f;
	constexpr float HenryBiteSlow = 0.25f;
	constexpr float HenryBiteStun = 0.12f;
	constexpr float HenryBiteDuration = 0.28f;
	constexpr float HenryZ = 18.f;
	constexpr float HenryRadius = 14.f;
}

AWS2Henry::AWS2Henry()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(true);
	bAlwaysRelevant = true;
	SetCanBeDamaged(false);
	NetUpdateFrequency = 20.f;
	MinNetUpdateFrequency = 10.f;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Rig = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("HenryRig"));
	Rig->SetupAttachment(Root);
	Rig->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Rig->SetGenerateOverlapEvents(false);
	Rig->SetVisibility(false);
	Rig->SetAnimationMode(EAnimationMode::AnimationSingleNode);

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	auto MakePart = [this](const TCHAR* PartName, UStaticMesh* Mesh, USceneComponent* Parent,
		const FVector& Location, const FVector& Scale, const FRotator& Rotation)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(Mesh);
		Part->SetRelativeLocation(Location);
		Part->SetRelativeScale3D(Scale);
		Part->SetRelativeRotation(Rotation);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCastShadow(true);
		return Part;
	};

	Body = MakePart(TEXT("Body"), Cube, Root, FVector(0.f, 0.f, 0.f), FVector(0.36f, 0.18f, 0.15f), FRotator::ZeroRotator);
	Sweater = MakePart(TEXT("Sweater"), Cube, Root, FVector(-2.f, 0.f, 3.f), FVector(0.30f, 0.20f, 0.11f), FRotator::ZeroRotator);
	Head = MakePart(TEXT("Head"), Sphere, Root, FVector(19.f, 0.f, 7.f), FVector(0.14f, 0.14f, 0.14f), FRotator::ZeroRotator);
	EarLeft = MakePart(TEXT("EarLeft"), Cube, Root, FVector(17.f, 9.f, 8.f), FVector(0.035f, 0.025f, 0.09f), FRotator(0.f, 0.f, -18.f));
	EarRight = MakePart(TEXT("EarRight"), Cube, Root, FVector(17.f, -9.f, 8.f), FVector(0.035f, 0.025f, 0.09f), FRotator(0.f, 0.f, 18.f));
	Tail = MakePart(TEXT("Tail"), Cylinder, Root, FVector(-20.f, 0.f, 5.f), FVector(0.025f, 0.025f, 0.15f), FRotator(0.f, 0.f, -58.f));
	Nose = MakePart(TEXT("Nose"), Sphere, Root, FVector(27.f, 0.f, 5.f), FVector(0.04f, 0.035f, 0.03f), FRotator::ZeroRotator);
	Legs.Add(MakePart(TEXT("LegFrontLeft"), Cylinder, Root, FVector(11.f, 7.f, -8.f), FVector(0.035f, 0.035f, 0.075f), FRotator::ZeroRotator));
	Legs.Add(MakePart(TEXT("LegFrontRight"), Cylinder, Root, FVector(11.f, -7.f, -8.f), FVector(0.035f, 0.035f, 0.075f), FRotator::ZeroRotator));
	Legs.Add(MakePart(TEXT("LegBackLeft"), Cylinder, Root, FVector(-12.f, 7.f, -8.f), FVector(0.035f, 0.035f, 0.075f), FRotator::ZeroRotator));
	Legs.Add(MakePart(TEXT("LegBackRight"), Cylinder, Root, FVector(-12.f, -7.f, -8.f), FVector(0.035f, 0.035f, 0.075f), FRotator::ZeroRotator));
}

void AWS2Henry::BeginPlay()
{
	Super::BeginPlay();
	OwnerPawn = Cast<AWS2PlayerPawn>(GetOwner());
	GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;
	if (GameMode)
	{
		Crowd = GameMode->GetCrowd();
		Arena = GameMode->GetArena();
	}
	if (OwnerPawn)
	{
		DogArena = OwnerPawn->GetArenaPos();
	}
	BodyBase = Body ? Body->GetRelativeLocation() : FVector::ZeroVector;
	HeadBase = Head ? Head->GetRelativeLocation() : FVector::ZeroVector;
	TailBase = Tail ? Tail->GetRelativeRotation() : FRotator::ZeroRotator;
	LoadSkeletalRig();
	ApplyColors();
	if (WS2_PROOF_FLAG("ws2henryproof"))
	{
		ProofClipIndex = 0;
		NextProofAt = GetWorld()->GetTimeSeconds() + 2.f;
	}
}

void AWS2Henry::SetPrimitiveVisible(bool bVisible)
{
	auto Show = [bVisible](UStaticMeshComponent* Part)
	{
		if (Part)
		{
			Part->SetVisibility(bVisible);
		}
	};
	Show(Body);
	Show(Sweater);
	Show(Head);
	Show(EarLeft);
	Show(EarRight);
	Show(Tail);
	Show(Nose);
	for (const TObjectPtr<UStaticMeshComponent>& Leg : Legs)
	{
		Show(Leg);
	}
}

void AWS2Henry::LoadSkeletalRig()
{
	if (GetNetMode() == NM_DedicatedServer || !Rig)
	{
		return;
	}
	USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr,
		TEXT("/Game/Art/Invasion/Meshy/Henry/SK_Henry.SK_Henry"), nullptr, LOAD_NoWarn);
	if (!Mesh)
	{
		UE_LOG(LogWS2Henry, Warning, TEXT("HENRY RIG mesh=missing fallback=primitive"));
		return;
	}
	Rig->SetSkeletalMeshAsset(Mesh);
	ApplyMeshyHeroMaterial(*Rig);
	ApplyHenryFurMaterial(*Rig);
	const FBoxSphereBounds Bounds = Mesh->GetImportedBounds();
	const float TargetHeight = 58.6f;
	const float Scale = TargetHeight / FMath::Max(1.f, static_cast<float>(Bounds.BoxExtent.Z * 2.0));
	Rig->SetRelativeScale3D(FVector(Scale));
	Rig->SetRelativeLocation(FVector(0.f, 0.f,
		(Bounds.BoxExtent.Z - Bounds.Origin.Z) * Scale - HenryZ));
	Rig->SetRelativeRotation(FRotator::ZeroRotator);
	Rig->RefreshBoneTransforms();

	// The authoring file is Z-up and points along its local axis. Rotate the
	// rig so the head bone points along the actor's forward (+X) axis.
	const int32 HeadBone = Rig->GetBoneIndex(TEXT("head"));
	const int32 HipsBone = Rig->GetBoneIndex(TEXT("hips"));
	float ForwardOffset = 0.f;
	if (HeadBone != INDEX_NONE && HipsBone != INDEX_NONE)
	{
		const FVector HeadDir = Rig->GetBoneLocation(FName(TEXT("head")), EBoneSpaces::ComponentSpace)
			- Rig->GetBoneLocation(FName(TEXT("hips")), EBoneSpaces::ComponentSpace);
		if (!HeadDir.IsNearlyZero())
		{
			ForwardOffset = -FMath::RadiansToDegrees(FMath::Atan2(HeadDir.Y, HeadDir.X));
		}
	}
	Rig->SetRelativeRotation(FRotator(0.f, ForwardOffset, 0.f));

	auto LoadClip = [](const TCHAR* Suffix)
	{
		const FString Asset = FString::Printf(TEXT("SK_Henry_%s"), Suffix);
		return LoadObject<UAnimSequence>(nullptr,
			*FString::Printf(TEXT("/Game/Art/Invasion/Meshy/Henry/%s.%s"), *Asset, *Asset), nullptr, LOAD_NoWarn);
	};
	IdleClip = LoadClip(TEXT("Idle"));
	WalkClip = LoadClip(TEXT("Walk"));
	RunClip = LoadClip(TEXT("Run"));
	GrowlClip = LoadClip(TEXT("Growl"));
	LungeClip = LoadClip(TEXT("Lunge"));
	bSkeletalReady = IdleClip != nullptr;
	if (!bSkeletalReady)
	{
		UE_LOG(LogWS2Henry, Warning, TEXT("HENRY RIG mesh=%s idle=missing fallback=primitive"), *Mesh->GetName());
		return;
	}
	SetPrimitiveVisible(false);
	Rig->SetVisibility(true);
	PlayClip(IdleClip, true);
	WS2PackageTrace::Write(FString::Printf(
		TEXT("HENRY RIG mesh=%s bones=%d clips=idle:%d,walk:%d,run:%d,growl:%d,lunge:%d height=%.1f scale=%.3f forwardOffset=%.1f fur=brown material=%s"),
		*Mesh->GetName(), Mesh->GetRefSkeleton().GetNum(), IdleClip ? 1 : 0, WalkClip ? 1 : 0,
		RunClip ? 1 : 0, GrowlClip ? 1 : 0, LungeClip ? 1 : 0, TargetHeight, Scale, ForwardOffset,
		*GetPathNameSafe(Rig->GetMaterial(0))));
}

void AWS2Henry::PlayClip(UAnimSequence* Clip, bool bLoop)
{
	if (!Rig || !Clip)
	{
		return;
	}
	Rig->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	Rig->PlayAnimation(Clip, bLoop);
	Rig->SetPlayRate(1.f);
	CurrentClip = Clip;
}

void AWS2Henry::PlayProofClip(const FString& ClipName)
{
	UAnimSequence* Clip = nullptr;
	if (ClipName.Equals(TEXT("Idle"), ESearchCase::IgnoreCase)) Clip = IdleClip;
	else if (ClipName.Equals(TEXT("Walk"), ESearchCase::IgnoreCase)) Clip = WalkClip;
	else if (ClipName.Equals(TEXT("Run"), ESearchCase::IgnoreCase)) Clip = RunClip;
	else if (ClipName.Equals(TEXT("Growl"), ESearchCase::IgnoreCase)) Clip = GrowlClip;
	else if (ClipName.Equals(TEXT("Lunge"), ESearchCase::IgnoreCase)) Clip = LungeClip;
	if (!Clip)
	{
		UE_LOG(LogWS2Henry, Warning, WS2_PROOF_TEXT(TEXT("HENRY PROOF clip=%s missing"), TEXT("%s")), *ClipName);
		return;
	}
	PlayClip(Clip, false);
	WS2PackageTrace::Write(FString::Printf(WS2_PROOF_TEXT(TEXT("HENRY PROOF clip=%s asset=%s rig=%d"), TEXT("%s%s%d")),
		*ClipName, *Clip->GetName(), bSkeletalReady ? 1 : 0));
}

bool AWS2Henry::HasSkeletalRig() const
{
	return bSkeletalReady;
}

void AWS2Henry::UpdateClipProof(float Now)
{
	static const TCHAR* const Clips[] = {TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Growl"), TEXT("Lunge")};
	if (ProofClipIndex < 0 || ProofClipIndex >= UE_ARRAY_COUNT(Clips) || Now < NextProofAt)
	{
		return;
	}
	const TCHAR* Clip = Clips[ProofClipIndex];
	PlayProofClip(Clip);
	const FString Shot = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Screenshots"), TEXT("Characters"),
		FString::Printf(TEXT("Henry_%s"), Clip));
	FScreenshotRequest::RequestScreenshot(Shot, true, false);
	WS2PackageTrace::Write(FString::Printf(TEXT("HENRY SHOT screenshot=%s"), *Shot));
	++ProofClipIndex;
	NextProofAt = Now + 1.4f;
}

void AWS2Henry::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWS2Henry, TargetSlot);
	DOREPLIFETIME(AWS2Henry, AttackSerial);
}

void AWS2Henry::OnRep_AttackSerial()
{
	if (const UWorld* World = GetWorld())
	{
		ClientBiteUntil = World->GetTimeSeconds() + HenryBiteDuration;
	}
}

void AWS2Henry::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!OwnerPawn)
	{
		OwnerPawn = Cast<AWS2PlayerPawn>(GetOwner());
	}
	if (!OwnerPawn)
	{
		if (HasAuthority())
		{
			Destroy();
		}
		return;
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		Animate(DeltaSeconds);
	}
	if (!HasAuthority())
	{
		return;
	}
	if (!GameMode)
	{
		GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWS2GameMode>() : nullptr;
	}
	if (GameMode)
	{
		if (!Crowd)
		{
			Crowd = GameMode->GetCrowd();
		}
		if (!Arena)
		{
			Arena = GameMode->GetArena();
		}
	}
	if (!GameMode || !Crowd || !Arena || GameMode->HasFinishedRun())
	{
		Destroy();
		return;
	}
	ServerTick(DeltaSeconds);
}

void AWS2Henry::ServerTick(float DeltaSeconds)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const FVector2D OwnerPosition = OwnerPawn->GetArenaPos();
	if (OwnerPawn->bDown)
	{
		CurrentTarget = INDEX_NONE;
		TargetSlot = INDEX_NONE;
		MoveDog(FollowPosition(OwnerPosition), DeltaSeconds);
		return;
	}

	if (CurrentTarget != INDEX_NONE)
	{
		const TArray<AWS2Crowd::FEnemy>& Enemies = Crowd->GetEnemies();
		if (!Enemies.IsValidIndex(CurrentTarget) || !Enemies[CurrentTarget].bAlive || Enemies[CurrentTarget].Hp <= 0.f
			|| (Enemies[CurrentTarget].Pos - OwnerPosition).SizeSquared() > FMath::Square(HenryChaseRange + 160.f))
		{
			CurrentTarget = INDEX_NONE;
			TargetSlot = INDEX_NONE;
		}
	}
	if (CurrentTarget == INDEX_NONE && Now >= NextRetargetAt)
	{
		CurrentTarget = PickTarget(OwnerPosition);
		NextRetargetAt = Now + 0.35f;
		TargetSlot = CurrentTarget;
	}

	FVector2D Goal = FollowPosition(OwnerPosition);
	if (CurrentTarget != INDEX_NONE)
	{
		const TArray<AWS2Crowd::FEnemy>& Enemies = Crowd->GetEnemies();
		Goal = Enemies[CurrentTarget].Pos;
		if (FVector2D::Distance(DogArena, Goal) <= HenryBiteRange && Now >= NextAttackAt)
		{
			Bite(CurrentTarget, Now);
			CurrentTarget = INDEX_NONE;
		}
	}
	MoveDog(Goal, DeltaSeconds);
}

int32 AWS2Henry::PickTarget(const FVector2D& OwnerPosition) const
{
	if (!Crowd)
	{
		return INDEX_NONE;
	}
	const TArray<AWS2Crowd::FEnemy>& Enemies = Crowd->GetEnemies();
	const float MaxDistanceSquared = FMath::Square(HenryChaseRange);
	TArray<int32, TInlineAllocator<48>> Candidates;
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		const AWS2Crowd::FEnemy& Enemy = Enemies[Index];
		if (Enemy.bAlive && Enemy.Hp > 0.f && (Enemy.Pos - OwnerPosition).SizeSquared() <= MaxDistanceSquared)
		{
			Candidates.Add(Index);
		}
	}
	return Candidates.Num() > 0 ? Candidates[FMath::RandRange(0, Candidates.Num() - 1)] : INDEX_NONE;
}

FVector2D AWS2Henry::FollowPosition(const FVector2D& OwnerPosition) const
{
	const FVector2D Aim = OwnerPawn ? OwnerPawn->GetAimDir() : FVector2D(1.f, 0.f);
	const FVector2D Right(-Aim.Y, Aim.X);
	const FVector2D Desired = OwnerPosition - Aim * HenryFollowDistance + Right * HenryFollowSide;
	return Arena ? Arena->ClampToBounds(Desired, HenryRadius) : Desired;
}

void AWS2Henry::MoveDog(const FVector2D& Goal, float DeltaSeconds)
{
	const FVector2D ToGoal = Goal - DogArena;
	const float Distance = ToGoal.Size();
	const float Step = FMath::Min(Distance, HenryMoveSpeed * DeltaSeconds);
	if (Distance > UE_KINDA_SMALL_NUMBER)
	{
		DogArena += ToGoal / Distance * Step;
	}
	VisualSpeed = DeltaSeconds > KINDA_SMALL_NUMBER ? Step / DeltaSeconds : 0.f;
	if (Arena)
	{
		DogArena = Arena->ClampToBounds(DogArena, HenryRadius);
	}
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	float Z = HenryZ;
	if (Now < BiteUntil)
	{
		Z += FMath::Sin(FMath::Clamp((BiteUntil - Now) / HenryBiteDuration, 0.f, 1.f) * PI) * 10.f;
	}
	const FVector2D World = Arena ? Arena->ArenaToWorld(DogArena) : DogArena;
	SetActorLocation(FVector(World.X, World.Y, Z), false, nullptr, ETeleportType::None);
	if (CurrentTarget != INDEX_NONE && Crowd && Crowd->GetEnemies().IsValidIndex(CurrentTarget))
	{
		const FVector2D Facing = Crowd->GetEnemies()[CurrentTarget].Pos - DogArena;
		if (Facing.SizeSquared() > 1.f)
		{
			SetActorRotation(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Facing.Y, Facing.X)), 0.f));
		}
	}
}

void AWS2Henry::Bite(int32 TargetIndex, float Now)
{
	if (!Crowd)
	{
		return;
	}
	const TArray<AWS2Crowd::FEnemy>& Enemies = Crowd->GetEnemies();
	if (!Enemies.IsValidIndex(TargetIndex))
	{
		return;
	}
	const AWS2Crowd::FEnemy& Target = Enemies[TargetIndex];
	if (!OwnerPawn) OwnerPawn = Cast<AWS2PlayerPawn>(GetOwner());
	// Besitzer weitergeben, aber bewusst ohne Waffen-Herkunft: Henry ist kein
	// Waffenschaden, er wird pro Spieler als ohne Zuordnung gefuehrt.
	const int32 Hits = Crowd->DamageArea(Target.Pos, 24.f, HenryBiteDamage, false, FString(), HenryBiteSlow,
		0.f, HenryBiteStun, 0.f, nullptr, EWS2WeaponStyle::Steel, false, 14.f,
		OwnerPawn.Get(), 0, FString());
	++AttackSerial;
	BiteUntil = Now + HenryBiteDuration;
	NextAttackAt = Now + HenryBiteCooldown;
	TargetSlot = INDEX_NONE;
	WS2PackageTrace::Write(FString::Printf(TEXT("HENRY BITE owner=%s target=%d hits=%d damage=%.1f"),
		*GetNameSafe(OwnerPawn), TargetIndex, Hits, HenryBiteDamage));
}

void AWS2Henry::Animate(float DeltaSeconds)
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (bSkeletalReady && !HasAuthority())
	{
		const FVector Location = GetActorLocation();
		if (bVisualLocationReady && DeltaSeconds > KINDA_SMALL_NUMBER)
		{
			VisualSpeed = FVector::Dist2D(Location, LastVisualLocation) / DeltaSeconds;
		}
		LastVisualLocation = Location;
		bVisualLocationReady = true;
	}
	if (bSkeletalReady)
	{
		if (ProofClipIndex >= 0)
		{
			UpdateClipProof(Now);
			return;
		}
		const bool bBite = Now < FMath::Max(BiteUntil, ClientBiteUntil);
		UAnimSequence* Desired = IdleClip;
		if (bBite && LungeClip)
		{
			Desired = LungeClip;
		}
		else if (VisualSpeed > 120.f && RunClip)
		{
			Desired = RunClip;
		}
		else if (VisualSpeed > 4.f && WalkClip)
		{
			Desired = WalkClip;
		}
		if (Desired != CurrentClip)
		{
			PlayClip(Desired, !bBite);
		}
		if (Rig && Desired != IdleClip)
		{
			Rig->SetPlayRate(Desired == RunClip ? FMath::Clamp(VisualSpeed / 345.f, 0.8f, 1.5f)
				: FMath::Clamp(VisualSpeed / 70.f, 0.8f, 1.6f));
		}
		return;
	}

	const float BiteEnd = FMath::Max(BiteUntil, ClientBiteUntil);
	const float BiteAlpha = Now < BiteEnd
		? FMath::Sin(FMath::Clamp(1.f - (BiteEnd - Now) / HenryBiteDuration, 0.f, 1.f) * PI)
		: 0.f;
	if (Body)
	{
		Body->SetRelativeLocation(BodyBase + FVector(0.f, 0.f, BiteAlpha * 4.f));
	}
	if (Head)
	{
		Head->SetRelativeLocation(HeadBase + FVector(BiteAlpha * 8.f, 0.f, BiteAlpha * 3.f));
	}
	if (Tail)
	{
		Tail->SetRelativeRotation(TailBase + FRotator(0.f, FMath::Sin(Now * 9.f) * 14.f, 0.f));
	}
}

void AWS2Henry::ApplyColors()
{
	if (bSkeletalReady)
	{
		return;
	}
	// The engine basic-shape material ships with the Nanite usage flag; the
	// project-wide color material does not. The resolved material and the
	// requested color are logged per part so the match screenshot can be
	// checked against the log instead of trusting the shader setup.
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"), nullptr, LOAD_NoWarn);
	if (!Base)
	{
		Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/M_WS2Color.M_WS2Color"));
	}
	if (!Base)
	{
		UE_LOG(LogWS2Henry, Warning, TEXT("HENRY MATERIAL base=none palette_skipped"));
		return;
	}
	auto Paint = [this, Base](UStaticMeshComponent* Part, const FLinearColor& Color)
	{
		if (!Part)
		{
			return;
		}
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, this);
		Material->SetVectorParameterValue(TEXT("Color"), Color);
		Part->SetMaterial(0, Material);
		const UMaterialInterface* Bound = Part->GetMaterial(0);
		UE_LOG(LogWS2Henry, Display,
			TEXT("HENRY MATERIAL part=%s base=%s bound=%s color=(%.3f,%.3f,%.3f) alpha=%.2f"),
			*Part->GetName(), *Base->GetName(), Bound ? *Bound->GetName() : TEXT("none"),
			Color.R, Color.G, Color.B, Color.A);
	};
	const FLinearColor Fur(0.42f, 0.20f, 0.10f);
	const FLinearColor SweaterCream(0.86f, 0.82f, 0.66f);
	Paint(Body, Fur);
	Paint(Sweater, SweaterCream);
	Paint(Head, Fur);
	Paint(EarLeft, Fur);
	Paint(EarRight, Fur);
	Paint(Tail, Fur);
	Paint(Nose, FLinearColor(0.08f, 0.05f, 0.04f));
	for (const TObjectPtr<UStaticMeshComponent>& Leg : Legs)
	{
		Paint(Leg, Fur);
	}
}
