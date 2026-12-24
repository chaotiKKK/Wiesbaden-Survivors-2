#include "WS2Arena.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WS2PackageTrace.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace
{
	struct FRimPalette
	{
		const TCHAR* ArenaId;
		uint32 Stone;
		uint32 Iron;
		uint32 Accent;
		uint32 Light;
	};

	// Darker stone and iron keep the rim behind figures and projectiles; brighter
	// light swatches keep lamps and landmarks readable at the arena edge.
	constexpr FRimPalette Palettes[] = {
		{TEXT("rheinufer"), 0x596D79, 0x2C3B43, 0x557F8C, 0xB6D0D5},
		{TEXT("labor"), 0x56646B, 0x2F3E4A, 0x67729C, 0xC0CBC2},
		{TEXT("neroberg"), 0x93876D, 0x354241, 0x6E816F, 0xD2C8AF},
		{TEXT("schlachthof"), 0x6B504B, 0x372E2F, 0x947357, 0xBA9D84},
	};

	const FName StoneSlot(TEXT("kit_stone"));
	const FName IronSlot(TEXT("kit_dark"));
	const FName AccentSlot(TEXT("kit_accent"));
	const FName LightSlot(TEXT("kit_light"));
	const FName PineSlot(TEXT("pine"));
	const FName WaterSlot(TEXT("trough_water"));
	const FName LensSlot(TEXT("lamp_lens"));

	struct FRimSwatch
	{
		uint32 Color;
		float Roughness;
		float Metallic;
		float Emission = 0.f;
	};

	const FRimPalette* FindPalette(const FString& ArenaId)
	{
		for (const FRimPalette& Palette : Palettes)
		{
			if (ArenaId == Palette.ArenaId)
			{
				return &Palette;
			}
		}
		return nullptr;
	}

	bool UsesLegacyRim()
	{
		static const bool bLegacyRim = FParse::Param(FCommandLine::Get(), TEXT("ws2legacyrim"));
		return bLegacyRim;
	}

	FName RecognizeSlot(FName Name)
	{
		// The separate FBX LOD sections keep Blender suffixes such as "_001".
		// FName keeps a leading-zero suffix in its plain string.
		FString Stem = Name.GetPlainNameString();
		int32 Separator = INDEX_NONE;
		if (Stem.FindLastChar(TEXT('_'), Separator) && Stem.Mid(Separator + 1).IsNumeric())
		{
			Stem = Stem.Left(Separator);
		}
		const FName Key(*Stem);
		if (Key == StoneSlot || Key == IronSlot || Key == AccentSlot ||
			Key == LightSlot || Key == PineSlot || Key == WaterSlot)
		{
			return Key;
		}
		return NAME_None;
	}

	FRimSwatch SurfaceFor(FName Slot, const FRimPalette& Palette)
	{
		if (Slot == IronSlot) return {Palette.Iron, 0.66f, 0.42f};
		if (Slot == AccentSlot) return {Palette.Accent, 0.72f, 0.18f};
		if (Slot == LightSlot) return {Palette.Light, 0.82f, 0.f};
		if (Slot == PineSlot) return {0x34483F, 0.94f, 0.f};
		if (Slot == WaterSlot) return {0x4C5752, 0.35f, 0.f};
		if (Slot == LensSlot) return {0xF0C987, 0.4f, 0.f, 0.34f};
		return {Palette.Stone, 0.84f, 0.f};
	}

	FLinearColor LinearRGB(uint32 Color)
	{
		return FLinearColor::FromSRGBColor(FColor(static_cast<uint8>(Color >> 16),
			static_cast<uint8>(Color >> 8), static_cast<uint8>(Color), 255));
	}

	UMaterialInterface* LoadRimMaterial()
	{
		static TWeakObjectPtr<UMaterialInterface> Cached;
		if (!Cached.IsValid())
		{
			Cached = LoadObject<UMaterialInterface>(nullptr,
				TEXT("/Game/Art/Arena/Rim/M_WS2ArenaRim.M_WS2ArenaRim"));
		}
		return Cached.Get();
	}
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2ArenaRimLodSlotsTest, "WS2.Arena.Rim.LodMaterialSlots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2ArenaRimLodSlotsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Base section keeps its stone swatch"), RecognizeSlot(FName(TEXT("kit_stone"))), StoneSlot);
	TestEqual(TEXT("A Blender LOD section uses the same iron swatch"),
		RecognizeSlot(FName(TEXT("kit_dark_001"))), IronSlot);
	TestEqual(TEXT("An Unreal numbered variant uses the same accent swatch"),
		RecognizeSlot(FName(TEXT("kit_accent_3"))), AccentSlot);
	TestEqual(TEXT("An unrelated suffix cannot give a material semantic meaning"),
		RecognizeSlot(FName(TEXT("kit_accent_custom"))), NAME_None);
	return true;
}
#endif

bool AWS2Arena::ApplyOpenRimMaterials(UStaticMeshComponent& Component, const FString& Piece)
{
	const FRimPalette* Palette = FindPalette(Def.Id);
	if (!Palette || bLegacyArenaLayout || UsesLegacyRim())
	{
		return false;
	}

	const UStaticMesh* Mesh = Component.GetStaticMesh();
	if (!Mesh || Mesh->GetStaticMaterials().IsEmpty())
	{
		++RimFallbackMeshes;
		return false;
	}
	TArray<FName, TInlineAllocator<4>> Slots;
	for (const FStaticMaterial& Material : Mesh->GetStaticMaterials())
	{
		FName Slot = RecognizeSlot(Material.MaterialSlotName);
#if WITH_EDITORONLY_DATA
		if (Slot.IsNone())
		{
			Slot = RecognizeSlot(Material.ImportedMaterialSlotName);
		}
#endif
		if (Slot.IsNone())
		{
			++RimFallbackMeshes;
			return false;
		}
		Slots.Add(Piece == TEXT("Lamp") && Slot == AccentSlot ? LensSlot : Slot);
	}

	UMaterialInterface* Base = LoadRimMaterial();
	if (!Base)
	{
		++RimFallbackMeshes;
		return false;
	}
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FName Slot = Slots[Index];
		TObjectPtr<UMaterialInstanceDynamic>& Instance = RimMaterialInstances.FindOrAdd(Slot);
		if (!Instance)
		{
			const FRimSwatch Swatch = SurfaceFor(Slot, *Palette);
			const FLinearColor Color = LinearRGB(Swatch.Color);
			Instance = UMaterialInstanceDynamic::Create(Base, this);
			Instance->SetVectorParameterValue(TEXT("RimColor"), Color);
			Instance->SetScalarParameterValue(TEXT("RimRoughness"), Swatch.Roughness);
			Instance->SetScalarParameterValue(TEXT("RimMetallic"), Swatch.Metallic);
			Instance->SetVectorParameterValue(TEXT("RimEmission"), Color * Swatch.Emission);
		}
		Component.SetMaterial(Index, Instance.Get());
	}
	++RimPaintedMeshes;
	RimPaintedLamps += Slots.Contains(LensSlot) ? 1 : 0;
	RimPaintedSlots += Slots.Num();
	return true;
}

void AWS2Arena::TraceOpenRimMaterials() const
{
	static const bool bTrace = FParse::Param(FCommandLine::Get(), TEXT("ws2rimtrace"));
	if (!bTrace)
	{
		return;
	}

	const bool bLegacy = bLegacyArenaLayout || UsesLegacyRim();
	const TCHAR* Mode = !FindPalette(Def.Id) ? TEXT("original")
		: bLegacy ? TEXT("legacy") : RimPaintedMeshes > 0 ? TEXT("painted") : TEXT("fallback");
	const TCHAR* RoleName = GetNetMode() == NM_Client ? TEXT("client") : (GetNetMode() == NM_Standalone ? TEXT("solo") : TEXT("host"));
	WS2PackageTrace::Write(FString::Printf(
		TEXT("ARENA RIM arena=%s role=%s mode=%s meshes=%d slots=%d lamps=%d fallbacks=%d materials=%d digest=%08x"),
		*Def.Id, RoleName, Mode, RimPaintedMeshes, RimPaintedSlots, RimPaintedLamps, RimFallbackMeshes,
		RimMaterialInstances.Num(), GetLayoutDigest()));
}
