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
	// Clear the previous Meshy override when a legacy mesh is selected.
	Rig.SetMaterial(0, Material);
}
