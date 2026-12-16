#include "WS2DanceRoster.h"

#include "WS2Data.h"

namespace
{
	const TCHAR* const MeshyRoot = TEXT("/Game/Art/Invasion/Meshy");

	WS2Dance::FDancerModel MakeModel(const TCHAR* Folder, const TCHAR* Asset, float Height,
		const TCHAR* AnimSuffix = TEXT("_Anim"))
	{
		const FString Base = FString::Printf(TEXT("%s/%s/%s"), MeshyRoot, Folder, Asset);
		return { Base, Base + AnimSuffix, Height };
	}

	const TMap<FString, WS2Dance::FDancerModel>& OwnedModels()
	{
		static const TMap<FString, WS2Dance::FDancerModel> Models = []()
		{
			TMap<FString, WS2Dance::FDancerModel> Result;
			Result.Add(TEXT("leonidas"), MakeModel(TEXT("Leonidas"), TEXT("SK_Leonidas"), 109.f));
			Result.Add(TEXT("sylvia"), MakeModel(TEXT("Sylvia"), TEXT("SK_Sylvia"), 126.f));
			Result.Add(TEXT("sebbo"), MakeModel(TEXT("Sebastian"), TEXT("SK_Sebastian"), 133.f));
			Result.Add(TEXT("scharfschuetze"), MakeModel(TEXT("scharfschuetze"), TEXT("SK_scharfschuetze"), 126.f));
			Result.Add(TEXT("marleen"), MakeModel(TEXT("marleen"), TEXT("SK_marleen"), 126.f));
			Result.Add(TEXT("jasmin"), MakeModel(TEXT("Jasmin"), TEXT("SK_Jasmin"), 126.f, TEXT("_Walk")));
			Result.Add(TEXT("ulrike"), MakeModel(TEXT("Ulrike"), TEXT("SK_Ulrike"), 120.f, TEXT("_Walk")));
			return Result;
		}();
		return Models;
	}

	const TMap<FString, WS2Dance::FDancerModel>& UploadedModels()
	{
		static const TMap<FString, WS2Dance::FDancerModel> Models = []()
		{
			TMap<FString, WS2Dance::FDancerModel> Result;
			Result.Add(TEXT("Jasmin"), MakeModel(TEXT("Jasmin"), TEXT("SK_Jasmin"), 126.f, TEXT("_Walk")));
			Result.Add(TEXT("Sebastian"), MakeModel(TEXT("Sebastian"), TEXT("SK_Sebastian"), 133.f));
			Result.Add(TEXT("Sylvia"), MakeModel(TEXT("Sylvia"), TEXT("SK_Sylvia"), 126.f));
			Result.Add(TEXT("Ulrike"), MakeModel(TEXT("Ulrike"), TEXT("SK_Ulrike"), 120.f, TEXT("_Walk")));
			Result.Add(TEXT("marleen"), MakeModel(TEXT("marleen"), TEXT("SK_marleen"), 126.f));
			Result.Add(TEXT("scharfschuetze"), MakeModel(TEXT("scharfschuetze"), TEXT("SK_scharfschuetze"), 126.f));
			return Result;
		}();
		return Models;
	}

	bool IsFemaleHero(const FString& HeroId)
	{
		static const TSet<FString> Female = {
			TEXT("sylvia"), TEXT("ulrike"), TEXT("jasmin"), TEXT("marleen"),
			TEXT("greta"), TEXT("petra"), TEXT("nova"), TEXT("kleeblatt"), TEXT("kobra")
		};
		return Female.Contains(HeroId);
	}

	WS2Dance::FDancerModel FallbackModel(const FString& HeroId)
	{
		static const TCHAR* const FemaleFallbacks[] = { TEXT("Jasmin"), TEXT("Sylvia"), TEXT("Ulrike"), TEXT("marleen") };
		static const TCHAR* const MaleFallbacks[] = { TEXT("Sebastian"), TEXT("scharfschuetze") };
		const uint32 Hash = GetTypeHash(HeroId);
		const TCHAR* Name = IsFemaleHero(HeroId)
			? FemaleFallbacks[Hash % UE_ARRAY_COUNT(FemaleFallbacks)]
			: MaleFallbacks[Hash % UE_ARRAY_COUNT(MaleFallbacks)];
		return UploadedModels().FindRef(Name);
	}
}

const TArray<FString>& WS2Dance::UploadedModelNames()
{
	static const TArray<FString> Names = {
		TEXT("Jasmin"), TEXT("Sebastian"), TEXT("Sylvia"),
		TEXT("Ulrike"), TEXT("marleen"), TEXT("scharfschuetze")
	};
	return Names;
}

const TArray<FString>& WS2Dance::TitleLadyIds()
{
	static const TArray<FString> Ids = {
		TEXT("sylvia"), TEXT("ulrike"), TEXT("jasmin"), TEXT("marleen"),
		TEXT("greta"), TEXT("petra"), TEXT("sebbo")
	};
	return Ids;
}

WS2Dance::FDancerModel WS2Dance::ModelForHero(const FString& HeroId)
{
	if (const FDancerModel* Owned = OwnedModels().Find(HeroId))
	{
		return *Owned;
	}
	if (const WS2::FHeroDef* Hero = WS2::FDatabase::Get().FindHero(HeroId))
	{
		if (!Hero->Rig.IsEmpty())
		{
			if (const FDancerModel* Rigged = UploadedModels().Find(Hero->Rig))
			{
				return *Rigged;
			}
		}
	}
	return FallbackModel(HeroId);
}

TArray<WS2Dance::FDancer> WS2Dance::BuildTitleDancers()
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	TArray<FDancer> Dancers;
	for (const FString& Id : TitleLadyIds())
	{
		const WS2::FHeroDef* Hero = Db.FindHero(Id);
		Dancers.Add({ Id, Hero ? Hero->Name : Id, ModelForHero(Id) });
	}
	return Dancers;
}

TArray<WS2Dance::FDancer> WS2Dance::BuildArenaDancers()
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	Db.EnsureLoaded();
	TArray<FDancer> Dancers;
	Dancers.Reserve(Db.Heroes.Num());
	for (const WS2::FHeroDef& Hero : Db.Heroes)
	{
		Dancers.Add({ Hero.Id, Hero.Name, ModelForHero(Hero.Id) });
	}
	return Dancers;
}
