#include "WS2WeaponFusion.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	TArray<WS2WeaponFusion::FRecipe> LoadFusionRecipes()
	{
		TArray<WS2WeaponFusion::FRecipe> Recipes;
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/fusion_recipes.json")))) return Recipes;
		TSharedPtr<FJsonObject> Root;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid()) return Recipes;
		int32 Version = 0;
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		if (!Root->TryGetNumberField(TEXT("version"), Version) || Version != 1
			|| !Root->TryGetArrayField(TEXT("recipes"), Rows) || !Rows || Rows->Num() > 64) return Recipes;
		WS2::FDatabase& Db = WS2::FDatabase::Get();
		if (!Db.EnsureLoaded()) return Recipes;
		TSet<FString> Ids;
		for (const TSharedPtr<FJsonValue>& Value : *Rows)
		{
			const TSharedPtr<FJsonObject> Row = Value.IsValid() ? Value->AsObject() : nullptr;
			if (!Row.IsValid()) continue;
			WS2WeaponFusion::FRecipe Recipe;
			Row->TryGetStringField(TEXT("id"), Recipe.Id);
			Row->TryGetStringField(TEXT("name"), Recipe.Name);
			Row->TryGetStringField(TEXT("base"), Recipe.Base);
			Row->TryGetStringField(TEXT("description"), Recipe.Description);
			Row->TryGetStringField(TEXT("element"), Recipe.Element);
			Row->TryGetStringField(TEXT("style"), Recipe.Style);
			Row->TryGetStringField(TEXT("look"), Recipe.Look);
			Row->TryGetStringField(TEXT("mesh"), Recipe.MeshPath);
			FString TintHex;
			if (Row->TryGetStringField(TEXT("tint"), TintHex))
			{
				TintHex.RemoveFromStart(TEXT("#"));
				if (TintHex.Len() == 6)
				{
					Recipe.Tint = FLinearColor(
						FParse::HexNumber(*TintHex.Mid(0, 2)) / 255.f,
						FParse::HexNumber(*TintHex.Mid(2, 2)) / 255.f,
						FParse::HexNumber(*TintHex.Mid(4, 2)) / 255.f, 1.f);
				}
			}
			const bool bHasTint = Recipe.Tint.A > 0.99f;
			Row->TryGetNumberField(TEXT("burn"), Recipe.Burn);
			Row->TryGetNumberField(TEXT("slowTime"), Recipe.SlowTime);
			Row->TryGetNumberField(TEXT("slow"), Recipe.Slow);
			Row->TryGetNumberField(TEXT("stun"), Recipe.Stun);
			const TArray<TSharedPtr<FJsonValue>>* Required = nullptr;
			if (!Row->TryGetArrayField(TEXT("requires"), Required) || !Required || Required->IsEmpty()
				|| Required->Num() >= WS2WeaponFusion::MaxIngredients || Recipe.Id.IsEmpty() || Ids.Contains(Recipe.Id)
				|| Recipe.Name.IsEmpty() || Recipe.Description.IsEmpty() || !Db.FindWeapon(Recipe.Base)
				|| !FMath::IsFinite(Recipe.Burn) || !FMath::IsFinite(Recipe.SlowTime)
				|| !FMath::IsFinite(Recipe.Slow) || !FMath::IsFinite(Recipe.Stun)) continue;
			if (!bHasTint || Recipe.Style.IsEmpty() || Recipe.MeshPath.IsEmpty()) continue;
			bool bValid = true;
			TSet<FString> Seen;
			for (const TSharedPtr<FJsonValue>& Item : *Required)
			{
				if (!Item.IsValid() || Item->Type != EJson::String) { bValid = false; break; }
				const FString Id = Item->AsString();
				if (Id == Recipe.Base || Seen.Contains(Id) || !Db.FindWeapon(Id)) { bValid = false; break; }
				Seen.Add(Id);
				Recipe.Requires.Add(Id);
			}
			if (!bValid) continue;
			Recipe.Burn = FMath::Clamp(Recipe.Burn, 0.f, 4.f);
			Recipe.SlowTime = FMath::Clamp(Recipe.SlowTime, 0.f, 1.f);
			Recipe.Slow = FMath::Clamp(Recipe.Slow, 0.f, .8f);
			Recipe.Stun = FMath::Clamp(Recipe.Stun, 0.f, .2f);
			Ids.Add(Recipe.Id);
			Recipes.Add(MoveTemp(Recipe));
		}
		return Recipes;
	}
}

const TArray<WS2WeaponFusion::FRecipe>& WS2WeaponFusion::Recipes()
{
	static const TArray<FRecipe> Loaded = LoadFusionRecipes();
	return Loaded;
}

const WS2WeaponFusion::FRecipe* WS2WeaponFusion::FindRecipe(const FString& RecipeId)
{
	if (RecipeId.IsEmpty())
	{
		return nullptr;
	}
	for (const FRecipe& Recipe : Recipes())
	{
		if (Recipe.Id == RecipeId)
		{
			return &Recipe;
		}
	}
	return nullptr;
}

const WS2WeaponFusion::FRecipe* WS2WeaponFusion::MatchRecipe(const FString& Base,
	TConstArrayView<FWS2FusionIngredient> Donors)
{
	const FRecipe* Best = nullptr;
	for (const FRecipe& Recipe : Recipes())
	{
		if (Recipe.Base != Base || (Best && Recipe.Requires.Num() <= Best->Requires.Num())) continue;
		bool bMatches = true;
		for (const FString& Required : Recipe.Requires)
		{
			if (!Donors.ContainsByPredicate([&Required](const FWS2FusionIngredient& Part) { return Part.Id == Required; }))
			{
				bMatches = false;
				break;
			}
		}
		if (bMatches) Best = &Recipe;
	}
	return Best;
}

TArray<FWS2FusionRecipeView> WS2WeaponFusion::DescribeRecipes(TConstArrayView<FSlot> Slots)
{
	TArray<FWS2FusionRecipeView> Views;
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const auto NameOf = [&Db](const FString& Id)
	{
		const WS2::FWeaponDef* Def = Db.FindWeapon(Id);
		return Def ? Def->Name : Id;
	};
	for (const FRecipe& Recipe : WS2WeaponFusion::Recipes())
	{
		FWS2FusionRecipeView View;
		View.Id = Recipe.Id;
		View.Name = Recipe.Name;
		View.Description = Recipe.Description;
		View.BaseId = Recipe.Base;
		View.Requires = Recipe.Requires;
		View.Formula = NameOf(Recipe.Base);
		for (const FString& Required : Recipe.Requires)
		{
			View.Formula += TEXT(" + ") + NameOf(Required);
		}
		TArray<FString> Missing;
		for (const FString& Required : Recipe.Requires)
		{
			bool bFound = false;
			for (const FSlot& Slot : Slots)
			{
				if (Slot.Base.Id == Required || Slot.Donors.ContainsByPredicate(
					[&Required](const FWS2FusionIngredient& Part) { return Part.Id == Required; }))
				{
					bFound = true;
					break;
				}
			}
			if (bFound) ++View.Progress;
			else Missing.Add(NameOf(Required));
		}
		View.Total = Recipe.Requires.Num();
		bool bHasBase = false;
		for (const FSlot& Slot : Slots)
		{
			if (Slot.Base.Id == Recipe.Base) bHasBase = true;
			if (Slot.Base.Id != Recipe.Base) continue;
			bool bAll = true;
			for (const FString& Required : Recipe.Requires)
			{
				if (!Slot.Donors.ContainsByPredicate(
					[&Required](const FWS2FusionIngredient& Part) { return Part.Id == Required; }))
				{
					bAll = false;
					break;
				}
			}
			if (bAll) View.bActive = true;
		}
		View.bHasBase = bHasBase;
		View.bReady = bHasBase && View.Progress == View.Total;
		View.bNearlyReady = bHasBase && !View.bActive && !View.bReady
			&& View.Total > 0 && View.Progress == View.Total - 1;
		View.Status = View.bActive ? TEXT("AKTIV") : (View.bReady ? TEXT("BEREIT")
			: (View.bNearlyReady ? TEXT("GLEICH SO WEIT") : TEXT("SAMMELN")));
		View.Missing = FString::Join(Missing, TEXT(", "));
		// Shop preview: what this recipe adds, built with the same tier rules as the real fusion.
		View.PreviewGains = PreviewRecipeGains(Recipe, Slots);
		Views.Add(MoveTemp(View));
	}
	return Views;
}

WS2WeaponFusion::EResult WS2WeaponFusion::ValidateInventory(const TArray<FSlot>& Slots,
	FValidateIngredient IsAllowed)
{
	TSet<FString> Owned;
	for (const FSlot& Slot : Slots)
	{
		if (Slot.Base.Id.IsEmpty())
		{
			if (!Slot.Donors.IsEmpty()) return EResult::InvalidIngredient;
			continue;
		}
		if (Slot.Donors.Num() + 1 > MaxIngredients) return EResult::LimitExceeded;
		const auto ValidateOne = [&](const FWS2FusionIngredient& Ingredient)
		{
			if (Ingredient.Id.IsEmpty() || Ingredient.Tier < 0 || !IsAllowed(Ingredient)) return EResult::InvalidIngredient;
			if (Owned.Contains(Ingredient.Id)) return EResult::DuplicateIngredient;
			Owned.Add(Ingredient.Id);
			return EResult::Success;
		};
		EResult Result = ValidateOne(Slot.Base);
		if (Result != EResult::Success) return Result;
		for (const FWS2FusionIngredient& Donor : Slot.Donors)
		{
			Result = ValidateOne(Donor);
			if (Result != EResult::Success) return Result;
		}
	}
	return EResult::Success;
}

WS2WeaponFusion::EResult WS2WeaponFusion::TryFuse(TArray<FSlot>& Slots, int32 Target, int32 Source,
	bool bEnabled, FValidateIngredient IsAllowed)
{
	if (!bEnabled) return EResult::Disabled;
	if (!Slots.IsValidIndex(Target) || !Slots.IsValidIndex(Source) || Target == Source) return EResult::InvalidSlots;
	const EResult Valid = ValidateInventory(Slots, IsAllowed);
	if (Valid != EResult::Success) return Valid;
	const FSlot& Left = Slots[Target];
	const FSlot& Right = Slots[Source];
	if (Left.Base.Id.IsEmpty() || Right.Base.Id.IsEmpty()) return EResult::EmptySlot;
	if (2 + Left.Donors.Num() + Right.Donors.Num() > MaxIngredients) return EResult::LimitExceeded;
	FSlot Merged = Left;
	Merged.Donors.Add(Right.Base);
	Merged.Donors.Append(Right.Donors);
	// No externally visible mutation occurs until every check succeeds.
	Slots[Target] = MoveTemp(Merged);
	Slots[Source] = FSlot{};
	return EResult::Success;
}

WS2::FWeaponTier WS2WeaponFusion::BuildTier(const WS2::FWeaponTier& Base,
	TConstArrayView<WS2::FWeaponTier> Donors, const FRecipe* Recipe)
{
	WS2::FWeaponTier Result = Base;
	const int32 Count = FMath::Min(Donors.Num(), MaxIngredients - 1);
	// At most +30% damage; no cadence, projectile-count or unbounded stacking.
	Result.Damage = Base.Damage * (1.f + .10f * Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const WS2::FWeaponTier& Donor = Donors[Index];
		// Preserve an innate element. Otherwise the first elemental ingredient
		// determines the visible projectile/contact element.
		if (Result.Element.IsEmpty() && !Donor.Element.IsEmpty()) Result.Element = Donor.Element;
		Result.Burn = FMath::Max(Result.Burn, FMath::Min(4.f, Donor.Burn * .25f));
		Result.SlowTime = FMath::Max(Result.SlowTime, FMath::Min(.6f, Donor.SlowTime * .25f));
		if (Donor.Slow > 0.f) Result.Slow = FMath::Max(Result.Slow, FMath::Min(.6f, Donor.Slow * .75f));
		Result.Stun = FMath::Max(Result.Stun, FMath::Min(.2f, Donor.Stun * .20f));
		Result.ArmorPierce = FMath::Max(Result.ArmorPierce, FMath::Min(.25f, Donor.ArmorPierce * .25f));
	}
	if (Recipe && Count > 0)
	{
		if (!Recipe->Element.IsEmpty()) Result.Element = Recipe->Element;
		Result.Burn = FMath::Max(Result.Burn, Recipe->Burn);
		Result.SlowTime = FMath::Max(Result.SlowTime, Recipe->SlowTime);
		if (Recipe->Slow > 0.f) Result.Slow = FMath::Max(Result.Slow, Recipe->Slow);
		Result.Stun = FMath::Max(Result.Stun, Recipe->Stun);
	}
	// Avoid the combat system's larger implicit status defaults when an
	// otherwise non-elemental base inherits shock/ice from an ingredient.
	if (Count > 0 && Result.Element == TEXT("shock") && Base.Element != TEXT("shock") && Result.Stun <= 0.f) Result.Stun = .2f;
	if (Count > 0 && Result.Element == TEXT("ice") && Base.Element != TEXT("ice") && Result.SlowTime <= 0.f) Result.SlowTime = .6f;
	// Fused weapons keep the previously established slow strength unless a
	// donor or recipe names a stronger value; zero still uses the combat default.
	if (Count > 0 && Result.SlowTime > 0.f && Result.Slow < .45f) Result.Slow = .45f;
	return Result;
}

FString WS2WeaponFusion::DescribeGains(const WS2::FWeaponTier& Base, const WS2::FWeaponTier& Fused)
{
	const auto German = [](float Value, int32 Decimals) -> FString
	{
		FString Text = Decimals > 0 ? FString::Printf(TEXT("%0.1f"), Value) : FString::Printf(TEXT("%0.0f"), Value);
		return Text.Replace(TEXT("."), TEXT(","));
	};
	const auto ElementLabel = [](const FString& Element) -> FString
	{
		if (Element == TEXT("burn")) return FString(TEXT("Brand"));
		if (Element == TEXT("fire")) return FString(TEXT("Feuer"));
		if (Element == TEXT("ice")) return FString(TEXT("Eis"));
		if (Element == TEXT("fire_ice")) return FString(TEXT("Feuer & Eis"));
		if (Element == TEXT("shock")) return FString(TEXT("Schock"));
		if (Element == TEXT("boom")) return FString(TEXT("Explosiv"));
		return Element;
	};
	TArray<FString> Parts;
	if (Base.Damage > 0.f && Fused.Damage > Base.Damage + KINDA_SMALL_NUMBER)
	{
		const int32 Percent = FMath::RoundToInt((Fused.Damage / Base.Damage - 1.f) * 100.f);
		if (Percent > 0) Parts.Add(FString::Printf(TEXT("+%d %% Schaden"), Percent));
	}
	if (Fused.Element != Base.Element && !Fused.Element.IsEmpty())
	{
		Parts.Add(FString::Printf(TEXT("+%s-Effekt"), *ElementLabel(Fused.Element)));
	}
	if (Fused.Burn > Base.Burn + KINDA_SMALL_NUMBER)
	{
		Parts.Add(FString::Printf(TEXT("+Brand (%s/s)"), *German(Fused.Burn, 1)));
	}
	if (Fused.SlowTime > Base.SlowTime + KINDA_SMALL_NUMBER)
	{
		Parts.Add(FString::Printf(TEXT("+Verlangsamung %s s"), *German(Fused.SlowTime, 1)));
	}
	if (Fused.Slow > Base.Slow + KINDA_SMALL_NUMBER)
	{
		Parts.Add(FString::Printf(TEXT("+%d %% Verlangsamung"), FMath::RoundToInt(Fused.Slow * 100.f)));
	}
	if (Fused.Stun > Base.Stun + KINDA_SMALL_NUMBER)
	{
		Parts.Add(FString::Printf(TEXT("+Betäubung %s s"), *German(Fused.Stun, 1)));
	}
	if (Fused.ArmorPierce > Base.ArmorPierce + KINDA_SMALL_NUMBER)
	{
		Parts.Add(FString::Printf(TEXT("+%d %% Rüstungsdurchschlag"), FMath::RoundToInt(Fused.ArmorPierce * 100.f)));
	}
	return FString::Join(Parts, TEXT(" · "));
}

FString WS2WeaponFusion::PreviewFusionGains(TConstArrayView<FSlot> Slots, int32 Target, int32 Source,
	bool bEnabled, FValidateIngredient IsAllowed)
{
	if (!bEnabled)
	{
		return FString();
	}
	// Work on a copy: TryFuse applies the same merge the real transaction uses,
	// so the preview can never drift from what the shop fusion produces.
	TArray<FSlot> Merged(Slots);
	if (TryFuse(Merged, Target, Source, bEnabled, IsAllowed) != EResult::Success)
	{
		return FString();
	}
	const FSlot& Result = Merged[Target];
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FWeaponDef* BaseDef = Db.FindWeapon(Result.Base.Id);
	if (!BaseDef)
	{
		return FString();
	}
	const WS2::FWeaponTier& BaseTier = BaseDef->GetTier(Result.Base.Tier);
	TArray<WS2::FWeaponTier> DonorTiers;
	DonorTiers.Reserve(Result.Donors.Num());
	for (const FWS2FusionIngredient& Donor : Result.Donors)
	{
		if (const WS2::FWeaponDef* DonorDef = Db.FindWeapon(Donor.Id))
		{
			DonorTiers.Add(DonorDef->GetTier(Donor.Tier));
		}
	}
	const FRecipe* Recipe = MatchRecipe(Result.Base.Id, Result.Donors);
	return DescribeGains(BaseTier, BuildTier(BaseTier, DonorTiers, Recipe));
}

FString WS2WeaponFusion::PreviewRecipeGains(const FRecipe& Recipe, TConstArrayView<FSlot> Slots)
{
	const WS2::FDatabase& Db = WS2::FDatabase::Get();
	const WS2::FWeaponDef* BaseDef = Db.FindWeapon(Recipe.Base);
	if (!BaseDef)
	{
		return FString();
	}
	const auto OwnedTier = [&Slots](const FString& Id, int32 Fallback)
	{
		for (const FSlot& Slot : Slots)
		{
			if (Slot.Base.Id == Id) return Slot.Base.Tier;
			for (const FWS2FusionIngredient& Donor : Slot.Donors)
			{
				if (Donor.Id == Id) return Donor.Tier;
			}
		}
		return Fallback;
	};
	const WS2::FWeaponTier& Base = BaseDef->GetTier(OwnedTier(Recipe.Base, 0));
	TArray<WS2::FWeaponTier> DonorTiers;
	TSet<FString> Used;
	Used.Add(Recipe.Base);
	for (const FString& Required : Recipe.Requires)
	{
		if (Used.Contains(Required)) continue;
		const WS2::FWeaponDef* RequiredDef = Db.FindWeapon(Required);
		if (!RequiredDef) continue;
		Used.Add(Required);
		DonorTiers.Add(RequiredDef->GetTier(OwnedTier(Required, 0)));
	}
	if (DonorTiers.IsEmpty())
	{
		return FString();
	}
	return DescribeGains(Base, BuildTier(Base, DonorTiers, &Recipe));
}

bool WS2WeaponFusion::IsRecipeDiscovered(const FString& RecipeId, TConstArrayView<FString> DiscoveredIds)
{
	return FindRecipe(RecipeId) != nullptr && DiscoveredIds.Contains(RecipeId);
}

int32 WS2WeaponFusion::CountDiscoveredRecipes(TConstArrayView<FString> DiscoveredIds)
{
	int32 Count = 0;
	for (const FRecipe& Recipe : Recipes())
	{
		if (DiscoveredIds.Contains(Recipe.Id)) ++Count;
	}
	return Count;
}

bool WS2WeaponFusion::RecordDiscoveredRecipe(TArray<FString>& DiscoveredIds, const FString& RecipeId)
{
	if (!FindRecipe(RecipeId) || DiscoveredIds.Contains(RecipeId))
	{
		return false;
	}
	DiscoveredIds.Add(RecipeId);
	return true;
}

void WS2WeaponFusion::NormalizeDiscoveredRecipes(TArray<FString>& DiscoveredIds)
{
	TArray<FString> Clean;
	for (const FRecipe& Recipe : Recipes())
	{
		if (DiscoveredIds.Contains(Recipe.Id))
		{
			Clean.AddUnique(Recipe.Id);
		}
	}
	DiscoveredIds = MoveTemp(Clean);
}
