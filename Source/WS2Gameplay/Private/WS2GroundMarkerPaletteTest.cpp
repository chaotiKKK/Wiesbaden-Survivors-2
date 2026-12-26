#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Internationalization/Regex.h"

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
	bool HasYellowLiteral(const FString& Text, FString* OutLiteral = nullptr)
	{
		auto Remember = [OutLiteral](const FString& Literal)
		{
			if (OutLiteral)
			{
				*OutLiteral = Literal;
			}
		};
		{
			FRegexMatcher Matcher(FRegexPattern(TEXT(
				"FLinearColor\\s*\\(\\s*([-+]?(?:\\d+\\.?\\d*|\\.\\d+))f?\\s*,\\s*"
				"([-+]?(?:\\d+\\.?\\d*|\\.\\d+))f?\\s*,\\s*"
				"([-+]?(?:\\d+\\.?\\d*|\\.\\d+))f?")), Text);
			while (Matcher.FindNext())
			{
				const FLinearColor Value(
					FCString::Atof(*Matcher.GetCaptureGroup(1)),
					FCString::Atof(*Matcher.GetCaptureGroup(2)),
					FCString::Atof(*Matcher.GetCaptureGroup(3)));
				if (WS2GroundMarkers::IsYellowAmber(Value))
				{
					Remember(Matcher.GetCaptureGroup(0));
					return true;
				}
			}
		}
		{
			FRegexMatcher Matcher(FRegexPattern(TEXT(
				"\\bFColor\\s*\\(\\s*(\\d+)\\s*,\\s*(\\d+)\\s*,\\s*(\\d+)")), Text);
			while (Matcher.FindNext())
			{
				const FLinearColor Value(
					FCString::Atoi(*Matcher.GetCaptureGroup(1)) / 255.f,
					FCString::Atoi(*Matcher.GetCaptureGroup(2)) / 255.f,
					FCString::Atoi(*Matcher.GetCaptureGroup(3)) / 255.f);
				if (WS2GroundMarkers::IsYellowAmber(Value))
				{
					Remember(Matcher.GetCaptureGroup(0));
					return true;
				}
			}
		}
		{
			FRegexMatcher Matcher(FRegexPattern(TEXT("\\b(?:FLinearColor|FColor)::(?:Yellow|Orange|Gold)\\b")), Text);
			if (Matcher.FindNext())
			{
				Remember(Matcher.GetCaptureGroup(0));
				return true;
			}
		}
		{
			FRegexMatcher Matcher(FRegexPattern(TEXT("#([0-9A-Fa-f]{6})\\b")), Text);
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
				if (WS2GroundMarkers::IsYellowAmber(FLinearColor(Red / 255.f, Green / 255.f, Blue / 255.f)))
				{
					Remember(Matcher.GetCaptureGroup(0));
					return true;
				}
			}
		}
		return false;
	}

	bool LoadProjectFile(const FString& Relative, FString& OutText)
	{
		return FFileHelper::LoadFileToString(OutText,
			*FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / Relative));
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

	TestTrue(TEXT("detector rejects the old stun amber"),
		IsYellowAmber(FLinearColor(1.00f, 0.74f, 0.06f)));
	TestTrue(TEXT("detector rejects the old Bresche amber"),
		IsYellowAmber(FLinearColor(1.00f, 0.70f, 0.22f)));
	TestTrue(TEXT("detector rejects the old gold tier"),
		IsYellowAmber(FLinearColor(1.00f, 0.74f, 0.26f)));
	TestFalse(TEXT("detector accepts the orange-red burn ring"),
		IsYellowAmber(FLinearColor(1.00f, 0.24f, 0.03f)));
	TestFalse(TEXT("detector accepts the ice-cyan stun ring"),
		IsYellowAmber(FLinearColor(0.35f, 0.90f, 1.00f)));

	const int32 EntryCount = static_cast<int32>(EColor::Count);
	TestEqual(TEXT("palette keeps all 74 entries"), EntryCount, 74);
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

	// Every marker-owned source file must stay free of yellow/amber literals.
	const TArray<FString> StrictFiles = {
		TEXT("Source/WS2Core/Private/WS2GroundMarkers.cpp"),
		TEXT("Source/WS2Core/Private/WS2CombatFeel.cpp"),
		TEXT("Source/WS2Core/Private/WS2DangerLanguage.cpp"),
		TEXT("Source/WS2Core/Private/WS2CoopSignals.cpp"),
		TEXT("Source/WS2Core/Private/WS2UpgradeFeel.cpp"),
		TEXT("Source/WS2Core/Private/WS2BossSignatures.cpp"),
		TEXT("Source/WS2Core/Private/WS2FlowFeel.cpp"),
		TEXT("Source/WS2Gameplay/Private/WS2EnemyRoleMarker.cpp"),
		TEXT("Source/WS2Gameplay/Private/WS2StageOneFeelTest.cpp"),
		TEXT("Source/WS2Gameplay/Private/WS2HeroAbility.cpp"),
		TEXT("Source/WS2Gameplay/Private/WS2PlayerEvade.cpp"),
		TEXT("Source/WS2Gameplay/Private/WS2DangerRender.cpp"),
		TEXT("Source/WS2Gameplay/Private/WS2EnemyMeleeRender.cpp"),
		TEXT("Content/Data/fusion_recipes.json"),
	};
	for (const FString& Relative : StrictFiles)
	{
		FString Text;
		if (!TestTrue(*FString::Printf(TEXT("read %s"), *Relative), LoadProjectFile(Relative, Text)))
		{
			continue;
		}
		FString Literal;
		const bool bYellow = HasYellowLiteral(Text, &Literal);
		TestFalse(*FString::Printf(TEXT("%s contains a yellow/amber literal (%s)"), *Relative, *Literal),
			bYellow);
	}

	// No other source file outside the documented non-marker allowlist may
	// contain a yellow/amber literal.
	{
		const TSet<FString> AllowList = {
			TEXT("Source/WS2Core/Private/WS2ArenaAtmosphere.cpp"),
			TEXT("Source/WS2Core/Private/WS2Data.cpp"),
			TEXT("Source/WS2Gameplay/Private/WS2Arena.cpp"),
			TEXT("Source/WS2Gameplay/Private/WS2ArenaBrandmauer.cpp"),
			TEXT("Source/WS2Gameplay/Private/WS2BossDefeatRender.cpp"),
			TEXT("Source/WS2Gameplay/Private/WS2BrandmauerFactions.cpp"),
			TEXT("Source/WS2Gameplay/Private/WS2BrandmauerScreen.cpp"),
			TEXT("Source/WS2Gameplay/Private/WS2Crowd.cpp"),
			TEXT("Source/WS2Gameplay/Private/WS2FriendlyProjectileRender.cpp"),
			TEXT("Source/WS2Gameplay/Private/WS2PlayerController.cpp"),
			TEXT("Source/WS2Gameplay/Private/WS2PlayerPawn.cpp"),
			TEXT("Source/WS2Gameplay/Private/WS2TitleInvasionAlpha.cpp"),
			TEXT("Source/WS2Gameplay/Private/WS2TitleMenu.cpp"),
			TEXT("Source/WS2Gameplay/Private/WS2WeaponVisualProfile.cpp"),
			TEXT("Source/WS2UI/Private/SWS2FocusButton.cpp"),
			TEXT("Source/WS2UI/Private/WS2Hud.cpp"),
			TEXT("Source/WS2UI/Private/WS2InterfaceStyle.cpp"),
		};
		TArray<FString> Files;
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Source"));
		IFileManager::Get().FindFilesRecursive(Files, *SourceRoot, TEXT("*.cpp"), true, false);
		IFileManager::Get().FindFilesRecursive(Files, *SourceRoot, TEXT("*.h"), true, false);
		for (const FString& File : Files)
		{
			FString Relative = File;
			FPaths::MakePathRelativeTo(Relative, *FPaths::ProjectDir());
			Relative.ReplaceInline(TEXT("\\"), TEXT("/"));
			if (Relative == TEXT("Source/WS2Gameplay/Private/WS2GroundMarkerPaletteTest.cpp"))
			{
				continue; // intentional negative fixtures that prove the detector rejects amber
			}
			if (AllowList.Contains(Relative))
			{
				continue;
			}
			FString Text;
			if (!FFileHelper::LoadFileToString(Text, *File))
			{
				continue;
			}
			FString Literal;
			const bool bYellow = HasYellowLiteral(Text, &Literal);
			TestFalse(*FString::Printf(TEXT("%s contains a yellow/amber literal (%s)"), *Relative, *Literal),
				bYellow);
		}
	}

	// The Crowd marker setup must read from the shared palette only.
	{
		FString CrowdText;
		if (TestTrue(TEXT("read WS2Crowd.cpp"), LoadProjectFile(TEXT("Source/WS2Gameplay/Private/WS2Crowd.cpp"), CrowdText)))
		{
			FString MarkerBlock;
			if (TestTrue(TEXT("find EnsureEnemyStatusMeshes"),
				FindFunctionBlock(CrowdText, TEXT("void AWS2Crowd::EnsureEnemyStatusMeshes()"), MarkerBlock)))
			{
				FString Literal;
				const bool bYellow = HasYellowLiteral(MarkerBlock, &Literal);
				TestFalse(*FString::Printf(TEXT("Crowd marker block has a yellow/amber literal (%s)"), *Literal),
					bYellow);
				for (const TCHAR* Needle : {
					TEXT("WS2GroundMarkers::StatusRing(Type)"),
					TEXT("WS2GroundMarkers::StatusSpark(Type)"),
					TEXT("WS2GroundMarkers::StatusGlyph(Type)"),
					TEXT("WS2GroundMarkers::EColor::BrescheFill"),
					TEXT("WS2GroundMarkers::EColor::BossShieldDark") })
				{
					TestTrue(*FString::Printf(TEXT("Crowd marker block reads %s"), Needle),
						MarkerBlock.Contains(Needle));
				}
			}
			TestFalse(TEXT("legacy Crowd marker palette arrays stay removed"),
				CrowdText.Contains(TEXT("RingColors")) || CrowdText.Contains(TEXT("SparkColors"))
				|| CrowdText.Contains(TEXT("GlyphColors")));
		}
	}

	// Remaining non-marker colours in shared gameplay files must not sit on a
	// marker, line, ring or cue line.
	auto CheckKeywordLines = [this](const FString& Relative, const FString& KeywordPattern)
	{
		FString Text;
		if (!TestTrue(*FString::Printf(TEXT("read %s"), *Relative), LoadProjectFile(Relative, Text)))
		{
			return;
		}
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		const FRegexPattern KeywordRegex(KeywordPattern);
		for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
		{
			const FString& Line = Lines[LineIndex];
			FString Literal;
			if (!HasYellowLiteral(Line, &Literal))
			{
				continue;
			}
			FRegexMatcher KeywordMatcher(KeywordRegex, Line);
			if (KeywordMatcher.FindNext())
			{
				AddError(FString::Printf(TEXT("%s:%d yellow/amber marker keyword colour %s"),
					*Relative, LineIndex + 1, *Literal));
			}
		}
	};
	const FString MarkerKeyword = TEXT(
		"(?i)(marker|ring|bresche|status|glyph|spark|shield|danger|telegraph|"
		"warning|target|aura|cue|signal|emblem|zone|arrow|upgrade|flow|role|corewhite|shotcore)");
	CheckKeywordLines(TEXT("Source/WS2Gameplay/Private/WS2Crowd.cpp"), MarkerKeyword);
	CheckKeywordLines(TEXT("Source/WS2Gameplay/Private/WS2PlayerPawn.cpp"), MarkerKeyword);
	CheckKeywordLines(TEXT("Source/WS2Gameplay/Private/WS2BossDefeatRender.cpp"),
		TEXT("(?i)(ring|marker|bresche|status|glyph|shield|target|aura)"));

	// PlayerController is scanned strictly except for the Slate menu highlight.
	{
		FString Text;
		if (TestTrue(TEXT("read WS2PlayerController.cpp"),
			LoadProjectFile(TEXT("Source/WS2Gameplay/Private/WS2PlayerController.cpp"), Text)))
		{
			TArray<FString> Lines;
			Text.ParseIntoArrayLines(Lines, false);
			for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
			{
				FString Literal;
				if (!HasYellowLiteral(Lines[LineIndex], &Literal))
				{
					continue;
				}
				bool bMenuHighlight = false;
				if (Lines[LineIndex].Contains(TEXT("FLinearColor::Transparent")))
				{
					for (int32 ContextIndex = FMath::Max(0, LineIndex - 3); ContextIndex <= LineIndex; ++ContextIndex)
					{
						if (Lines[ContextIndex].Contains(TEXT("BorderBackgroundColor_Lambda")))
						{
							bMenuHighlight = true;
							break;
						}
					}
				}
				TestTrue(*FString::Printf(TEXT("PlayerController line %d has no yellow marker/cue literal (%s)"),
					LineIndex + 1, *Literal), bMenuHighlight);
			}
		}
	}
	return true;
}
#endif
