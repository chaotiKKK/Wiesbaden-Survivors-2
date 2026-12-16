#pragma once

#include "CoreMinimal.h"

namespace WS2Dance
{
	struct FDancerModel
	{
		FString MeshPath;
		FString AnimPath;
		float Height = 120.f;
	};

	struct FDancer
	{
		FString HeroId;
		FString Name;
		FDancerModel Model;
	};

	/** The six uploaded Meshy bodies used when a hero has no own model. */
	const TArray<FString>& UploadedModelNames();

	/** Ladies on the title stage, with Sebbo in the middle. */
	const TArray<FString>& TitleLadyIds();

	FDancerModel ModelForHero(const FString& HeroId);
	TArray<FDancer> BuildTitleDancers();
	TArray<FDancer> BuildArenaDancers();
}
