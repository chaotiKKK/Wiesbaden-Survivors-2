#include "CoreMinimal.h"
#include "Engine/StaticMesh.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * The Waechter hull is tinted one colour per material slot. A bulk re-import
 * that drops the FBX materials collapses the slots without any error, and the
 * sentinel silently returns to a single-colour shape. These assertions make
 * that failure loud instead of cosmetic.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2SentinelHullTest, "WS2.Enemies.SentinelHull",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2SentinelHullTest::RunTest(const FString& Parameters)
{
	const UStaticMesh* Hull = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Game/Art/Enemies/SM_SentinelShell.SM_SentinelShell"));
	if (!TestNotNull(TEXT("the sentinel hull loads"), Hull))
	{
		return false;
	}

	TestEqual(TEXT("one material slot per authored part"), Hull->GetStaticMaterials().Num(), 3);
#if WITH_EDITORONLY_DATA
	TestEqual(TEXT("the hull ships without generated LODs"), Hull->GetNumSourceModels(), 1);
#endif

	const FBoxSphereBounds Bounds = Hull->GetBounds();
	TestTrue(TEXT("the hull is flat enough to read from the arena camera"),
		Bounds.BoxExtent.Z < Bounds.BoxExtent.X * 0.5);
	TestTrue(TEXT("the hull keeps the arena footprint"), Bounds.BoxExtent.X > 10.0);

#if WITH_EDITOR
	// A range, not an exact count: the contract is the slot layout, and an art
	// pass may add or drop a few triangles without breaking it.
	const int32 Triangles = Hull->GetNumTriangles(0);
	TestTrue(TEXT("the hull stays a cheap blockout mesh"), Triangles >= 150 && Triangles <= 600);
#endif
	return true;
}

#endif
