#pragma once

#include "CoreMinimal.h"
#include "WS2WeaponFusionTypes.generated.h"

/** A consumed weapon remains recorded with its original tier in the fusion. */
USTRUCT()
struct WS2CORE_API FWS2FusionIngredient
{
	GENERATED_BODY()
	UPROPERTY() FString Id;
	UPROPERTY() int32 Tier = 0;

	bool operator==(const FWS2FusionIngredient& Other) const { return Id == Other.Id && Tier == Other.Tier; }
};
