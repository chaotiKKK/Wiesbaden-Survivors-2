#pragma once

#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"

inline void ApplyMeshyHeroMaterial(USkeletalMeshComponent& Rig)
{
	UMaterialInterface* Material = nullptr;
	if (const USkeletalMesh* Mesh = Rig.GetSkeletalMeshAsset())
	{
		const FString Folder = FPaths::GetPath(Mesh->GetPathName());
		if (Folder.StartsWith(TEXT("/Game/Art/Invasion/Meshy/")))
		{
			const FString Path = Folder / TEXT("M_CharacterPBR.M_CharacterPBR");
			Material = LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn);
		}
	}
	// Keep the imported material when the folder has no Meshy override. Clearing
	// the slot turned the newly imported character into the default gray mesh.
	if (Material)
	{
		Rig.SetMaterial(0, Material);
	}
}

inline void ApplyHenryFurMaterial(USkeletalMeshComponent& Rig)
{
	// Henry ships without a texture; use the lit tint material so his fur reads
	// as brown instead of the imported white Material_0.
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Art/M_WS2WeaponTint.M_WS2WeaponTint"), nullptr, LOAD_NoWarn);
	if (!Base)
	{
		Base = LoadObject<UMaterialInterface>(nullptr,
			TEXT("/Game/Art/M_WS2Color.M_WS2Color"), nullptr, LOAD_NoWarn);
	}
	if (!Base)
	{
		return;
	}
	UMaterialInstanceDynamic* Fur = UMaterialInstanceDynamic::Create(Base, &Rig);
	if (!Fur)
	{
		return;
	}
	Fur->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.36f, 0.165f, 0.065f, 1.f));
	Fur->SetScalarParameterValue(TEXT("Roughness"), 0.85f);
	Fur->SetScalarParameterValue(TEXT("Metallic"), 0.f);
	const int32 Slots = FMath::Max(1, Rig.GetNumMaterials());
	for (int32 Slot = 0; Slot < Slots; ++Slot)
	{
		Rig.SetMaterial(Slot, Fur);
	}
}
