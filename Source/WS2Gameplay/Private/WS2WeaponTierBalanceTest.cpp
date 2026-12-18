#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "WS2Data.h"
#include "WS2MerchantDraw.h"
#include "WS2WaveCadence.h"

namespace
{
	constexpr float TestArmorMitigationPerPoint = 0.30f;
	constexpr float TestArmorMinDamageShare = 0.15f;
	constexpr int32 TestEliteArmor = 9;

	float MitigatedDamage(float Damage)
	{
		const float Floor = Damage * TestArmorMinDamageShare;
		return FMath::Max(Floor, Damage - TestEliteArmor * TestArmorMitigationPerPoint);
	}

	float EliteTtk(const WS2::FWeaponDef& Weapon, int32 TierIndex, float EliteHp)
	{
		const WS2::FWeaponTier& Tier = Weapon.GetTier(TierIndex);
		const int32 Pellets = FMath::Max(1, Tier.Pellets);
		const float PerPellet = MitigatedDamage(Tier.Damage);
		const float Dps = Pellets * PerPellet / FMath::Max(0.04f, Tier.Cooldown);
		return Dps > KINDA_SMALL_NUMBER ? EliteHp / Dps : TNumericLimits<float>::Max();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWS2WeaponTierBalanceTest, "WS2.Balance.TtkWindows",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWS2WeaponTierBalanceTest::RunTest(const FString& Parameters)
{
	WS2::FDatabase& Db = WS2::FDatabase::Get();
	if (!TestTrue(TEXT("game data loaded"), Db.EnsureLoaded())) return false;
	const WS2::FEnemyDef* Elite = Db.FindEnemy(TEXT("elite"));
	if (!TestNotNull(TEXT("elite enemy exists"), Elite)) return false;

	const float EliteHp = Elite->Hp * WS2::WaveCadence::EnemyHealthScaleFor(Elite->Hp, 20, 1);
	TestTrue(TEXT("wave 20 elite uses the current 904.8 HP target"), FMath::IsNearlyEqual(EliteHp, 904.8f, 0.1f));

	TArray<float> T3Ttks;
	TArray<float> T4Ttks;
	TArray<double> TierPriceDps[5];
	for (const WS2::FWeaponDef& Weapon : Db.Weapons)
	{
		if (!TestTrue(*FString::Printf(TEXT("%s has all five tiers"), *Weapon.Id), Weapon.Tiers.Num() == 5)) continue;
		const WS2::FWeaponTier& T3 = Weapon.Tiers[3];
		const WS2::FWeaponTier& T4 = Weapon.Tiers[4];
		const float T3Dps = FMath::Max(1, T3.Pellets) * T3.Damage / T3.Cooldown;
		const float T4Dps = FMath::Max(1, T4.Pellets) * T4.Damage / T4.Cooldown;
		const float DpsRatio = T4Dps / T3Dps;
		TestTrue(*FString::Printf(TEXT("%s tier V DPS grows 1.15-1.35x"), *Weapon.Id),
			DpsRatio >= 1.15f - 1e-4f && DpsRatio <= 1.35f + 1e-4f);
		const float Cap = Weapon.Id.StartsWith(TEXT("leg_")) ? 1300.f : 650.f;
		TestTrue(*FString::Printf(TEXT("%s tier V stays under the DPS cap"), *Weapon.Id), T4Dps <= Cap);
		const float PriceRatio = static_cast<float>(T4.Price) / FMath::Max(1, T3.Price);
		TestTrue(*FString::Printf(TEXT("%s tier V price is 1.8-2.2x tier IV"), *Weapon.Id),
			PriceRatio >= 1.8f - 1e-4f && PriceRatio <= 2.2f + 1e-4f);
		const int32 ShopPrice16 = WS2MerchantDraw::WeaponShopPrice(T4.Price, 4, 16);
		TestTrue(*FString::Printf(TEXT("%s tier V shop price at wave 16 is 64-106"), *Weapon.Id),
			ShopPrice16 >= 64 && ShopPrice16 <= 106);
		T3Ttks.Add(EliteTtk(Weapon, 3, EliteHp));
		T4Ttks.Add(EliteTtk(Weapon, 4, EliteHp));
		for (int32 TierIndex = 0; TierIndex < 5; ++TierIndex)
		{
			const WS2::FWeaponTier& Tier = Weapon.Tiers[TierIndex];
			const double Dps = FMath::Max(1, Tier.Pellets) * Tier.Damage / Tier.Cooldown;
			TierPriceDps[TierIndex].Add(Tier.Price / Dps);
		}
	}
	TestEqual(TEXT("all 48 weapons entered the TTK window check"), T4Ttks.Num(), 48);

	const auto Median = [](TArray<float>& Values)
	{
		Values.Sort();
		return Values.Num() > 0 ? 0.5f * (Values[(Values.Num() - 1) / 2] + Values[Values.Num() / 2]) : 0.f;
	};
	const float T3Median = Median(T3Ttks);
	const float T4Median = Median(T4Ttks);
	TestTrue(*FString::Printf(TEXT("tier V cuts the wave 20 elite median TTK (%.2f s -> %.2f s)"), T3Median, T4Median),
		T4Median < T3Median * 0.85f && T4Median > T3Median * 0.70f);
	for (int32 TierIndex = 0; TierIndex < 5; ++TierIndex)
	{
		if (!TestTrue(TEXT("tier has price/DPS samples"), TierPriceDps[TierIndex].Num() == 48)) return false;
		TierPriceDps[TierIndex].Sort();
		const double MedianPriceDps = 0.5 * (TierPriceDps[TierIndex][23] + TierPriceDps[TierIndex][24]);
		if (TierIndex > 0)
		{
			TierPriceDps[TierIndex - 1].Sort();
			const double LowerMedian = 0.5 * (TierPriceDps[TierIndex - 1][23] + TierPriceDps[TierIndex - 1][24]);
			TestTrue(*FString::Printf(TEXT("median price/DPS rises from T%d to T%d"), TierIndex - 1, TierIndex),
				MedianPriceDps > LowerMedian);
		}
	}
	return true;
}
#endif
