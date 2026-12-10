#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Misc/AutomationTest.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/SkeletalMeshRenderData.h"

namespace
{
	struct FWS2CandidateCharacter
	{
		const TCHAR* Name;
		const TCHAR* Mesh;
		int32 Bones;
		const TCHAR* Bone;
		const TCHAR* Clips[5];
		int32 ClipCount;
		float Height;
		float HeightTolerance;
		int32 LODVertices[3];
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2CharacterAssetTest, "WS2.Characters.CandidateAssets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2CharacterAssetTest::RunTest(const FString& Parameters)
{
	const FWS2CandidateCharacter Characters[] =
	{
		{ TEXT("Jasmin"), TEXT("/Game/Art/Invasion/Meshy/Jasmin/SK_Jasmin.SK_Jasmin"), 29, TEXT("hand_r"),
			{ TEXT("SK_Jasmin_Idle"), TEXT("SK_Jasmin_Walk"), TEXT("SK_Jasmin_Run") }, 3, 170.f, 1.f,
			{ 15408, 5208, 2946 } },
		{ TEXT("Ulrike"), TEXT("/Game/Art/Invasion/Meshy/Ulrike/SK_Ulrike.SK_Ulrike"), 29, TEXT("hand_r"),
			{ TEXT("SK_Ulrike_Idle"), TEXT("SK_Ulrike_Walk"), TEXT("SK_Ulrike_Run") }, 3, 170.f, 1.f,
			{ 15480, 5203, 2998 } },
		{ TEXT("Henry"), TEXT("/Game/Art/Invasion/Meshy/Henry/SK_Henry.SK_Henry"), 66, TEXT("head"),
			{ TEXT("SK_Henry_Idle"), TEXT("SK_Henry_Walk"), TEXT("SK_Henry_Run"), TEXT("SK_Henry_Growl"),
				TEXT("SK_Henry_Lunge") }, 5, 58.6f, 0.5f,
			{ 12559, 4393, 2527 } },
	};

	for (const FWS2CandidateCharacter& Character : Characters)
	{
		USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, Character.Mesh);
		if (!TestNotNull(FString::Printf(TEXT("%s skeletal mesh is imported"), Character.Name), Mesh))
		{
			continue;
		}
		TestEqual(FString::Printf(TEXT("%s has exactly %d bones"), Character.Name, Character.Bones),
			Mesh->GetRefSkeleton().GetNum(), Character.Bones);
		TestTrue(FString::Printf(TEXT("%s exposes the %s bone/socket"), Character.Name, Character.Bone),
			Mesh->GetRefSkeleton().FindBoneIndex(FName(Character.Bone)) != INDEX_NONE);
		const double Height = Mesh->GetImportedBounds().BoxExtent.Z * 2.0;
		TestTrue(FString::Printf(TEXT("%s arrived at the decided height (%.1f cm, expected %.1f)"),
			Character.Name, Height, Character.Height),
			FMath::IsNearlyEqual(Height, Character.Height, Character.HeightTolerance));
		TestTrue(FString::Printf(TEXT("%s has the three generated LODs"), Character.Name),
			Mesh->GetLODNum() >= 3 && Mesh->GetLODInfo(1) && Mesh->GetLODInfo(2));
		const FSkeletalMeshRenderData* RenderData = Mesh->GetResourceForRendering();
		if (TestNotNull(FString::Printf(TEXT("%s has skeletal render data"), Character.Name), RenderData))
		{
			for (int32 LOD = 0; LOD < 3; ++LOD)
			{
				if (!TestTrue(FString::Printf(TEXT("%s has render data for LOD%d"), Character.Name, LOD),
					RenderData->LODRenderData.IsValidIndex(LOD)))
				{
					continue;
				}
				TestEqual(FString::Printf(TEXT("%s LOD%d vertex count"), Character.Name, LOD),
					RenderData->LODRenderData[LOD].GetNumVertices(), Character.LODVertices[LOD]);
			}
		}

		for (int32 Index = 0; Index < Character.ClipCount; ++Index)
		{
			const FString Path = FString::Printf(TEXT("/Game/Art/Invasion/Meshy/%s/%s.%s"),
				Character.Name, Character.Clips[Index], Character.Clips[Index]);
			UAnimSequence* Clip = LoadObject<UAnimSequence>(nullptr, *Path);
			if (TestNotNull(FString::Printf(TEXT("%s clip %s is imported"), Character.Name, Character.Clips[Index]), Clip))
			{
				TestTrue(FString::Printf(TEXT("%s clip %s has a playable length"), Character.Name, Character.Clips[Index]),
					Clip->GetPlayLength() > 0.01f);
				if (Index == 0 && Character.Bones < 40)
				{
					const int32 ArmBone = Mesh->GetRefSkeleton().FindBoneIndex(TEXT("upperarm_r"));
					if (!TestTrue(FString::Printf(TEXT("%s exposes upperarm_r for the idle proof"), Character.Name),
						ArmBone != INDEX_NONE))
					{
						continue;
					}
					FTransform Pose;
					Clip->GetBoneTransform(Pose, FSkeletonPoseBoneIndex(ArmBone), FAnimExtractContext(0.f), true);
					const FTransform& Ref = Mesh->GetRefSkeleton().GetRefBonePose()[ArmBone];
					TestTrue(FString::Printf(TEXT("%s idle is not the rest/T-pose"), Character.Name),
						!Pose.GetRotation().Equals(Ref.GetRotation(), 0.01f));
				}
			}
		}
	}
	return true;
}

#endif
