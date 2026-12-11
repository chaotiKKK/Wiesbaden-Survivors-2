#include "WS2BrandmauerFactions.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "WS2Data.h"

#include <initializer_list>

namespace
{
	using FDef = WS2BrandmauerFactions::FDef;

	TArray<FDef> BuildFallback()
	{
		auto Hero = [](const TCHAR* Id, const TCHAR* Name, const TCHAR* Color, const TCHAR* Tint,
			const TCHAR* Plate, const TCHAR* Logo)
		{
			FDef Def;
			Def.Id = Id;
			Def.Name = Name;
			Def.Role = TEXT("hero");
			Def.Color = Color;
			Def.Tint = Tint;
			Def.Plate = Plate;
			Def.Logo = Logo;
			return Def;
		};
		auto Enemy = [](const TCHAR* Id, const TCHAR* Name, const TCHAR* Color, const TCHAR* Tint,
			const TCHAR* Plate, const TCHAR* Logo, std::initializer_list<const TCHAR*> Enemies)
		{
			FDef Def;
			Def.Id = Id;
			Def.Name = Name;
			Def.Role = TEXT("enemy");
			Def.Color = Color;
			Def.Tint = Tint;
			Def.Plate = Plate;
			Def.Logo = Logo;
			for (const TCHAR* Item : Enemies)
			{
				Def.Enemies.Add(Item);
			}
			return Def;
		};

		TArray<FDef> Result;
		Result.Add(Hero(TEXT("afd"), TEXT("AfD"), TEXT("#0489DB"), TEXT("#3AA6E0"), TEXT("#D9EDF9"), TEXT("AfD")));
		Result.Add(Hero(TEXT("cdu"), TEXT("CDU"), TEXT("#000000"), TEXT("#8A8A8A"), TEXT("#EDEDED"), TEXT("CDU")));
		Result.Add(Enemy(TEXT("spd"), TEXT("SPD"), TEXT("#E3000F"), TEXT("#FF4D4D"), TEXT("#F7D2D4"), TEXT("SPD"),
			{ TEXT("runner"), TEXT("shooter"), TEXT("tank"), TEXT("healer"), TEXT("elite"),
			  TEXT("mortar"), TEXT("sentinel"), TEXT("juggernaut") }));
		Result.Add(Enemy(TEXT("gruene"), TEXT("Grüne"), TEXT("#1AA037"), TEXT("#4FD46B"), TEXT("#D3EDD8"), TEXT("Gruene"),
			{ TEXT("flyer"), TEXT("spitter"), TEXT("ghost"), TEXT("blinker"), TEXT("weaver"),
			  TEXT("bomber"), TEXT("siren") }));
		Result.Add(Enemy(TEXT("linke"), TEXT("Die Linke"), TEXT("#BE3075"), TEXT("#E86AA8"), TEXT("#F0D5E6"), TEXT("DieLinke"),
			{ TEXT("swarm"), TEXT("walker"), TEXT("exploder"), TEXT("summoner"), TEXT("spliter"),
			  TEXT("shardling"), TEXT("leech") }));
		Result.Add(Enemy(TEXT("bsw"), TEXT("BSW"), TEXT("#8C2E5B"), TEXT("#C25A8E"), TEXT("#3D1F2E"), TEXT("BSW"),
			{ TEXT("charger"), TEXT("shielder"), TEXT("shielded"), TEXT("vampire"), TEXT("spinner"),
			  TEXT("mirror") }));
		return Result;
	}

	FLinearColor Hex(const FString& Value, const FLinearColor& Fallback)
	{
		FString Text = Value.TrimStartAndEnd();
		if (Text.StartsWith(TEXT("#")))
		{
			Text.RightChopInline(1);
		}
		if (Text.Len() >= 6)
		{
			const int32 R = FParse::HexNumber(*Text.Mid(0, 2));
			const int32 G = FParse::HexNumber(*Text.Mid(2, 2));
			const int32 B = FParse::HexNumber(*Text.Mid(4, 2));
			return FLinearColor(R / 255.f, G / 255.f, B / 255.f);
		}
		return Fallback;
	}

	bool ReadFileData(TArray<FDef>& Out)
	{
		const FString Path = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/brandmauer_factions.json"));
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			return false;
		}
		TSharedPtr<FJsonObject> Root;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
		{
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		if (!Root->TryGetArrayField(TEXT("factions"), Rows) || !Rows)
		{
			return false;
		}
		TArray<FDef> Parsed;
		for (const TSharedPtr<FJsonValue>& Value : *Rows)
		{
			const TSharedPtr<FJsonObject> Row = Value.IsValid() ? Value->AsObject() : nullptr;
			if (!Row.IsValid())
			{
				continue;
			}
			FDef Def;
			Row->TryGetStringField(TEXT("id"), Def.Id);
			Row->TryGetStringField(TEXT("name"), Def.Name);
			Row->TryGetStringField(TEXT("role"), Def.Role);
			Row->TryGetStringField(TEXT("color"), Def.Color);
			Row->TryGetStringField(TEXT("tint"), Def.Tint);
			Row->TryGetStringField(TEXT("plate"), Def.Plate);
			Row->TryGetStringField(TEXT("logo"), Def.Logo);
			const TArray<TSharedPtr<FJsonValue>>* Enemies = nullptr;
			if (Row->TryGetArrayField(TEXT("enemies"), Enemies) && Enemies)
			{
				for (const TSharedPtr<FJsonValue>& Enemy : *Enemies)
				{
					if (Enemy.IsValid() && Enemy->Type == EJson::String)
					{
						Def.Enemies.Add(Enemy->AsString());
					}
				}
			}
			if (!Def.Id.IsEmpty() && !Def.Role.IsEmpty())
			{
				Parsed.Add(MoveTemp(Def));
			}
		}
		if (Parsed.Num() != 6)
		{
			return false;
		}
		Out = MoveTemp(Parsed);
		return true;
	}

	const TArray<FDef>& Load()
	{
		static const TArray<FDef> Cached = []
		{
			TArray<FDef> Loaded;
			return ReadFileData(Loaded) ? Loaded : BuildFallback();
		}();
		return Cached;
	}
}

const TArray<WS2BrandmauerFactions::FDef>& WS2BrandmauerFactions::All()
{
	return Load();
}

const WS2BrandmauerFactions::FDef* WS2BrandmauerFactions::Find(const FString& Id)
{
	return Load().FindByPredicate([&Id](const FDef& Def) { return Def.Id == Id; });
}

const WS2BrandmauerFactions::FDef* WS2BrandmauerFactions::ForEnemy(const FString& EnemyId)
{
	return Load().FindByPredicate([&EnemyId](const FDef& Def)
	{
		return Def.Role == TEXT("enemy") && Def.Enemies.Contains(EnemyId);
	});
}

const WS2BrandmauerFactions::FDef* WS2BrandmauerFactions::ForHero(const FString& HeroId)
{
	if (HeroId == TEXT("brandmauer_afd")) { return Find(TEXT("afd")); }
	if (HeroId == TEXT("brandmauer_cdu")) { return Find(TEXT("cdu")); }
	return nullptr;
}

FLinearColor WS2BrandmauerFactions::ColorOf(const FString& Id, const FLinearColor& Fallback)
{
	const FDef* Def = Find(Id);
	return Def ? Hex(Def->Color, Fallback) : Fallback;
}

FLinearColor WS2BrandmauerFactions::EnemyTint(const FString& EnemyId)
{
	if (const FDef* Def = ForEnemy(EnemyId))
	{
		return Hex(Def->Tint, FLinearColor(0.72f, 0.58f, 0.34f));
	}
	return FLinearColor(0.72f, 0.58f, 0.34f);
}

FLinearColor WS2BrandmauerFactions::PlateOf(const FString& Id)
{
	const FDef* Def = Find(Id);
	return Def ? Hex(Def->Plate, FLinearColor(0.85f, 0.85f, 0.83f)) : FLinearColor(0.85f, 0.85f, 0.83f);
}

const TArray<FString>& WS2BrandmauerFactions::EnemyFactionIds()
{
	static const TArray<FString> Ids = { TEXT("spd"), TEXT("gruene"), TEXT("linke"), TEXT("bsw") };
	return Ids;
}

const TCHAR* WS2BrandmauerFactions::DominantFactionForWave(int32 Wave)
{
	const TArray<FString>& Ids = EnemyFactionIds();
	const int32 Index = Wave <= 0 ? 0 : (Wave - 1) % Ids.Num();
	const FDef* Def = Find(Ids[Index]);
	return Def ? *Def->Id : TEXT("spd");
}

bool WS2BrandmauerFactions::Validate(TArray<FString>& OutErrors)
{
	const TArray<FDef>& Defs = Load();
	TSet<FString> Seen;
	int32 HeroCount = 0;
	int32 EnemyCount = 0;
	for (const FDef& Def : Defs)
	{
		if (Def.Role == TEXT("hero"))
		{
			++HeroCount;
		}
		else if (Def.Role == TEXT("enemy"))
		{
			++EnemyCount;
		}
		else
		{
			OutErrors.Add(FString::Printf(TEXT("unknown role '%s' for '%s'"), *Def.Role, *Def.Id));
		}
		if (Def.Logo.IsEmpty())
		{
			OutErrors.Add(FString::Printf(TEXT("missing logo for '%s'"), *Def.Id));
		}
		if (Def.Tint.IsEmpty() || Def.Color.IsEmpty())
		{
			OutErrors.Add(FString::Printf(TEXT("missing colour for '%s'"), *Def.Id));
		}
		if (Def.Plate.IsEmpty())
		{
			OutErrors.Add(FString::Printf(TEXT("missing plate colour for '%s'"), *Def.Id));
		}
		for (const FString& EnemyId : Def.Enemies)
		{
			if (Seen.Contains(EnemyId))
			{
				OutErrors.Add(FString::Printf(TEXT("enemy '%s' is assigned twice"), *EnemyId));
			}
			Seen.Add(EnemyId);
			WS2::FDatabase& Db = WS2::FDatabase::Get();
			if (Db.EnsureLoaded() && !Db.FindEnemy(EnemyId))
			{
				OutErrors.Add(FString::Printf(TEXT("enemy '%s' does not exist in enemies.json"), *EnemyId));
			}
		}
	}
	if (HeroCount != 2)
	{
		OutErrors.Add(FString::Printf(TEXT("expected 2 hero factions, found %d"), HeroCount));
	}
	if (EnemyCount != 4)
	{
		OutErrors.Add(FString::Printf(TEXT("expected 4 enemy factions, found %d"), EnemyCount));
	}
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (Db.EnsureLoaded())
	{
		for (const WS2::FEnemyDef& Enemy : Db.Enemies)
		{
			if (!Seen.Contains(Enemy.Id))
			{
				OutErrors.Add(FString::Printf(TEXT("enemy '%s' has no faction"), *Enemy.Id));
			}
		}
	}
	return OutErrors.IsEmpty();
}
