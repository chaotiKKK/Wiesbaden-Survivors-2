#pragma once

#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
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
