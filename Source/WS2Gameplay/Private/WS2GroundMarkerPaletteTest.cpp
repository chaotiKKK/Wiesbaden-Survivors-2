#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Internationalization/Regex.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include "WS2BossSignatures.h"
#include "WS2CombatFeel.h"
#include "WS2CoopSignals.h"
#include "WS2DangerLanguage.h"
#include "WS2EnemyRoleMarker.h"
#include "WS2FlowFeel.h"
#include "WS2GroundMarkers.h"
#include "WS2StatusGlyphs.h"
#include "WS2UpgradeFeel.h"

namespace
{
	const TCHAR* PolicyRelativePath = TEXT("Config/WS2MarkerPalettePolicy.json");

	struct FMarkerPolicy
	{
		int32 EntryCount = 0;
		double MinValue = 0.0;
		double MinSaturation = 0.0;
		double HueMin = 0.0;
		double HueMax = 0.0;
		FString LinearPattern;
		FString BytePattern;
		FString HexPattern;
		FString NamedPattern;
		TMap<FString, FLinearColor> NamedColors;
		TArray<FString> Roots;
		TArray<FString> Extensions;
		TArray<FString> ExcludedFiles;
		TArray<FString> StrictFiles;
		TArray<FString> PaletteExpectationFiles;
		TMap<FString, TArray<FString>> PaletteExpectations;
		TArray<FString> CrowdRequiredNeedles;
		TArray<FString> CrowdRemovedTokens;
		FString CrowdFile;
		FString CrowdMarkerFunction;
		FString FusionRecipes;
		TArray<FString> NamedProbes;
		TArray<FString> FormerlyExemptFiles;
		FString LinearProbe;
		FString ByteProbe;
		FString HexProbe;
		FString HelperProbe;
	};

	bool LoadProjectFile(const FString& Relative, FString& OutText)
	{
		return FFileHelper::LoadFileToString(OutText,
			*FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / Relative));
	}

	bool ReadStringArray(const TSharedPtr<FJsonObject>& Obj, const FString& Field,
		TArray<FString>& OutValues)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Obj.IsValid() || !Obj->TryGetArrayField(Field, Values) || !Values)
		{
			return false;
		}
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			if (!Value.IsValid())
			{
				return false;
			}
			OutValues.Add(Value->AsString());
		}
		return true;
	}

	bool ReadStringMap(const TSharedPtr<FJsonObject>& Obj, const FString& Field,
		TMap<FString, TArray<FString>>& OutMap)
	{
		const TSharedPtr<FJsonObject>* MapObj = nullptr;
		if (!Obj.IsValid() || !Obj->TryGetObjectField(Field, MapObj) || !MapObj || !MapObj->IsValid())
		{
			return false;
		}
		for (const auto& Pair : (*MapObj)->Values)
		{
			const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
			if (!(*MapObj)->TryGetArrayField(Pair.Key, Values) || !Values)
			{
				return false;
			}
			TArray<FString> Items;
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				if (!Value.IsValid())
				{
					return false;
				}
				Items.Add(Value->AsString());
			}
			OutMap.Add(FString(*Pair.Key), MoveTemp(Items));
		}
		return true;
	}

	bool LoadPolicy(FMarkerPolicy& Out, TArray<FString>& OutErrors)
	{
		FString Json;
		if (!LoadProjectFile(PolicyRelativePath, Json))
		{
			OutErrors.Add(FString::Printf(TEXT("cannot read shared marker policy %s"), PolicyRelativePath));
			return false;
		}
		TSharedPtr<FJsonObject> Root;
		const TSharedRef<TJsonReader<TCHAR>> Reader = TJsonReaderFactory<TCHAR>::Create(Json);
		if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
		{
			OutErrors.Add(TEXT("shared marker policy is not valid JSON"));
			return false;
		}

		const TSharedPtr<FJsonObject>* PaletteObj = nullptr;
		const TSharedPtr<FJsonObject>* DetectorObj = nullptr;
		const TSharedPtr<FJsonObject>* ScanObj = nullptr;
		const TSharedPtr<FJsonObject>* ProbesObj = nullptr;
		if (!Root->TryGetObjectField(TEXT("palette"), PaletteObj) || !PaletteObj
			|| !Root->TryGetObjectField(TEXT("detector"), DetectorObj) || !DetectorObj
			|| !Root->TryGetObjectField(TEXT("scan"), ScanObj) || !ScanObj
			|| !Root->TryGetObjectField(TEXT("negative_probes"), ProbesObj) || !ProbesObj)
		{
			OutErrors.Add(TEXT("shared marker policy is missing a required section"));
			return false;
		}
		double EntryCount = 0.0;
		if (!(*PaletteObj)->TryGetNumberField(TEXT("entry_count"), EntryCount))
		{
			OutErrors.Add(TEXT("shared marker policy has no palette.entry_count"));
			return false;
		}
		Out.EntryCount = static_cast<int32>(EntryCount);
		if (!(*DetectorObj)->TryGetNumberField(TEXT("min_value"), Out.MinValue)
			|| !(*DetectorObj)->TryGetNumberField(TEXT("min_saturation"), Out.MinSaturation)
			|| !(*DetectorObj)->TryGetNumberField(TEXT("hue_min_degrees"), Out.HueMin)
			|| !(*DetectorObj)->TryGetNumberField(TEXT("hue_max_degrees"), Out.HueMax)
			|| !(*DetectorObj)->TryGetStringField(TEXT("linear_pattern"), Out.LinearPattern)
			|| !(*DetectorObj)->TryGetStringField(TEXT("byte_pattern"), Out.BytePattern)
			|| !(*DetectorObj)->TryGetStringField(TEXT("hex_pattern"), Out.HexPattern)
			|| !(*DetectorObj)->TryGetStringField(TEXT("named_pattern"), Out.NamedPattern))
		{
			OutErrors.Add(TEXT("shared marker policy detector thresholds or patterns are missing"));
			return false;
		}
		const TSharedPtr<FJsonObject>* NamedObj = nullptr;
		if (!(*DetectorObj)->TryGetObjectField(TEXT("named_colors"), NamedObj) || !NamedObj || !NamedObj->IsValid())
		{
			OutErrors.Add(TEXT("shared marker policy has no detector.named_colors"));
			return false;
		}
		for (const auto& Pair : (*NamedObj)->Values)
		{
			const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
			if (!(*NamedObj)->TryGetArrayField(Pair.Key, Values) || !Values || Values->Num() < 3)
			{
				OutErrors.Add(FString::Printf(TEXT("shared marker policy named_colors.%s is invalid"), *Pair.Key));
				return false;
			}
			Out.NamedColors.Add(FString(*Pair.Key), FLinearColor(
				static_cast<float>((*Values)[0]->AsNumber()),
				static_cast<float>((*Values)[1]->AsNumber()),
				static_cast<float>((*Values)[2]->AsNumber()), 1.f));
		}

		if (!ReadStringArray(*ScanObj, TEXT("roots"), Out.Roots)
			|| !ReadStringArray(*ScanObj, TEXT("extensions"), Out.Extensions)
			|| !ReadStringArray(*ScanObj, TEXT("excluded_files"), Out.ExcludedFiles)
			|| !ReadStringArray(*ScanObj, TEXT("strict_files"), Out.StrictFiles)
			|| !ReadStringArray(*ScanObj, TEXT("crowd_required_needles"), Out.CrowdRequiredNeedles)
			|| !ReadStringArray(*ScanObj, TEXT("crowd_removed_tokens"), Out.CrowdRemovedTokens)
			|| !(*ScanObj)->TryGetStringField(TEXT("crowd_file"), Out.CrowdFile)
			|| !(*ScanObj)->TryGetStringField(TEXT("crowd_marker_function"), Out.CrowdMarkerFunction)
			|| !(*ScanObj)->TryGetStringField(TEXT("fusion_recipes"), Out.FusionRecipes)
			|| !ReadStringMap(*ScanObj, TEXT("palette_expectations"), Out.PaletteExpectations))
		{
			OutErrors.Add(TEXT("shared marker policy scan lists or rules are incomplete"));
			return false;
		}
		for (const auto& Pair : Out.PaletteExpectations)
		{
			Out.PaletteExpectationFiles.Add(Pair.Key);
		}
		Out.PaletteExpectationFiles.Sort();

		if (!ReadStringArray(*ProbesObj, TEXT("named"), Out.NamedProbes)
			|| !ReadStringArray(*ProbesObj, TEXT("formerly_exempt_files"), Out.FormerlyExemptFiles)
			|| !(*ProbesObj)->TryGetStringField(TEXT("linear"), Out.LinearProbe)
			|| !(*ProbesObj)->TryGetStringField(TEXT("byte"), Out.ByteProbe)
			|| !(*ProbesObj)->TryGetStringField(TEXT("hex"), Out.HexProbe)
			|| !(*ProbesObj)->TryGetStringField(TEXT("helper"), Out.HelperProbe))
		{
			OutErrors.Add(TEXT("shared marker policy negative probes are incomplete"));
			return false;
		}
		return true;
	}

	bool PolicyIsYellowAmber(double Red, double Green, double Blue, const FMarkerPolicy& Policy)
	{
		const double High = FMath::Max3(Red, Green, Blue);
		const double Low = FMath::Min3(Red, Green, Blue);
		const double Delta = High - Low;
		if (Delta <= 1e-6)
		{
			return false;
		}
		const double Saturation = High > 0.0 ? Delta / High : 0.0;
		double Hue;
		if (High == Red)
		{
			Hue = 60.0 * FMath::Fmod((Green - Blue) / Delta, 6.0);
			if (Hue < 0.0)
			{
				Hue += 360.0;
			}
		}
		else if (High == Green)
		{
			Hue = 60.0 * (((Blue - Red) / Delta) + 2.0);
		}
		else
		{
			Hue = 60.0 * (((Red - Green) / Delta) + 4.0);
		}
		if (Hue < 0.0)
		{
			Hue += 360.0;
		}
		return High >= Policy.MinValue && Saturation >= Policy.MinSaturation
			&& Hue >= Policy.HueMin && Hue <= Policy.HueMax;
	}

	bool HasYellowLiteral(const FString& Text, const FMarkerPolicy& Policy, FString* OutLiteral = nullptr)
	{
		auto Remember = [OutLiteral](const FString& Literal)
		{
			if (OutLiteral)
			{
				*OutLiteral = Literal;
			}
		};
		{
			FRegexMatcher Matcher(FRegexPattern(Policy.LinearPattern), Text);
			while (Matcher.FindNext())
			{
				const double Red = FCString::Atof(*Matcher.GetCaptureGroup(1));
				const double Green = FCString::Atof(*Matcher.GetCaptureGroup(2));
				const double Blue = FCString::Atof(*Matcher.GetCaptureGroup(3));
				if (PolicyIsYellowAmber(Red, Green, Blue, Policy))
				{
					Remember(Matcher.GetCaptureGroup(0));
					return true;
				}
			}
		}
		{
			FRegexMatcher Matcher(FRegexPattern(Policy.BytePattern), Text);
			while (Matcher.FindNext())
			{
				const double Red = FCString::Atoi(*Matcher.GetCaptureGroup(1)) / 255.0;
				const double Green = FCString::Atoi(*Matcher.GetCaptureGroup(2)) / 255.0;
				const double Blue = FCString::Atoi(*Matcher.GetCaptureGroup(3)) / 255.0;
				if (PolicyIsYellowAmber(Red, Green, Blue, Policy))
				{
					Remember(Matcher.GetCaptureGroup(0));
					return true;
				}
			}
		}
		{
			FRegexMatcher Matcher(FRegexPattern(Policy.NamedPattern), Text);
			while (Matcher.FindNext())
			{
				const FString Name = Matcher.GetCaptureGroup(1);
				const FLinearColor* Named = Policy.NamedColors.Find(Name);
				if (!Named)
				{
					Remember(Matcher.GetCaptureGroup(0));
					return true;
				}
				if (PolicyIsYellowAmber(Named->R, Named->G, Named->B, Policy))
				{
					Remember(Matcher.GetCaptureGroup(0));
					return true;
				}
			}
		}
		{
			FRegexMatcher Matcher(FRegexPattern(Policy.HexPattern), Text);
			while (Matcher.FindNext())
			{
				const FString Hex = Matcher.GetCaptureGroup(1);
				auto Nibble = [](TCHAR Char) -> int32
				{
					if (Char >= TEXT('0') && Char <= TEXT('9'))
					{
						return Char - TEXT('0');
					}
					if (Char >= TEXT('a') && Char <= TEXT('f'))
					{
						return Char - TEXT('a') + 10;
					}
					return Char - TEXT('A') + 10;
				};
				const int32 Red = Nibble(Hex[0]) * 16 + Nibble(Hex[1]);
				const int32 Green = Nibble(Hex[2]) * 16 + Nibble(Hex[3]);
				const int32 Blue = Nibble(Hex[4]) * 16 + Nibble(Hex[5]);
				if (PolicyIsYellowAmber(Red / 255.0, Green / 255.0, Blue / 255.0, Policy))
				{
					Remember(Matcher.GetCaptureGroup(0));
					return true;
				}
			}
		}
		return false;
	}

	void ScanProjectFiles(const FMarkerPolicy& Policy,
		const TMap<FString, FString>& Overrides, TArray<FString>& OutErrors)
	{
		TSet<FString> Excluded;
		for (const FString& Relative : Policy.ExcludedFiles)
		{
			Excluded.Add(Relative);
		}
		TSet<FString> Seen;
		auto ScanRelative = [&](const FString& Relative)
		{
			if (Excluded.Contains(Relative) || Seen.Contains(Relative))
			{
				return;
			}
			Seen.Add(Relative);
			FString Text;
			if (const FString* Injected = Overrides.Find(Relative))
			{
				Text = *Injected;
			}
			else if (!LoadProjectFile(Relative, Text))
			{
				OutErrors.Add(FString::Printf(TEXT("cannot read %s"), *Relative));
				return;
			}
			FString Literal;
			if (HasYellowLiteral(Text, Policy, &Literal))
			{
				OutErrors.Add(FString::Printf(TEXT("%s contains a yellow/amber literal (%s)"),
					*Relative, *Literal));
			}
		};
		for (const FString& RootRelative : Policy.Roots)
		{
			const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / RootRelative);
			for (const FString& Extension : Policy.Extensions)
			{
				TArray<FString> Files;
				IFileManager::Get().FindFilesRecursive(Files, *Root,
					*FString::Printf(TEXT("*%s"), *Extension), true, false);
				for (const FString& File : Files)
				{
					FString Relative = File;
					FPaths::MakePathRelativeTo(Relative, *FPaths::ProjectDir());
					Relative.ReplaceInline(TEXT("\\"), TEXT("/"));
					ScanRelative(Relative);
				}
			}
		}
		for (const FString& Relative : Policy.StrictFiles)
		{
			ScanRelative(Relative);
		}
	}

	bool FindFunctionBlock(const FString& Text, const FString& Signature, FString& OutBlock)
	{
		const int32 Start = Text.Find(Signature, ESearchCase::CaseSensitive);
		if (Start == INDEX_NONE)
		{
			return false;
		}
		const int32 Open = Text.Find(TEXT("{"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Start);
		if (Open == INDEX_NONE)
		{
			return false;
		}
		int32 Depth = 0;
		for (int32 Index = Open; Index < Text.Len(); ++Index)
		{
			const TCHAR Char = Text[Index];
			if (Char == TEXT('{'))
			{
				++Depth;
			}
			else if (Char == TEXT('}'))
			{
				--Depth;
				if (Depth == 0)
				{
					OutBlock = Text.Mid(Open, Index - Open + 1);
					return true;
				}
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2GroundMarkerPaletteTest, "WS2.Visual.GroundMarkers.NoYellowAmber",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2GroundMarkerPaletteTest::RunTest(const FString& Parameters)
{
	using namespace WS2GroundMarkers;
	using WS2GroundMarkers::EColor;

	FMarkerPolicy Policy;
	TArray<FString> PolicyErrors;
	if (!LoadPolicy(Policy, PolicyErrors))
	{
		for (const FString& Error : PolicyErrors)
		{
			AddError(Error);
		}
		return false;
	}
	TestEqual(TEXT("policy excludes only the palette test negative fixtures"),
		Policy.ExcludedFiles.Num(), 1);
	FString SelfFile = FPaths::ConvertRelativePathToFull(FString(__FILE__));
	FPaths::MakePathRelativeTo(SelfFile, *FPaths::ProjectDir());
	SelfFile.ReplaceInline(TEXT("\\"), TEXT("/"));
	if (Policy.ExcludedFiles.Num() == 1)
	{
		TestEqual(TEXT("only the palette test is excluded"),
			Policy.ExcludedFiles[0], SelfFile);
	}

	TestTrue(TEXT("runtime detector matches policy on old stun amber"),
		IsYellowAmber(FLinearColor(1.00f, 0.74f, 0.06f)) == PolicyIsYellowAmber(1.00, 0.74, 0.06, Policy));
	TestTrue(TEXT("policy detector rejects the old Bresche amber"),
		PolicyIsYellowAmber(1.00, 0.70, 0.22, Policy));
	TestTrue(TEXT("policy detector rejects the old gold tier"),
		PolicyIsYellowAmber(1.00, 0.74, 0.26, Policy));
	TestFalse(TEXT("policy detector accepts the orange-red burn ring"),
		PolicyIsYellowAmber(1.00, 0.24, 0.03, Policy));
	TestFalse(TEXT("policy detector accepts the ice-cyan stun ring"),
		PolicyIsYellowAmber(0.35, 0.90, 1.00, Policy));

	const int32 EntryCount = static_cast<int32>(EColor::Count);
	TestEqual(TEXT("palette keeps the configured entry count"), EntryCount, Policy.EntryCount);
	for (int32 Index = 0; Index < EntryCount; ++Index)
	{
		const FLinearColor& Entry = Color(static_cast<EColor>(Index));
		TestFalse(*FString::Printf(TEXT("palette entry %d is not yellow/amber"), Index),
			IsYellowAmber(Entry));
	}

	for (int32 StatusIndex = 0; StatusIndex < WS2StatusGlyphs::StatusCount; ++StatusIndex)
	{
		TestFalse(*FString::Printf(TEXT("status ring %d is not yellow/amber"), StatusIndex),
			IsYellowAmber(StatusRing(StatusIndex)));
		TestFalse(*FString::Printf(TEXT("status spark %d is not yellow/amber"), StatusIndex),
			IsYellowAmber(StatusSpark(StatusIndex)));
		TestFalse(*FString::Printf(TEXT("status glyph %d is not yellow/amber"), StatusIndex),
			IsYellowAmber(StatusGlyph(StatusIndex)));
	}
	TestTrue(TEXT("stun ring comes from the shared palette"),
		StatusRing(static_cast<int32>(WS2StatusGlyphs::EStatus::Stun)).Equals(
			Color(EColor::StatusStunRing), 0.001f));
	TestTrue(TEXT("Bresche fill comes from the shared palette"),
		Color(EColor::BrescheFill).Equals(FLinearColor(0.93f, 0.97f, 1.00f, 1.f), 0.001f));

	for (int32 RoleIndex = 1; RoleIndex < static_cast<int32>(EWS2EnemyRoleMarker::Count); ++RoleIndex)
	{
		const FLinearColor RoleColor = WS2EnemyRoleMarker::Color(static_cast<EWS2EnemyRoleMarker>(RoleIndex));
		TestFalse(*FString::Printf(TEXT("role %d marker is not yellow/amber"), RoleIndex),
			IsYellowAmber(RoleColor));
	}
	TestTrue(TEXT("shooter marker reads the palette"),
		WS2EnemyRoleMarker::Color(EWS2EnemyRoleMarker::Shooter).Equals(Color(EColor::RoleShooter), 0.001f));
	TestTrue(TEXT("spitter marker reads the palette"),
		WS2EnemyRoleMarker::Color(EWS2EnemyRoleMarker::Spitter).Equals(Color(EColor::RoleSpitter), 0.001f));
	TestTrue(TEXT("mortar marker reads the palette"),
		WS2EnemyRoleMarker::Color(EWS2EnemyRoleMarker::Mortar).Equals(Color(EColor::RoleMortar), 0.001f));
	TestTrue(TEXT("healer marker reads the palette"),
		WS2EnemyRoleMarker::Color(EWS2EnemyRoleMarker::Healer).Equals(Color(EColor::RoleHealer), 0.001f));
	TestTrue(TEXT("summoner marker reads the palette"),
		WS2EnemyRoleMarker::Color(EWS2EnemyRoleMarker::Summoner).Equals(Color(EColor::RoleSummoner), 0.001f));

	for (int32 MarkerIndex = 0; MarkerIndex < static_cast<int32>(WS2CombatReadability::EMarker::Count); ++MarkerIndex)
	{
		const WS2CombatReadability::FCombatMarkerStyle& Style =
			WS2CombatReadability::MarkerStyle(static_cast<WS2CombatReadability::EMarker>(MarkerIndex));
		TestFalse(*FString::Printf(TEXT("readability marker %d colour is not yellow/amber"), MarkerIndex),
			IsYellowAmber(Style.Color));
		TestFalse(*FString::Printf(TEXT("readability marker %d alert is not yellow/amber"), MarkerIndex),
			IsYellowAmber(Style.AlertColor));
		TestFalse(*FString::Printf(TEXT("readability marker %d outline is not yellow/amber"), MarkerIndex),
			IsYellowAmber(Style.Outline));
	}

	for (int32 KindIndex = 0; KindIndex < WS2Danger::KindCount; ++KindIndex)
	{
		const WS2Danger::FStyle& Style = WS2Danger::Style(static_cast<WS2Danger::EKind>(KindIndex));
		TestFalse(*FString::Printf(TEXT("danger style %d colour is not yellow/amber"), KindIndex),
			IsYellowAmber(Style.Color));
		TestFalse(*FString::Printf(TEXT("danger style %d alert is not yellow/amber"), KindIndex),
			IsYellowAmber(Style.AlertColor));
		TestFalse(*FString::Printf(TEXT("danger style %d outline is not yellow/amber"), KindIndex),
			IsYellowAmber(Style.Outline));
	}

	for (int32 KindIndex = 0; KindIndex < WS2CoopSignals::KindCount; ++KindIndex)
	{
		TestFalse(*FString::Printf(TEXT("co-op signal %d accent is not yellow/amber"), KindIndex),
			IsYellowAmber(WS2CoopSignals::Style(static_cast<WS2CoopSignals::EKind>(KindIndex)).Accent));
	}
	for (int32 SlotIndex = 0; SlotIndex < WS2CoopSignals::SlotCount; ++SlotIndex)
	{
		TestFalse(*FString::Printf(TEXT("co-op slot %d colour is not yellow/amber"), SlotIndex),
			IsYellowAmber(WS2CoopSignals::SlotColor(SlotIndex)));
	}

	for (int32 TierIndex = 0; TierIndex < WS2UpgradeFeel::TierCount; ++TierIndex)
	{
		const FLinearColor TierAccent = WS2UpgradeFeel::TierStyle(TierIndex).Accent;
		TestFalse(*FString::Printf(TEXT("upgrade tier %d accent is not yellow/amber"), TierIndex + 1),
			IsYellowAmber(TierAccent));
	}
	TestFalse(TEXT("fallback fusion accent is not yellow/amber"),
		IsYellowAmber(WS2UpgradeFeel::FallbackFusion().Accent));
	TestTrue(TEXT("tier 4 uses the violet palette accent"),
		WS2UpgradeFeel::TierStyle(3).Accent.Equals(Color(EColor::UpgradeTier4), 0.001f));

	for (int32 Stage = 1; Stage <= WS2FlowFeel::MaxStage; ++Stage)
	{
		TestFalse(*FString::Printf(TEXT("flow aura stage %d is not yellow/amber"), Stage),
			IsYellowAmber(WS2FlowFeel::AuraStyle(Stage).Accent));
	}

	for (int32 SignatureIndex = 0; SignatureIndex < WS2BossSignatures::SignatureCount; ++SignatureIndex)
	{
		TestFalse(*FString::Printf(TEXT("boss signature %d accent is not yellow/amber"), SignatureIndex),
			IsYellowAmber(WS2BossSignatures::At(SignatureIndex).Accent));
	}

	// Strict marker sources and every scanned source file come from the policy.
	for (const FString& Relative : Policy.StrictFiles)
	{
		FString Text;
		if (!TestTrue(*FString::Printf(TEXT("read strict %s"), *Relative), LoadProjectFile(Relative, Text)))
		{
			continue;
		}
		FString Literal;
		TestFalse(*FString::Printf(TEXT("%s contains a yellow/amber literal (%s)"), *Relative, *Literal),
			HasYellowLiteral(Text, Policy, &Literal));
	}
	{
		TArray<FString> ScanErrors;
		ScanProjectFiles(Policy, TMap<FString, FString>(), ScanErrors);
		TestEqual(TEXT("complete project scan has no yellow/amber literals"), ScanErrors.Num(), 0);
		for (const FString& Error : ScanErrors)
		{
			AddError(Error);
		}
	}

	// Negative probes: each literal form and named colour must be flagged.
	for (const FString& Probe : Policy.NamedProbes)
	{
		FString Literal;
		TestTrue(*FString::Printf(TEXT("named probe %s is rejected"), *Probe),
			HasYellowLiteral(Probe, Policy, &Literal));
	}
	TestTrue(TEXT("linear probe is rejected"), HasYellowLiteral(Policy.LinearProbe, Policy));
	TestTrue(TEXT("byte probe is rejected"), HasYellowLiteral(Policy.ByteProbe, Policy));
	TestTrue(TEXT("hex probe is rejected"), HasYellowLiteral(Policy.HexProbe, Policy));

	// Injecting the helper yellow literal into each formerly exempt file must make the scan red.
	for (const FString& Relative : Policy.FormerlyExemptFiles)
	{
		FString Original;
		if (!TestTrue(*FString::Printf(TEXT("read formerly exempt %s"), *Relative),
			LoadProjectFile(Relative, Original)))
		{
			continue;
		}
		TestFalse(*FString::Printf(TEXT("%s is clean without injection"), *Relative),
			HasYellowLiteral(Original, Policy));
		TMap<FString, FString> Overrides;
		Overrides.Add(Relative, Original + TEXT("\n") + Policy.HelperProbe + TEXT("\n"));
		TArray<FString> InjectedErrors;
		ScanProjectFiles(Policy, Overrides, InjectedErrors);
		bool bFoundRelative = false;
		for (const FString& Error : InjectedErrors)
		{
			if (Error.Contains(Relative))
			{
				bFoundRelative = true;
				break;
			}
		}
		TestTrue(*FString::Printf(TEXT("injected helper yellow literal turns scan red for %s"), *Relative),
			bFoundRelative);
	}
	if (Policy.FormerlyExemptFiles.Num() > 0 && Policy.NamedProbes.Num() > 0)
	{
		const FString& Target = Policy.FormerlyExemptFiles[0];
		FString Original;
		if (TestTrue(TEXT("read named probe target"), LoadProjectFile(Target, Original)))
		{
			TMap<FString, FString> Overrides;
			Overrides.Add(Target, Original + TEXT("\nstatic const auto WS2NamedProbe = ")
				+ Policy.NamedProbes[0] + TEXT(";\n"));
			TArray<FString> InjectedErrors;
			ScanProjectFiles(Policy, Overrides, InjectedErrors);
			bool bFoundTarget = false;
			for (const FString& Error : InjectedErrors)
			{
				if (Error.Contains(Target))
				{
					bFoundTarget = true;
					break;
				}
			}
			TestTrue(TEXT("injected named colour turns scan red"), bFoundTarget);
		}
	}

	// Non-C++ Source files (cs/xml) must be scanned too; inject a hex probe into one of each.
	for (const TCHAR* Pattern : {TEXT("*.cs"), TEXT("*.xml")})
	{
		TArray<FString> Files;
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Source"));
		IFileManager::Get().FindFilesRecursive(Files, *SourceRoot, Pattern, true, false);
		if (!TestTrue(*FString::Printf(TEXT("Source has a %s file"), Pattern), Files.Num() > 0))
		{
			continue;
		}
		FString Relative = FPaths::ConvertRelativePathToFull(Files[0]);
		FPaths::MakePathRelativeTo(Relative, *FPaths::ProjectDir());
		Relative.ReplaceInline(TEXT("\\"), TEXT("/"));
		FString Original;
		if (!TestTrue(*FString::Printf(TEXT("read %s"), *Relative), LoadProjectFile(Relative, Original)))
		{
			continue;
		}
		const FString Injection = FString(Pattern).EndsWith(TEXT(".xml"))
			? TEXT("<!-- #E0A030 -->") : TEXT("// #E0A030");
		TMap<FString, FString> Overrides;
		Overrides.Add(Relative, Original + TEXT("\n") + Injection + TEXT("\n"));
		TArray<FString> InjectedErrors;
		ScanProjectFiles(Policy, Overrides, InjectedErrors);
		bool bFoundTarget = false;
		for (const FString& Error : InjectedErrors)
		{
			if (Error.Contains(Relative))
			{
				bFoundTarget = true;
				break;
			}
		}
		TestTrue(*FString::Printf(TEXT("injected hex probe turns scan red for %s"), *Relative),
			bFoundTarget);
	}

	// Palette usage expectations from the policy.
	for (const FString& Relative : Policy.PaletteExpectationFiles)
	{
		FString Text;
		if (!TestTrue(*FString::Printf(TEXT("read expectation file %s"), *Relative),
			LoadProjectFile(Relative, Text)))
		{
			continue;
		}
		for (const FString& Needle : Policy.PaletteExpectations[Relative])
		{
			TestTrue(*FString::Printf(TEXT("%s reads %s"), *Relative, *Needle),
				Text.Contains(Needle));
		}
	}

	// The Crowd marker setup must read from the shared palette only.
	{
		FString CrowdText;
		if (TestTrue(*FString::Printf(TEXT("read %s"), *Policy.CrowdFile),
			LoadProjectFile(Policy.CrowdFile, CrowdText)))
		{
			FString MarkerBlock;
			if (TestTrue(TEXT("find EnsureEnemyStatusMeshes"),
				FindFunctionBlock(CrowdText, Policy.CrowdMarkerFunction, MarkerBlock)))
			{
				FString Literal;
				TestFalse(*FString::Printf(TEXT("Crowd marker block has a yellow/amber literal (%s)"), *Literal),
					HasYellowLiteral(MarkerBlock, Policy, &Literal));
				for (const FString& Needle : Policy.CrowdRequiredNeedles)
				{
					TestTrue(*FString::Printf(TEXT("Crowd marker block reads %s"), *Needle),
						MarkerBlock.Contains(Needle));
				}
			}
			for (const FString& Removed : Policy.CrowdRemovedTokens)
			{
				TestFalse(*FString::Printf(TEXT("legacy Crowd marker palette token %s stays removed"), *Removed),
					CrowdText.Contains(Removed));
			}
		}
	}
	return true;
}
#endif
