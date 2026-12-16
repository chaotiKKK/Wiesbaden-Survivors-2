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

/** Same character surface, with a small emissive lift for the dark dance stages. */
inline void ApplyDanceHeroMaterial(USkeletalMeshComponent& Rig)
{
	ApplyMeshyHeroMaterial(Rig);
	UMaterialInterface* Material = Rig.GetMaterial(0);
	if (Material)
	{
		const FString Folder = FPaths::GetPath(Material->GetPathName());
		const FString DancePath = Folder / TEXT("M_CharacterPBR_Dance.M_CharacterPBR_Dance");
		if (UMaterialInterface* DanceMaterial = LoadObject<UMaterialInterface>(nullptr, *DancePath, nullptr, LOAD_NoWarn))
		{
			Rig.SetMaterial(0, DanceMaterial);
			Material = DanceMaterial;
		}
	}
	if (!Material)
	{
		return;
	}
	FLinearColor Existing;
	if (Material->GetVectorParameterValue(FMaterialParameterInfo(TEXT("EmissiveColor")), Existing))
	{
		if (UMaterialInstanceDynamic* Dynamic = UMaterialInstanceDynamic::Create(Material, &Rig))
		{
			Dynamic->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(0.16f, 0.08f, 0.11f));
			Rig.SetMaterial(0, Dynamic);
		}
	}
}
