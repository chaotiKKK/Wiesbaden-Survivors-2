#include "WS2AudioPalette.h"
#include "WS2BossDefeatAudio.h"
#include "WS2ImpactAudio.h"

namespace WS2Audio::Palette
{
	namespace
	{
		struct FClipLevel
		{
			float Seconds;
			float Peak;
		};

		struct FNoise
		{
			float Low = 0.f;
			float Band = 0.f;
			float Air = 0.f;
		};

		bool IsSignatureWeaponCue(ESfx Sfx)
		{
			return Sfx >= ESfx::WeaponCrate && Sfx <= ESfx::WeaponPetraRuestungsbrecher;
		}

		FClipLevel ClipLevel(ESfx Sfx)
		{
			if (IsSignatureWeaponCue(Sfx))
			{
				const int32 Variation = static_cast<int32>(Sfx) - static_cast<int32>(ESfx::WeaponCrate);
				return { 0.085f + 0.011f * (Variation % 6), 0.36f + 0.019f * (Variation % 8) };
			}
			if (Detail::IsWeaponHitCue(Sfx))
			{
				const int32 Index = static_cast<int32>(Sfx) - static_cast<int32>(ESfx::HitWeaponPistol);
				return { 0.104f + 0.002f * (Index % 4), 0.40f + 0.012f * (Index % 5) };
			}
			switch (Sfx)
			{
			case ESfx::Shot:          return { 0.093f, 0.40f };
			case ESfx::Hit:           return { 0.112f, 0.46f };
			case ESfx::HitHeavy:      return { 0.107f, 0.45f };
			case ESfx::HitMelee:      return { 0.112f, 0.45f };
			case ESfx::HitElectric:   return { 0.108f, 0.41f };
			case ESfx::HitSlug:       return { 0.110f, 0.48f };
			case ESfx::HitWater:      return { 0.112f, 0.40f };
			case ESfx::HitSonic:      return { 0.099f, 0.42f };
			case ESfx::HitNotes:      return { 0.104f, 0.43f };
			case ESfx::HitDirective:  return { 0.096f, 0.44f };
			case ESfx::HitRail:       return { 0.108f, 0.46f };
			case ESfx::HitPlasma:     return { 0.102f, 0.43f };
			case ESfx::HitEmber:      return { 0.105f, 0.41f };
			case ESfx::HitFrost:      return { 0.109f, 0.42f };
			case ESfx::HitToxin:      return { 0.102f, 0.40f };
			case ESfx::HitGravity:    return { 0.111f, 0.47f };
			case ESfx::Kill:          return { 0.172f, 0.65f };
			case ESfx::Pickup:        return { 0.192f, 0.44f };
			case ESfx::PerfectEvade:  return { 0.260f, 0.56f };
			case ESfx::SecondaryReady: return { 0.230f, 0.46f };
			case ESfx::LevelUp:       return { 0.455f, 0.62f };
			case ESfx::Wave:          return { 0.453f, 0.50f };
			case ESfx::Boss:          return { 0.823f, 0.63f };
			case ESfx::Down:          return { 0.445f, 0.62f };
			case ESfx::Shop:          return { 0.254f, 0.48f };
			case ESfx::Win:           return { 0.714f, 0.66f };
			case ESfx::Ability:       return { 0.310f, 0.62f };
			case ESfx::AbilityImpact: return { 0.298f, 0.64f };
			case ESfx::BossWarning:   return { 0.338f, 0.70f };
			case ESfx::Defeat:        return { 0.845f, 0.62f };
			case ESfx::Revive:        return { 0.382f, 0.56f };
			case ESfx::HitBlocked:    return { 0.165f, 0.55f };
			case ESfx::HitCritical:   return { 0.208f, 0.62f };
			case ESfx::WeaponPistol:    return { 0.101f, 0.43f };
			case ESfx::WeaponSmg:       return { 0.068f, 0.34f };
			case ESfx::WeaponShotgun:   return { 0.219f, 0.54f };
			case ESfx::WeaponChaingun:  return { 0.091f, 0.39f };
			case ESfx::WeaponSniper:    return { 0.237f, 0.50f };
			case ESfx::WeaponRail:      return { 0.158f, 0.47f };
			case ESfx::WeaponWater:     return { 0.36f, 0.34f };
			case ESfx::WeaponNunchaku:  return { 0.153f, 0.39f };
			case ESfx::WeaponTesla:     return { 0.185f, 0.44f };
			case ESfx::WeaponNotes:     return { 0.224f, 0.46f };
			case ESfx::WeaponWrench:    return { 0.142f, 0.45f };
			case ESfx::WeaponSonic:     return { 0.168f, 0.42f };
			case ESfx::WeaponDirective: return { 0.133f, 0.42f };
			case ESfx::WeaponHammer:    return { 0.218f, 0.52f };
			case ESfx::CrateBreak:      return { 0.240f, 0.63f };
			case ESfx::WeaponKnife:     return { 0.110f, 0.41f };
			case ESfx::WeaponChainsaw:  return { 0.146f, 0.46f };
			case ESfx::WeaponDart:      return { 0.104f, 0.38f };
			case ESfx::CoverRicochet:   return { 0.116f, 0.41f };
			case ESfx::CoverSplash:     return { 0.190f, 0.43f };
			case ESfx::FlowStageUp:      return { 0.200f, 0.52f };
			case ESfx::ZugabeReady:      return { 0.540f, 0.68f };
			case ESfx::ZugabeSpent:      return { 0.360f, 0.62f };
			case ESfx::ContractChosen:   return { 0.230f, 0.48f };
			case ESfx::ContractFulfilled: return { 0.480f, 0.64f };
			case ESfx::ContractFailed:   return { 0.340f, 0.48f };
			case ESfx::BountySpawn:      return { 0.440f, 0.66f };
			case ESfx::BountyKill:       return { 0.380f, 0.64f };
			case ESfx::BountyMiss:       return { 0.300f, 0.42f };
			case ESfx::ArenaKill:        return { 0.360f, 0.62f };
			case ESfx::BrescheBreak:     return { 0.320f, 0.70f };
			case ESfx::BrescheShatter:   return { 0.480f, 0.74f };
			// Non-boss warning family: louder, slightly longer alarm pulses so
			// normal enemy wind-ups stand apart from weapon and impact sounds.
			case ESfx::DangerMeleeRunner:  return { 0.220f, 0.74f };
			case ESfx::DangerMeleeWalker:  return { 0.280f, 0.76f };
			case ESfx::DangerRangedBolt:   return { 0.200f, 0.74f };
			case ESfx::DangerRangedSpitter:return { 0.240f, 0.76f };
			case ESfx::DangerRangedBurst:  return { 0.340f, 0.78f };
			case ESfx::DangerMortar:       return { 0.400f, 0.76f };
			case ESfx::DangerExploder:     return { 0.280f, 0.80f };
			case ESfx::DangerBossRing:     return { 0.360f, 0.68f };
			case ESfx::DangerBossFan:      return { 0.380f, 0.68f };
			case ESfx::DangerBossCross:    return { 0.400f, 0.70f };
			case ESfx::DangerBossScatter:  return { 0.380f, 0.66f };
			case ESfx::DangerBossCharge:   return { 0.420f, 0.72f };
			case ESfx::DangerBossBulwark:  return { 0.320f, 0.64f };
			case ESfx::DangerBossMend:     return { 0.300f, 0.60f };
			case ESfx::DangerBossBlink:    return { 0.250f, 0.60f };
			case ESfx::DangerBossRally:    return { 0.330f, 0.64f };
			case ESfx::BossSigKurhaus:      return { 0.520f, 0.76f };
			case ESfx::BossSigNerobahn:     return { 0.480f, 0.68f };
			case ESfx::BossSigKochbrunnen:  return { 0.560f, 0.66f };
			case ESfx::BossSigRogueki:      return { 0.410f, 0.70f };
			case ESfx::BossSigBergbahn:     return { 0.540f, 0.72f };
			case ESfx::BossSigSirenkollektiv: return { 0.640f, 0.68f };
			case ESfx::BossSigThermalquelle: return { 0.500f, 0.72f };
			case ESfx::BossSigMarktturm:    return { 0.600f, 0.74f };
			case ESfx::WeaponTierUp:        return { 0.340f, 0.66f };
			case ESfx::FusionComplete:      return { 0.560f, 0.74f };
			case ESfx::CoopSignalDown:        return { 0.430f, 0.68f };
			case ESfx::CoopSignalRevive:      return { 0.440f, 0.64f };
			case ESfx::CoopSignalReady:       return { 0.300f, 0.60f };
			case ESfx::CoopSignalSlap:        return { 0.230f, 0.66f };
			case ESfx::CoopSignalAbility:     return { 0.320f, 0.62f };
			case ESfx::CoopSignalZugabeReady: return { 0.520f, 0.70f };
			case ESfx::CoopSignalZugabe:      return { 0.460f, 0.70f };
			case ESfx::CoopSignalEvade:       return { 0.260f, 0.56f };
			case ESfx::ArenaMoodKurpark:      return { 0.720f, 0.62f };
			case ESfx::ArenaMoodInnenstadt:   return { 0.680f, 0.60f };
			case ESfx::ArenaMoodSchlachthof:  return { 0.640f, 0.64f };
			case ESfx::ArenaMoodLabor:        return { 0.560f, 0.58f };
			case ESfx::ArenaMoodRheinufer:    return { 0.780f, 0.60f };
			case ESfx::ArenaMoodWarmerdamm:   return { 0.820f, 0.62f };
			case ESfx::ArenaMoodNeroberg:     return { 0.700f, 0.60f };
			default:                  return { 0.f, 0.f };
			}
		}

		float Strike(float Time, float Attack, float Decay)
		{
			return Time < 0.f ? 0.f : FMath::Min(1.f, Time / Attack) * FMath::Exp(-Decay * Time);
		}

		float Sine(float Time, float Hertz, float Pitch, float Slope = 0.f)
		{
			const float Cycles = Time * (Hertz + Time * Slope * 0.5f);
			return FMath::Sin(2.f * PI * Cycles * Pitch);
		}

		float Bell(float Time, float Hertz, float Pitch, float Decay = 13.f)
		{
			if (Time < 0.f)
			{
				return 0.f;
			}
			return Sine(Time, Hertz, Pitch) * Strike(Time, 0.004f, Decay)
				+ 0.32f * Sine(Time, Hertz * 2.01f, Pitch) * Strike(Time, 0.003f, Decay * 2.f)
				+ 0.17f * Sine(Time, Hertz * 2.76f, Pitch) * Strike(Time, 0.002f, Decay * 3.5f);
		}

		float AlarmPulse(float Time, float Hertz, float Pitch, float Length, const FNoise& Noise)
		{
			if (Time < 0.f || Time >= Length)
			{
				return 0.f;
			}
			const float Tail = FMath::Min(1.f, (Length - Time) * 100.f);
			const float Body = Sine(Time, Hertz, Pitch, 190.f)
				+ 0.43f * Sine(Time, Hertz * 2.04f, Pitch, 280.f)
				+ 0.18f * Sine(Time, Hertz * 3.08f, Pitch);
			return Tail * (Strike(Time, 0.005f, 12.f) * Body
				+ 0.36f * Strike(Time, 0.002f, 75.f) * Noise.Band);
		}

		float RenderSample(ESfx Sfx, float T, float Pitch, const FNoise& Noise)
		{
			if (IsSignatureWeaponCue(Sfx))
			{
				const int32 Index = static_cast<int32>(Sfx) - static_cast<int32>(ESfx::WeaponCrate);
				const float Hertz = 148.f + Index * 9.7f + (Index % 5) * 41.f;
				const float Sweep = Index % 4 == 0 ? -1180.f : Index % 4 == 1 ? 1650.f : Index % 4 == 2 ? -420.f : 760.f;
				const float Decay = 42.f + (Index % 7) * 19.f;
				const float Attack = 0.0011f + 0.0002f * (Index % 4);
				const float Bright = 0.55f + 0.35f * FMath::Abs(FMath::Sin(Index * 1.37f));
				const float RingAt = T - (0.018f + 0.006f * (Index % 5));
				const float RingHertz = Hertz * (2.2f + 0.23f * (Index % 5));
				return Strike(T, Attack, Decay) * (Bright * Noise.Air + 0.45f * Noise.Band + 0.30f * Noise.Low
						+ 0.72f * Sine(T, Hertz, Pitch, Sweep))
					+ 0.26f * Bell(RingAt, RingHertz, Pitch, 36.f + (Index % 4) * 11.f);
			}
			if (Detail::IsWeaponHitCue(Sfx))
			{
				// Every weapon id gets its own short contact voice: a different
				// body pitch, sweep, decay and ring tone per weapons.json index.
				const int32 Index = static_cast<int32>(Sfx) - static_cast<int32>(ESfx::HitWeaponPistol);
				const float Hertz = 122.f + Index * 9.1f + (Index % 5) * 53.f;
				const float Sweep = Index % 4 == 0 ? -820.f : Index % 4 == 1 ? 1120.f : Index % 4 == 2 ? -310.f : 610.f;
				const float Decay = 46.f + (Index % 7) * 17.f;
				const float Attack = 0.0012f + 0.00025f * (Index % 4);
				const float Bright = 0.55f + 0.32f * FMath::Abs(FMath::Sin(Index * 1.19f));
				const float RingAt = T - (0.012f + 0.004f * (Index % 5));
				const float RingHertz = 980.f + Index * 43.f + (Index % 5) * 160.f;
				return Strike(T, Attack, Decay) * (Bright * Noise.Air + 0.50f * Noise.Band + 0.36f * Noise.Low
						+ 0.78f * Sine(T, Hertz, Pitch, Sweep))
					+ 0.28f * Bell(RingAt, RingHertz, Pitch, 44.f + (Index % 5) * 8.f);
			}
			switch (Sfx)
			{
			case ESfx::Shot:
				return Strike(T, 0.0018f, 90.f) * (0.80f * Noise.Air + 0.55f * Noise.Band)
					+ Strike(T, 0.0025f, 42.f) * (0.90f * Sine(T, 165.f, Pitch, -940.f) + 0.26f * Sine(T, 417.f, Pitch, -1550.f))
					+ Strike(T - 0.035f, 0.0015f, 130.f) * (0.34f * Noise.Band + 0.17f * Noise.Air);
			case ESfx::Hit:
				return Strike(T, 0.003f, 37.f) * (0.78f * Sine(T, 138.f, Pitch, -790.f) + 0.56f * Noise.Low)
					+ Strike(T, 0.002f, 76.f) * (0.70f * Noise.Band + 0.24f * Noise.Air);
			case ESfx::HitHeavy:
				return Strike(T, 0.0012f, 150.f) * (0.74f * Noise.Air + 0.65f * Noise.Band)
					+ Strike(T, 0.0023f, 46.f) * (0.96f * Sine(T, 156.f, Pitch, -780.f) + 0.37f * Noise.Low)
					+ Strike(T - 0.018f, 0.0011f, 155.f) * (0.55f * Noise.Band + 0.20f * Noise.Air);
			case ESfx::HitMelee:
				return Strike(T, 0.0040f, 30.f) * (0.98f * Sine(T, 98.f, Pitch, -340.f)
					+ 0.32f * Sine(T, 192.f, Pitch, -530.f) + 0.45f * Noise.Low)
					+ Strike(T, 0.0018f, 99.f) * (0.45f * Noise.Band + 0.17f * Noise.Air)
					+ Strike(T - 0.032f, 0.006f, 68.f) * (0.40f * Noise.Low + 0.27f * Noise.Band);
			case ESfx::HitElectric:
				return Strike(T, 0.001f, 53.f) * (0.82f * Sine(T, 2280.f, Pitch, -17900.f)
					+ 0.36f * Sine(T, 514.f, Pitch, -2100.f))
					+ Strike(T, 0.0012f, 104.f) * (0.43f * Noise.Air + 0.24f * Noise.Band)
					+ Strike(T - 0.027f, 0.0014f, 74.f) * (0.66f * Sine(T, 1680.f, Pitch, -11300.f) + 0.32f * Noise.Air);
			case ESfx::HitSlug:
				// Heavy single impact with a deep punch and a sharp, narrow crack.
				return Strike(T, 0.0012f, 48.f) * (0.98f * Sine(T, 112.f, Pitch, -520.f) + 0.42f * Noise.Low)
					+ Strike(T, 0.0009f, 118.f) * (0.62f * Noise.Air + 0.38f * Noise.Band)
					+ 0.28f * Bell(T - 0.018f, 1480.f, Pitch, 82.f);
			case ESfx::HitWater:
				// Wet slap: soft low thump followed by a bubbling band tail.
				return Strike(T, 0.0035f, 41.f) * (0.84f * Sine(T, 172.f, Pitch, -880.f) + 0.62f * Noise.Low)
					+ Strike(T - 0.009f, 0.0040f, 64.f) * (0.70f * Noise.Band + 0.28f * Noise.Air)
					+ 0.24f * Bell(T - 0.026f, 610.f, Pitch, 66.f);
			case ESfx::HitSonic:
				// Short pressure ring: two close low-mid fronts.
				return Strike(T, 0.0040f, 36.f) * (0.88f * Sine(T, 238.f, Pitch, -760.f) + 0.32f * Sine(T, 477.f, Pitch, -1320.f))
					+ 0.44f * Strike(T - 0.020f, 0.0040f, 52.f) * (0.65f * Sine(T, 319.f, Pitch, -610.f) + 0.30f * Noise.Band);
			case ESfx::HitNotes:
				// Muted musical pluck with an octave shimmer.
				return Strike(T, 0.0020f, 35.f) * (0.75f * Sine(T, 587.33f, Pitch) + 0.22f * Sine(T, 1174.66f, Pitch))
					+ 0.34f * Bell(T - 0.016f, 880.f, Pitch, 58.f) + 0.20f * Strike(T, 0.002f, 95.f) * Noise.Band;
			case ESfx::HitDirective:
			{
				// Buzzy mid horn chirp with amplitude teeth.
				const float Teeth = 0.68f + 0.32f * Sine(T, 61.f, Pitch, -170.f);
				return Strike(T, 0.0025f, 44.f) * Teeth * (0.80f * Sine(T, 720.f, Pitch, 820.f)
					+ 0.34f * Sine(T, 1410.f, Pitch, -1500.f) + 0.32f * Noise.Band);
			}
			case ESfx::HitRail:
				// Piercing rail snap with a fast falling harmonic tail.
				return Strike(T, 0.0010f, 69.f) * (0.86f * Noise.Air + 0.40f * Noise.Band)
					+ Strike(T - 0.006f, 0.0030f, 32.f) * (0.76f * Sine(T, 1260.f, Pitch, -11800.f)
						+ 0.34f * Sine(T, 3150.f, Pitch, -24200.f));
			case ESfx::HitPlasma:
				// Glossy plasma pop with a rising electric glint.
				return Strike(T, 0.0020f, 50.f) * (0.84f * Sine(T, 268.f, Pitch, 1120.f) + 0.30f * Noise.Low)
					+ 0.60f * Strike(T - 0.010f, 0.0030f, 56.f) * Sine(T, 940.f, Pitch, 4300.f);
			case ESfx::HitEmber:
				// Burning sizzle over a dry low thump.
				return Strike(T, 0.0022f, 42.f) * (0.86f * Sine(T, 146.f, Pitch, -590.f) + 0.48f * Noise.Low)
					+ Strike(T, 0.0016f, 88.f) * (0.56f * Noise.Air + 0.30f * Noise.Band)
					+ 0.22f * Bell(T - 0.032f, 2050.f, Pitch, 94.f);
			case ESfx::HitFrost:
				// Glassy icy tick with two high, fast-decaying pings.
				return Strike(T, 0.0014f, 78.f) * (0.46f * Noise.Air + 0.28f * Noise.Band)
					+ 0.62f * Bell(T, 2340.f, Pitch, 72.f) + 0.36f * Bell(T - 0.022f, 3510.f, Pitch, 88.f);
			case ESfx::HitToxin:
				// Dull wet squelch with a slow bubbling wobble.
				return Strike(T, 0.0045f, 38.f) * (0.78f * Sine(T, 126.f, Pitch, -440.f) + 0.52f * Noise.Low)
					+ Strike(T - 0.011f, 0.0040f, 62.f) * (0.58f * Noise.Band + 0.24f * Noise.Air)
					+ 0.20f * Bell(T - 0.030f, 402.f, Pitch, 58.f);
			case ESfx::HitGravity:
				// Deep imploding thud with a downward sweep.
				return Strike(T, 0.0030f, 31.f) * (1.02f * Sine(T, 74.f, Pitch, -390.f)
					+ 0.36f * Sine(T, 148.f, Pitch, -720.f) + 0.46f * Noise.Low)
					+ Strike(T - 0.013f, 0.0020f, 96.f) * (0.32f * Noise.Band + 0.20f * Noise.Air);
			case ESfx::Kill:
			{
				const float Pop = Strike(T, 0.0017f, 50.f) * (1.25f * Sine(T, 432.f, Pitch, -9100.f)
					+ 0.43f * Sine(T, 806.f, Pitch, -17400.f) + 0.32f * Noise.Band);
				const float WetBody = Strike(T - 0.006f, 0.0040f, 38.f) * (0.85f * Sine(T, 168.f, Pitch, -1150.f)
					+ 0.76f * Noise.Low);
				const float Slap = Strike(T, 0.0009f, 154.f) * (0.55f * Noise.Band + 0.56f * Noise.Air);
				const float Spray = Strike(T - 0.016f, 0.004f, 46.f) * (0.60f * Noise.Band + 0.34f * Noise.Air);
				const auto Droplet = [&](float Offset, float Hertz)
				{
					const float Time = T - Offset;
					return Strike(Time, 0.0018f, 124.f) * (0.52f * Noise.Band + 0.39f * Noise.Air
						+ 0.30f * Sine(Time, Hertz, Pitch, -2400.f));
				};
				return Pop + WetBody + Slap + Spray + 0.74f * Droplet(0.043f, 520.f) + 0.52f * Droplet(0.078f, 415.f);
			}
			case ESfx::Pickup:
				return 0.74f * Bell(T, 743.f, Pitch, 26.f) + 0.40f * Bell(T - 0.052f, 1114.f, Pitch, 25.f);
			case ESfx::LevelUp:
				return 0.6f * Bell(T, 440.f, Pitch) + 0.60f * Bell(T - 0.071f, 554.37f, Pitch)
					+ 0.60f * Bell(T - 0.137f, 659.25f, Pitch) + 0.78f * Bell(T - 0.218f, 880.f, Pitch);
			case ESfx::Wave:
				return 0.69f * Strike(T, 0.028f, 10.f) * (Sine(T, 121.f, Pitch, 80.f) + 0.24f * Sine(T, 246.f, Pitch, 145.f))
					+ 0.42f * Bell(T - 0.119f, 321.f, Pitch, 16.f);
			case ESfx::Boss:
				return Strike(T, 0.035f, 5.9f) * (0.72f * Sine(T, 63.f, Pitch, -18.f) + 0.59f * Sine(T, 133.f, Pitch, -47.f) + 0.46f * Noise.Low)
					+ 0.57f * Strike(T - 0.195f, 0.012f, 14.f) * (Sine(T, 176.f, Pitch, -91.f) + 0.34f * Noise.Band);
			case ESfx::Down:
				return Strike(T, 0.009f, 10.f) * (0.73f * Sine(T, 281.f, Pitch, -420.f) + 0.20f * Sine(T, 556.f, Pitch, -806.f))
					+ 0.42f * Bell(T - 0.145f, 163.f, Pitch, 19.f);
			case ESfx::Shop:
				return 0.63f * Bell(T, 587.33f, Pitch, 22.f) + 0.63f * Bell(T - 0.078f, 880.f, Pitch, 20.f);
			case ESfx::PerfectEvade:
				return Strike(T, 0.005f, 21.f) * (0.72f * Sine(T, 392.f, Pitch, 3400.f) + 0.36f * Noise.Air)
					+ 0.56f * Bell(T - 0.042f, 1046.50f, Pitch, 23.f)
					+ 0.43f * Bell(T - 0.112f, 1567.98f, Pitch, 19.f);
			case ESfx::SecondaryReady:
				return 0.58f * Bell(T, 783.99f, Pitch, 18.f) + 0.62f * Bell(T - 0.088f, 1174.66f, Pitch, 16.f);
			case ESfx::Win:
				return 0.61f * Bell(T, 392.f, Pitch) + 0.63f * Bell(T - 0.108f, 493.88f, Pitch)
					+ 0.61f * Bell(T - 0.211f, 587.33f, Pitch)
					+ 0.66f * Bell(T - 0.321f, 783.99f, Pitch, 8.f) + 0.32f * Bell(T - 0.321f, 987.77f, Pitch);
			case ESfx::Ability:
				return Strike(T, 0.011f, 18.f) * (0.75f * Sine(T, 195.f, Pitch, 920.f) + 0.30f * Sine(T, 393.f, Pitch, 1730.f))
					+ 0.65f * Bell(T - 0.103f, 587.33f, Pitch, 21.f)
					+ 0.33f * Strike(T - 0.119f, 0.004f, 38.f) * Noise.Band;
			case ESfx::AbilityImpact:
				return Strike(T, 0.004f, 13.f) * (0.83f * Sine(T, 116.f, Pitch, -260.f) + 0.47f * Sine(T, 239.f, Pitch, -520.f) + 0.72f * Noise.Low)
					+ Strike(T, 0.002f, 32.f) * (0.70f * Noise.Band + 0.48f * Noise.Air)
					+ 0.32f * Strike(T - 0.069f, 0.01f, 18.f) * Noise.Air;
			case ESfx::BossWarning:
				return 0.89f * AlarmPulse(T, 292.f, Pitch, 0.108f, Noise)
					+ AlarmPulse(T - 0.154f, 389.f, Pitch, 0.154f, Noise);
			case ESfx::Defeat:
				return 0.67f * Bell(T, 228.f, Pitch, 10.f) + 0.55f * Bell(T - 0.153f, 181.f, Pitch, 9.f)
					+ Strike(T - 0.321f, 0.024f, 7.f) * (0.55f * Sine(T, 127.f, Pitch, -38.f) + 0.30f * Noise.Low);
			case ESfx::Revive:
				return 0.61f * Bell(T, 329.63f, Pitch, 19.f) + 0.58f * Bell(T - 0.073f, 440.f, Pitch, 16.f)
					+ 0.64f * Bell(T - 0.145f, 659.25f, Pitch, 16.f);
			case ESfx::HitBlocked:
				return 0.88f * Bell(T, 816.f, Pitch, 38.f) + 0.38f * Bell(T - 0.022f, 1170.f, Pitch, 43.f)
					+ Strike(T, 0.0013f, 120.f) * (0.68f * Noise.Air + 0.38f * Noise.Band);
			case ESfx::HitCritical:
				return Strike(T, 0.0023f, 20.f) * (0.96f * Sine(T, 140.f, Pitch, -465.f) + 0.42f * Sine(T, 281.f, Pitch, -660.f) + 0.58f * Noise.Low)
					+ Strike(T, 0.0015f, 57.f) * (0.78f * Noise.Band + 0.75f * Noise.Air)
					+ 0.41f * Bell(T - 0.015f, 1327.f, Pitch, 42.f);
			case ESfx::WeaponPistol:
				// Fast dry report, small recoil body and a separate slide click.
				return Strike(T, 0.001f, 125.f) * (1.08f * Noise.Air + 0.53f * Noise.Band)
					+ Strike(T, 0.0015f, 73.f) * (0.79f * Sine(T, 214.f, Pitch, -1340.f) + 0.30f * Noise.Low)
					+ 0.31f * Bell(T - 0.031f, 1520.f, Pitch, 116.f);
			case ESfx::WeaponSmg:
				// Short, compact pulse with just enough mechanism to read at high cadence.
				return Strike(T, 0.001f, 143.f) * (0.68f * Noise.Band + 0.56f * Noise.Air)
					+ Strike(T, 0.0015f, 108.f) * (0.56f * Sine(T, 314.f, Pitch, -1920.f) + 0.33f * Noise.Low)
					+ Strike(T - 0.019f, 0.0015f, 140.f) * (0.35f * Noise.Band + 0.35f * Sine(T - 0.019f, 1660.f, Pitch));
			case ESfx::WeaponShotgun:
				// Layer the initial blast with an irregular pellet-like diffuse return.
				return Strike(T, 0.0015f, 62.f) * (0.77f * Noise.Band + 0.88f * Noise.Air)
					+ Strike(T, 0.003f, 32.f) * (0.96f * Sine(T, 117.f, Pitch, -480.f) + 0.71f * Noise.Low)
					+ 0.38f * Strike(T - 0.031f, 0.004f, 32.f) * Noise.Band
					+ 0.24f * Strike(T - 0.063f, 0.005f, 24.f) * (Noise.Band + 0.60f * Noise.Air)
					+ 0.15f * Strike(T - 0.089f, 0.004f, 21.f) * Sine(T - 0.089f, 298.f, Pitch, -460.f);
			case ESfx::WeaponChaingun:
			{
				// A low rotary pulse and short steady tail stack into a mechanical cadence.
				const float Rotor = 0.72f + 0.28f * Sine(T, 76.f, Pitch);
				return Strike(T, 0.0015f, 103.f) * (0.61f * Noise.Band + 0.56f * Noise.Air)
					+ Strike(T, 0.003f, 51.f) * Rotor * (0.90f * Sine(T, 119.f, Pitch, -240.f) + 0.40f * Noise.Low)
					+ 0.24f * Strike(T - 0.014f, 0.003f, 69.f) * Rotor * Sine(T, 743.f, Pitch);
			}
			case ESfx::WeaponSniper:
				// Bright pressure crack followed by opposing pitch and a thin trailing reflection.
				return Strike(T, 0.001f, 92.f) * (1.10f * Noise.Air + 0.44f * Noise.Band)
					+ Strike(T, 0.0018f, 56.f) * (0.77f * Sine(T, 303.f, Pitch, -1660.f) + 0.42f * Noise.Low)
					+ 0.29f * Strike(T - 0.039f, 0.005f, 22.f) * (Noise.Band + 0.53f * Noise.Air)
					+ 0.20f * Strike(T - 0.073f, 0.012f, 15.f) * Sine(T - 0.073f, 680.f, Pitch, -1740.f);
			case ESfx::WeaponRail:
			{
				// The discharge starts immediately. A narrow, rising coil tone trails it.
				const float Coil = T - 0.013f;
				return Strike(T, 0.0018f, 84.f) * (0.79f * Sine(T, 175.f, Pitch, -640.f) + 0.54f * Noise.Air)
					+ Strike(Coil, 0.019f, 21.f) * (0.93f * Sine(Coil, 512.f, Pitch, 10740.f)
						+ 0.29f * Sine(Coil, 1027.f, Pitch, 21200.f))
					+ 0.22f * Strike(T - 0.067f, 0.006f, 31.f) * Noise.Band;
			}
			case ESfx::WeaponWater:
			{
				// Overlapping pressure cues retain the rush between damage ticks.
				const float Envelope = FMath::SmoothStep(0.f, 0.045f, T)
					* (1.f - FMath::SmoothStep(0.25f, 0.36f, T));
				const float Turbulence = 0.82f + 0.11f * Sine(T, 13.f, Pitch, -9.f)
					+ 0.07f * Sine(T, 36.f, Pitch, 26.f);
				return Envelope * Turbulence * (0.95f * Noise.Band + 0.44f * Noise.Air + 0.42f * Noise.Low);
			}
			case ESfx::WeaponNunchaku:
				// Air on the downstroke and the dry click of the joint, even on a miss.
				return Strike(T, 0.024f, 20.f) * (0.80f * Noise.Air + 0.64f * Noise.Band)
					+ 0.33f * Strike(T, 0.022f, 28.f) * Sine(T, 387.f, Pitch, -1580.f)
					+ Strike(T - 0.057f, 0.0018f, 75.f) * (0.51f * Noise.Band + 0.47f * Sine(T - 0.057f, 619.f, Pitch));
			case ESfx::CrateBreak:
			{
				const float Shards = T - 0.013f;
				const float Bounce = T - 0.041f;
				return Strike(T, 0.003f, 39.f) * (1.02f * Sine(T, 149.f, Pitch, -480.f) + 0.65f * Noise.Low)
					+ Strike(Shards, 0.003f, 35.f) * (0.80f * Noise.Air + 0.42f * Noise.Band)
					+ 0.49f * Bell(Shards, 2510.f, Pitch, 44.f) + 0.58f * Bell(Bounce, 3250.f, Pitch, 52.f)
					+ 0.30f * Bell(T - 0.071f, 1920.f, Pitch, 58.f);
			}
			case ESfx::WeaponDart:
			{
				// The hand and flights move first. End the gesture with a dry, close tack.
				const float Tack = T - (0.026f + 0.13f * (Pitch - 1.f));
				const float Swish = Strike(T, 0.009f, 72.f) * (0.31f * Noise.Air + 0.22f * Noise.Band
					+ 0.08f * Sine(T, 2050.f, Pitch, -15000.f));
				return Swish + Strike(Tack, 0.0014f, 120.f) * (0.66f * Noise.Band + 0.25f * Noise.Air
					+ 0.69f * Sine(Tack, 1260.f, Pitch, -9700.f) + 0.26f * Sine(Tack, 2310.f, Pitch, -20400.f))
					+ 0.34f * Strike(Tack, 0.0017f, 102.f) * (Sine(Tack, 570.f, Pitch, -1500.f) + 0.20f * Noise.Low);
			}
			case ESfx::WeaponTesla:
			{
				// Unsteady arc gates shape a bright spark bed and three asymmetrical breakers.
				const float Flutter = 0.62f + 0.26f * Sine(T, 133.f, Pitch, -460.f)
					+ 0.12f * Sine(T, 47.f, Pitch, 140.f);
				return Strike(T, 0.003f, 28.f) * Flutter * (1.19f * Noise.Air + 0.61f * Noise.Band)
					+ 0.35f * Strike(T, 0.010f, 22.f) * Sine(T, 388.f, Pitch, -1370.f)
					+ 0.61f * Strike(T - 0.021f, 0.0014f, 121.f) * Noise.Air
					+ 0.53f * Strike(T - 0.042f, 0.0016f, 111.f) * (Noise.Band + 0.38f * Noise.Air)
					+ 0.41f * Strike(T - 0.096f, 0.0013f, 135.f) * Noise.Air;
			}
			case ESfx::WeaponNotes:
			{
				// A pitched pluck, then a fifth. The variation ratios pick a chord tone.
				const float Tail = T - 0.029f;
				return Strike(T, 0.0027f, 25.f) * (0.78f * Sine(T, 523.25f, Pitch) + 0.15f * Sine(T, 1569.75f, Pitch))
					+ Strike(Tail, 0.0039f, 23.f) * (0.75f * Sine(Tail, 783.99f, Pitch) + 0.23f * Sine(Tail, 1567.98f, Pitch))
					+ 0.18f * Strike(T, 0.002f, 92.f) * Noise.Band;
			}
			case ESfx::WeaponWrench:
				// Handle swish with a close pair of inharmonic, fast-decaying steel modes.
				return Strike(T, 0.011f, 35.f) * (0.68f * Noise.Band + 0.30f * Noise.Air)
					+ 0.71f * Bell(T - 0.021f, 725.f, Pitch, 57.f)
					+ 0.31f * Bell(T - 0.032f, 1327.f, Pitch, 93.f);
			case ESfx::WeaponSonic:
			{
				// Two quick pressure fronts with a restrained, low midrange resonance.
				const float Second = T - 0.054f;
				return Strike(T, 0.006f, 37.f) * (0.95f * Sine(T, 147.f, Pitch, -580.f) + 0.46f * Noise.Low)
					+ Strike(Second, 0.005f, 36.f) * (0.66f * Sine(Second, 219.f, Pitch, -800.f) + 0.47f * Noise.Band)
					+ 0.22f * Strike(T, 0.012f, 22.f) * Sine(T, 435.f, Pitch, -1230.f);
			}
			case ESfx::WeaponDirective:
			{
				// Overdriven small horn with fixed formants and a broken-up envelope.
				const float Chatter = 0.69f + 0.31f * Sine(T, 42.f, Pitch, -130.f);
				return Strike(T, 0.007f, 29.f) * Chatter * (0.72f * Sine(T, 636.f, Pitch, 1340.f)
					+ 0.45f * Sine(T, 1530.f, Pitch, -2430.f) + 0.44f * Noise.Band)
					+ 0.30f * Strike(T - 0.036f, 0.002f, 67.f) * Noise.Band;
			}
			case ESfx::WeaponHammer:
				// Heavy low-mid knock plus grit and a short handle resonance after the swing.
				return Strike(T, 0.012f, 33.f) * (0.69f * Noise.Band + 0.41f * Noise.Low)
					+ Strike(T - 0.024f, 0.005f, 23.f) * (1.11f * Sine(T - 0.024f, 103.f, Pitch, -212.f)
						+ 0.59f * Sine(T - 0.024f, 231.f, Pitch, -470.f) + 0.43f * Noise.Low)
					+ 0.24f * Strike(T - 0.072f, 0.003f, 32.f) * Sine(T - 0.072f, 492.f, Pitch);
			case ESfx::WeaponKnife:
			{
				const float Steel = T - 0.019f;
				return Strike(T, 0.009f, 33.f) * (0.78f * Noise.Air + 0.48f * Noise.Band)
					+ Strike(Steel, 0.002f, 83.f) * (0.48f * Noise.Band + 0.57f * Sine(Steel, 2250.f, Pitch, -21000.f))
					+ 0.25f * Bell(Steel, 1470.f, Pitch, 57.f);
			}
			case ESfx::WeaponChainsaw:
			{
				const float Motor = 0.60f + 0.40f * Sine(T, 93.f, Pitch, 350.f);
				const float Bite = Strike(T - 0.013f, 0.006f, 40.f);
				return Strike(T, 0.010f, 17.f) * Motor * (0.68f * Sine(T, 186.f, Pitch, 2650.f)
					+ 0.36f * Sine(T, 375.f, Pitch, 5250.f) + 0.41f * Noise.Low + 0.54f * Noise.Band)
					+ Bite * (0.53f * Noise.Band + 0.45f * Noise.Air)
					+ 0.23f * Strike(T - 0.048f, 0.004f, 48.f) * Noise.Band;
			}
			case ESfx::CoverRicochet:
			{
				// Hard contact followed by rapidly damped, inharmonic resonance and a stray grit tick.
				const float Grit = T - 0.023f;
				return Strike(T, 0.001f, 185.f) * (1.05f * Noise.Air + 0.63f * Noise.Band)
					+ Strike(T, 0.0015f, 73.f) * (0.78f * Sine(T, 1840.f, Pitch, -10300.f)
						+ 0.37f * Sine(T, 2875.f, Pitch, -13700.f))
					+ 0.30f * Strike(Grit, 0.0014f, 147.f) * (0.68f * Noise.Band + 0.38f * Sine(Grit, 960.f, Pitch));
			}
			case ESfx::CoverSplash:
			{
				// Close, broad water slap followed by three sparse droplets of decreasing weight.
				const float FirstDrop = T - 0.049f;
				const float SecondDrop = T - 0.088f;
				const float LastDrop = T - 0.132f;
				return Strike(T, 0.0017f, 56.f) * (1.12f * Noise.Band + 0.94f * Noise.Air + 0.30f * Noise.Low)
					+ 0.41f * Strike(T, 0.0037f, 63.f) * Sine(T, 242.f, Pitch, -2030.f)
					+ 0.29f * Strike(FirstDrop, 0.0025f, 116.f) * (Sine(FirstDrop, 679.f, Pitch, 3400.f) + 0.38f * Noise.Band)
					+ 0.17f * Strike(SecondDrop, 0.0021f, 135.f) * Sine(SecondDrop, 1130.f, Pitch, -4700.f)
					+ 0.12f * Strike(LastDrop, 0.0016f, 155.f) * (Sine(LastDrop, 869.f, Pitch, 2900.f) + 0.40f * Noise.Air);
			}
			case ESfx::FlowStageUp:
				// Rising two-note forge ping for the next Flow stage.
				return 0.62f * Bell(T, 659.25f, Pitch, 30.f)
					+ 0.56f * Bell(T - 0.045f, 880.f, Pitch, 28.f)
					+ 0.20f * Strike(T, 0.002f, 95.f) * Noise.Air;
			case ESfx::ZugabeReady:
				// Bright four-note arpeggio over a warm swell: the Zugabe is armed.
				return 0.62f * Bell(T, 523.25f, Pitch, 17.f) + 0.56f * Bell(T - 0.07f, 659.25f, Pitch, 16.f)
					+ 0.60f * Bell(T - 0.14f, 783.99f, Pitch, 15.f) + 0.72f * Bell(T - 0.22f, 1046.50f, Pitch, 12.f)
					+ Strike(T, 0.02f, 11.f) * (0.60f * Sine(T, 65.f, Pitch, -38.f) + 0.34f * Sine(T, 131.f, Pitch, -72.f))
					+ 0.25f * Strike(T - 0.22f, 0.003f, 70.f) * Noise.Air;
			case ESfx::ZugabeSpent:
				// Falling power sweep with a bright impact tick: the Zugabe is spent.
				return Strike(T, 0.008f, 12.f) * (0.82f * Sine(T, 196.f, Pitch, -1460.f) + 0.34f * Noise.Low)
					+ 0.48f * Bell(T - 0.05f, 1174.66f, Pitch, 28.f)
					+ 0.38f * Strike(T - 0.03f, 0.004f, 34.f) * Noise.Band;
			case ESfx::ContractChosen:
			{
				// Two-part wax seal stamp with a quiet confirmation ping.
				const float Stamp = T - 0.018f;
				return Strike(T, 0.004f, 62.f) * (0.76f * Noise.Low + 0.42f * Sine(T, 128.f, Pitch, -240.f))
					+ Strike(Stamp, 0.0025f, 74.f) * (0.66f * Noise.Band + 0.46f * Sine(Stamp, 412.f, Pitch, -820.f))
					+ 0.30f * Bell(T - 0.085f, 987.77f, Pitch, 38.f);
			}
			case ESfx::ContractFulfilled:
				// Rising major arpeggio: the wave contract paid out.
				return 0.62f * Bell(T, 587.33f, Pitch, 16.f) + 0.64f * Bell(T - 0.08f, 739.99f, Pitch, 15.f)
					+ 0.70f * Bell(T - 0.17f, 880.f, Pitch, 13.f) + 0.66f * Bell(T - 0.255f, 1174.66f, Pitch, 12.f)
					+ 0.24f * Strike(T - 0.255f, 0.002f, 120.f) * Noise.Air;
			case ESfx::ContractFailed:
				// Dark, low minor fall: the contract is lost.
				return 0.62f * Bell(T, 233.08f, Pitch, 22.f) + 0.54f * Bell(T - 0.11f, 185.f, Pitch, 20.f)
					+ 0.28f * Strike(T, 0.004f, 58.f) * (Noise.Low + 0.30f * Sine(T, 98.f, Pitch, -170.f));
			case ESfx::BountySpawn:
				// Two-claxon alert with a low boom under it.
				return 0.86f * AlarmPulse(T, 277.18f, Pitch, 0.17f, Noise)
					+ 0.74f * AlarmPulse(T - 0.20f, 293.66f, Pitch, 0.20f, Noise)
					+ Strike(T, 0.02f, 8.5f) * (0.48f * Sine(T, 73.42f, Pitch, -30.f) + 0.26f * Noise.Low);
			case ESfx::BountyKill:
				// Quick bright bounty chime with a small low thump.
				return 0.62f * Bell(T, 1318.51f, Pitch, 24.f) + 0.50f * Bell(T - 0.048f, 1760.f, Pitch, 26.f)
					+ 0.40f * Bell(T - 0.096f, 2093.f, Pitch, 30.f) + 0.34f * Strike(T, 0.002f, 90.f) * Noise.Air
					+ 0.24f * Strike(T - 0.15f, 0.006f, 24.f) * (0.50f * Noise.Low + 0.36f * Sine(T - 0.15f, 196.f, Pitch, -400.f));
			case ESfx::BountyMiss:
				// Dropping two-tone sigh: the bounty escaped.
				return 0.64f * Sine(T, 246.94f, Pitch, -180.f) * Strike(T - 0.02f, 0.02f, 12.f)
					+ 0.54f * Sine(T - 0.13f, 185.f, Pitch, -130.f) * Strike(T - 0.13f, 0.02f, 14.f)
					+ 0.18f * Strike(T, 0.01f, 44.f) * Noise.Low;
			case ESfx::ArenaKill:
				// Heavy arena slam with shard-like metallic ticks.
				return Strike(T, 0.0025f, 34.f) * (0.94f * Noise.Low + 0.58f * Noise.Band + 0.42f * Sine(T, 92.f, Pitch, -310.f))
					+ Strike(T - 0.032f, 0.002f, 70.f) * (0.52f * Noise.Air + 0.34f * Noise.Band)
					+ 0.48f * Bell(T - 0.11f, 1479.98f, Pitch, 32.f) + 0.38f * Bell(T - 0.16f, 1975.53f, Pitch, 34.f);
			case ESfx::BrescheBreak:
			{
				// Sharp crack: crystal snap over a short low thump.
				const float Crack = T - 0.012f;
				return Strike(T, 0.0012f, 82.f) * (0.96f * Noise.Air + 0.62f * Noise.Band)
					+ Strike(T, 0.002f, 38.f) * (0.86f * Sine(T, 154.f, Pitch, -960.f) + 0.50f * Noise.Low)
					+ 0.66f * Bell(Crack, 1870.f, Pitch, 34.f) + 0.50f * Bell(T - 0.034f, 2670.f, Pitch, 48.f)
					+ 0.30f * Strike(T - 0.058f, 0.002f, 96.f) * Noise.Band;
			}
			case ESfx::BrescheShatter:
				// Guard shatters into a bright cascade of falling shards.
				return Strike(T, 0.0018f, 48.f) * (1.02f * Noise.Air + 0.68f * Noise.Band + 0.44f * Noise.Low)
					+ Strike(T, 0.003f, 13.f) * (0.76f * Sine(T, 87.f, Pitch, -390.f) + 0.36f * Noise.Low)
					+ 0.62f * Bell(T - 0.022f, 2140.f, Pitch, 30.f) + 0.52f * Bell(T - 0.055f, 2875.f, Pitch, 38.f)
					+ 0.46f * Bell(T - 0.092f, 3580.f, Pitch, 46.f) + 0.38f * Bell(T - 0.14f, 4320.f, Pitch, 52.f)
					+ 0.34f * Strike(T - 0.06f, 0.002f, 88.f) * (Noise.Air + 0.5f * Noise.Band);
			case ESfx::DangerMeleeRunner:
				// Quick rising two-tone alarm with a short air tick.
				return 0.86f * AlarmPulse(T, 1180.f, Pitch, 0.070f, Noise)
					+ 0.92f * AlarmPulse(T - 0.082f, 1560.f, Pitch, 0.085f, Noise)
					+ 0.30f * Strike(T, 0.002f, 60.f) * Noise.Band;
			case ESfx::DangerMeleeWalker:
				// Heavier low two-tone alarm with a low thump underneath.
				return 0.84f * AlarmPulse(T, 720.f, Pitch, 0.085f, Noise)
					+ 0.90f * AlarmPulse(T - 0.100f, 960.f, Pitch, 0.105f, Noise)
					+ 0.34f * Strike(T, 0.003f, 26.f) * Noise.Low;
			case ESfx::DangerRangedBolt:
				// High sharp double pip for a single shot wind-up.
				return 0.88f * AlarmPulse(T, 1480.f, Pitch, 0.052f, Noise)
					+ 0.94f * AlarmPulse(T - 0.062f, 1860.f, Pitch, 0.060f, Noise)
					+ 0.28f * Strike(T, 0.0015f, 90.f) * Noise.Air;
			case ESfx::DangerRangedSpitter:
				// Mid two-pulse alarm with a soft wet band tick.
				return 0.82f * AlarmPulse(T, 900.f, Pitch, 0.070f, Noise)
					+ 0.88f * AlarmPulse(T - 0.086f, 1140.f, Pitch, 0.078f, Noise)
					+ 0.34f * Strike(T - 0.012f, 0.003f, 48.f) * (Noise.Band + 0.5f * Noise.Low);
			case ESfx::DangerRangedBurst:
				// Rising three-step alarm for the burst wind-up.
				return 0.86f * AlarmPulse(T, 860.f, Pitch, 0.080f, Noise)
					+ 0.92f * AlarmPulse(T - 0.090f, 1140.f, Pitch, 0.080f, Noise)
					+ 0.98f * AlarmPulse(T - 0.180f, 1480.f, Pitch, 0.092f, Noise)
					+ 0.26f * Strike(T, 0.002f, 70.f) * Noise.Band;
			case ESfx::DangerMortar:
				// Slow rising three-step alarm with a low incoming rumble.
				return 0.84f * AlarmPulse(T, 620.f, Pitch, 0.100f, Noise)
					+ 0.90f * AlarmPulse(T - 0.112f, 830.f, Pitch, 0.112f, Noise)
					+ 0.96f * AlarmPulse(T - 0.236f, 1240.f, Pitch, 0.110f, Noise)
					+ 0.30f * Strike(T, 0.006f, 24.f) * Noise.Low;
			case ESfx::DangerExploder:
				// Urgent fast high alarm: three steps plus a low body hit.
				return 0.90f * AlarmPulse(T, 1320.f, Pitch, 0.060f, Noise)
					+ 0.96f * AlarmPulse(T - 0.070f, 1660.f, Pitch, 0.060f, Noise)
					+ 1.02f * AlarmPulse(T - 0.146f, 1980.f, Pitch, 0.080f, Noise)
					+ 0.34f * Strike(T, 0.003f, 34.f) * Noise.Low;
			case ESfx::DangerBossRing:
				return 0.82f * AlarmPulse(T, 410.f, Pitch, 0.130f, Noise)
					+ 0.64f * Bell(T - 0.095f, 615.f, Pitch, 20.f)
					+ 0.34f * Strike(T - 0.190f, 0.004f, 26.f) * Noise.Low;
			case ESfx::DangerBossFan:
				return 0.64f * AlarmPulse(T, 535.f, Pitch, 0.080f, Noise)
					+ 0.72f * AlarmPulse(T - 0.072f, 455.f, Pitch, 0.080f, Noise)
					+ 0.80f * AlarmPulse(T - 0.144f, 385.f, Pitch, 0.090f, Noise)
					+ 0.26f * Strike(T, 0.003f, 50.f) * Noise.Air;
			case ESfx::DangerBossCross:
				return Strike(T, 0.014f, 10.f) * (0.62f * Sine(T, 360.f, Pitch, 2400.f) + 0.38f * Sine(T, 720.f, Pitch, 1500.f))
					+ Strike(T - 0.060f, 0.014f, 11.f) * (0.58f * Sine(T - 0.060f, 900.f, Pitch, -2600.f) + 0.32f * Noise.Air)
					+ 0.34f * Bell(T - 0.200f, 1320.f, Pitch, 36.f);
			case ESfx::DangerBossScatter:
				return 0.58f * AlarmPulse(T, 930.f, Pitch, 0.050f, Noise)
					+ 0.62f * AlarmPulse(T - 0.064f, 790.f, Pitch, 0.050f, Noise)
					+ 0.66f * AlarmPulse(T - 0.128f, 660.f, Pitch, 0.050f, Noise)
					+ 0.72f * AlarmPulse(T - 0.192f, 540.f, Pitch, 0.062f, Noise);
			case ESfx::DangerBossCharge:
				return Strike(T, 0.004f, 8.f) * (0.86f * Sine(T, 190.f, Pitch, 2600.f) + 0.42f * Sine(T, 380.f, Pitch, 3400.f))
					+ 0.46f * AlarmPulse(T - 0.200f, 690.f, Pitch, 0.080f, Noise)
					+ 0.28f * Strike(T - 0.004f, 0.002f, 65.f) * Noise.Band;
			case ESfx::DangerBossBulwark:
				return 0.62f * Bell(T, 196.f, Pitch, 11.f) + 0.52f * Bell(T - 0.030f, 293.66f, Pitch, 17.f)
					+ 0.42f * Strike(T, 0.006f, 22.f) * (0.72f * Noise.Low + 0.36f * Sine(T, 98.f, Pitch, -90.f))
					+ 0.28f * Bell(T - 0.130f, 880.f, Pitch, 26.f);
			case ESfx::DangerBossMend:
				return 0.62f * Bell(T, 523.25f, Pitch, 15.f) + 0.60f * Bell(T - 0.075f, 659.25f, Pitch, 14.f)
					+ 0.58f * Bell(T - 0.150f, 783.99f, Pitch, 13.f)
					+ 0.30f * Strike(T, 0.015f, 12.f) * Sine(T, 392.f, Pitch, 80.f);
			case ESfx::DangerBossBlink:
				return Strike(T, 0.002f, 18.f) * (0.86f * Sine(T, 1480.f, Pitch, -5200.f) + 0.34f * Noise.Air)
					+ 0.48f * Strike(T - 0.072f, 0.003f, 24.f) * Sine(T - 0.072f, 720.f, Pitch, 1800.f)
					+ 0.36f * Bell(T - 0.110f, 1760.f, Pitch, 42.f);
			case ESfx::DangerBossRally:
				return 0.72f * AlarmPulse(T, 294.f, Pitch, 0.075f, Noise)
					+ 0.78f * AlarmPulse(T - 0.082f, 392.f, Pitch, 0.075f, Noise)
					+ 0.86f * AlarmPulse(T - 0.164f, 494.f, Pitch, 0.095f, Noise)
					+ 0.24f * Strike(T, 0.004f, 50.f) * Noise.Band;
			case ESfx::BossSigKurhaus:
				// Heavy stone-colossus step: two deep body hits with a low brass tail.
				return Strike(T, 0.005f, 15.f) * (1.02f * Sine(T, 92.f, Pitch, -260.f)
						+ 0.58f * Sine(T, 184.f, Pitch, -420.f) + 0.50f * Sine(T, 276.f, Pitch, -90.f))
					+ 0.72f * Strike(T - 0.185f, 0.004f, 19.f) * (0.94f * Sine(T - 0.185f, 78.f, Pitch, -310.f)
						+ 0.42f * Noise.Low)
					+ 0.30f * Strike(T, 0.002f, 42.f) * Noise.Band
					+ 0.24f * Bell(T - 0.060f, 233.f, Pitch, 17.f);
			case ESfx::BossSigNerobahn:
				// Wriggling coil: falling reed sweep with an amplitude wobble and hiss.
			{
				const float Wobble = 0.62f + 0.38f * Sine(T, 13.f, Pitch, 0.f);
				return Strike(T, 0.018f, 9.f) * Wobble * (0.90f * Sine(T, 164.f, Pitch, 760.f)
						+ 0.48f * Sine(T, 246.f, Pitch, 1040.f) + 0.32f * Noise.Band)
					+ 0.26f * Strike(T - 0.050f, 0.010f, 24.f) * Noise.Air
					+ 0.22f * Bell(T - 0.120f, 392.f, Pitch, 22.f);
			}
			case ESfx::BossSigKochbrunnen:
				// Boiling kettle: low rumble with four rising bubble plops.
				return 0.34f * Strike(T, 0.030f, 11.f) * (0.72f * Noise.Low + 0.30f * Sine(T, 84.f, Pitch, -60.f))
					+ 0.56f * Bell(T, 196.f, Pitch, 22.f) + 0.52f * Bell(T - 0.095f, 262.f, Pitch, 24.f)
					+ 0.50f * Bell(T - 0.190f, 330.f, Pitch, 27.f) + 0.46f * Bell(T - 0.285f, 415.f, Pitch, 30.f)
					+ 0.20f * Strike(T - 0.050f, 0.012f, 34.f) * Noise.Band;
			case ESfx::BossSigRogueki:
				// Glitch arpeggio: four clipped digital chirps and a bit-crushed tail.
				return 0.62f * AlarmPulse(T, 1320.f, Pitch, 0.042f, Noise)
					+ 0.64f * AlarmPulse(T - 0.055f, 1760.f, Pitch, 0.038f, Noise)
					+ 0.58f * AlarmPulse(T - 0.110f, 990.f, Pitch, 0.045f, Noise)
					+ 0.66f * AlarmPulse(T - 0.170f, 2217.f, Pitch, 0.060f, Noise)
					+ 0.30f * Strike(T - 0.045f, 0.006f, 26.f) * Sine(T - 0.045f, 3100.f, Pitch, -9200.f);
			case ESfx::BossSigBergbahn:
				// Rail clank: metallic strike, wheel clack and a bright rail ring.
				return 0.72f * Bell(T, 523.25f, Pitch, 19.f) + 0.48f * Bell(T, 1046.5f, Pitch, 30.f)
					+ 0.46f * Strike(T, 0.002f, 46.f) * (0.66f * Noise.Air + 0.34f * Noise.Band)
					+ 0.68f * Bell(T - 0.135f, 659.25f, Pitch, 22.f)
					+ 0.44f * Bell(T - 0.135f, 1318.5f, Pitch, 34.f)
					+ 0.26f * Strike(T - 0.020f, 0.006f, 18.f) * Sine(T - 0.020f, 164.f, Pitch, -240.f);
			case ESfx::BossSigSirenkollektiv:
				// Choir bloom: open fifth with a slow swell and a harmonic halo.
				return Strike(T, 0.070f, 7.f) * (0.74f * Sine(T, 349.23f, Pitch, 14.f)
						+ 0.68f * Sine(T, 523.25f, Pitch, 22.f)
						+ 0.46f * Sine(T, 698.46f, Pitch, 30.f))
					+ 0.36f * Bell(T - 0.150f, 1046.5f, Pitch, 16.f)
					+ 0.20f * Strike(T, 0.090f, 10.f) * Noise.Air;
			case ESfx::BossSigThermalquelle:
				// Steam burst: fast hiss, low earth rumble and two mineral pings.
				return Strike(T, 0.006f, 38.f) * (0.84f * Noise.Air + 0.42f * Noise.Band)
					+ 0.56f * Strike(T - 0.020f, 0.018f, 10.f) * (0.80f * Noise.Low + 0.30f * Sine(T - 0.020f, 118.f, Pitch, 180.f))
					+ 0.40f * Bell(T - 0.080f, 1568.f, Pitch, 44.f)
					+ 0.30f * Bell(T - 0.190f, 2093.f, Pitch, 52.f);
			case ESfx::BossSigMarktturm:
				// Tower bell: low strike with a long minor-third bell chord.
				return 0.84f * Bell(T, 146.83f, Pitch, 8.f) + 0.56f * Bell(T, 293.66f, Pitch, 11.f)
					+ 0.44f * Bell(T, 349.23f, Pitch, 13.f) + 0.32f * Bell(T - 0.060f, 587.33f, Pitch, 18.f)
					+ 0.34f * Strike(T, 0.004f, 26.f) * (0.64f * Noise.Low + 0.30f * Noise.Band);
			case ESfx::WeaponTierUp:
				// Rising three-note bell ladder with a bright finish.
				return 0.58f * Bell(T, 523.25f, Pitch, 15.f)
					+ 0.56f * Bell(T - 0.070f, 659.25f, Pitch, 16.f)
					+ 0.60f * Bell(T - 0.140f, 783.99f, Pitch, 17.f)
					+ 0.34f * Bell(T - 0.205f, 1046.5f, Pitch, 20.f)
					+ 0.20f * Strike(T, 0.004f, 32.f) * Noise.Air;
			case ESfx::FusionComplete:
				// Deep seal strike, warm chord bloom and a bright two-step sparkle.
				return 0.66f * Strike(T, 0.006f, 14.f) * (0.72f * Noise.Low + 0.58f * Sine(T, 98.f, Pitch, 140.f))
					+ 0.52f * Bell(T, 293.66f, Pitch, 10.f) + 0.58f * Bell(T, 440.f, Pitch, 11.f)
					+ 0.52f * Bell(T - 0.055f, 587.33f, Pitch, 13.f)
					+ 0.36f * Bell(T - 0.130f, 880.f, Pitch, 18.f)
					+ 0.26f * Strike(T - 0.020f, 0.012f, 18.f) * Noise.Air;
			case ESfx::CoopSignalDown:
				// Two falling low pulses: attention without a long alarm.
				return 0.78f * AlarmPulse(T, 262.f, Pitch, 0.105f, Noise)
					+ 0.86f * AlarmPulse(T - 0.135f, 196.f, Pitch, 0.130f, Noise)
					+ 0.28f * Strike(T, 0.004f, 34.f) * Noise.Low;
			case ESfx::CoopSignalRevive:
				// Warm rising three-note figure.
				return 0.60f * Bell(T, 392.f, Pitch, 15.f) + 0.62f * Bell(T - 0.075f, 493.88f, Pitch, 16.f)
					+ 0.68f * Bell(T - 0.150f, 587.33f, Pitch, 14.f)
					+ 0.22f * Strike(T - 0.150f, 0.010f, 22.f) * Sine(T - 0.150f, 196.f, Pitch, 120.f);
			case ESfx::CoopSignalReady:
				// Bright double ping, like a ready button.
				return 0.64f * Bell(T, 880.f, Pitch, 22.f) + 0.62f * Bell(T - 0.090f, 1174.66f, Pitch, 20.f)
					+ 0.20f * Strike(T, 0.003f, 40.f) * Noise.Air;
			case ESfx::CoopSignalSlap:
				// Dry hand clap plus a short wood knock.
				return Strike(T, 0.0012f, 58.f) * (0.86f * Noise.Band + 0.30f * Noise.Air + 0.38f * Noise.Low)
					+ Strike(T - 0.020f, 0.0020f, 44.f) * (0.72f * Sine(T - 0.020f, 232.f, Pitch, -460.f) + 0.36f * Noise.Band)
					+ 0.42f * Bell(T - 0.052f, 720.f, Pitch, 64.f);
			case ESfx::CoopSignalAbility:
				// Rising energy sweep with a two-note crest.
				return Strike(T, 0.010f, 15.f) * (0.62f * Sine(T, 310.f, Pitch, 1250.f) + 0.28f * Noise.Band)
					+ 0.55f * Bell(T - 0.110f, 659.25f, Pitch, 20.f) + 0.50f * Bell(T - 0.170f, 830.61f, Pitch, 22.f);
			case ESfx::CoopSignalZugabeReady:
				// Full four-note fanfare with a sparkle top.
				return 0.62f * Bell(T, 440.f, Pitch, 16.f) + 0.62f * Bell(T - 0.070f, 554.37f, Pitch, 17.f)
					+ 0.64f * Bell(T - 0.140f, 659.25f, Pitch, 17.f) + 0.68f * Bell(T - 0.210f, 880.f, Pitch, 15.f)
					+ 0.24f * Bell(T - 0.280f, 1318.5f, Pitch, 26.f)
					+ 0.20f * Strike(T, 0.004f, 26.f) * Noise.Air;
			case ESfx::CoopSignalZugabe:
				// Deep ignition burst and a fast rising flare.
				return 0.70f * Strike(T, 0.004f, 21.f) * (0.70f * Noise.Low + 0.56f * Sine(T, 110.f, Pitch, 90.f))
					+ 0.64f * Strike(T - 0.020f, 0.006f, 11.f) * Sine(T - 0.020f, 300.f, Pitch, 2100.f)
					+ 0.44f * Bell(T - 0.150f, 987.77f, Pitch, 22.f);
			case ESfx::CoopSignalEvade:
				// Airy swish with a light two-step ping.
				return Strike(T, 0.004f, 26.f) * (0.72f * Noise.Air + 0.34f * Noise.Band)
					+ 0.48f * Strike(T - 0.050f, 0.003f, 50.f) * Sine(T - 0.050f, 1480.f, Pitch, -2400.f)
					+ 0.34f * Bell(T - 0.095f, 1760.f, Pitch, 42.f);
			case ESfx::ArenaMoodKurpark:
				// Soft water plink over a light breeze swell.
				return 0.46f * Bell(T, 587.33f, Pitch, 12.f) + 0.40f * Bell(T - 0.10f, 880.f, Pitch, 15.f)
					+ 0.26f * Strike(T, 0.07f, 5.f) * Noise.Air
					+ 0.24f * Strike(T, 0.004f, 30.f) * Sine(T, 720.f, Pitch, 900.f);
			case ESfx::ArenaMoodInnenstadt:
				// Distant facade chime with a warm street hum.
				return 0.50f * Bell(T, 392.f, Pitch, 6.f) + 0.36f * Bell(T - 0.12f, 523.25f, Pitch, 7.f)
					+ 0.22f * Strike(T - 0.05f, 0.09f, 4.f) * Noise.Low;
			case ESfx::ArenaMoodSchlachthof:
				// Low metal clang and a short steam hiss.
				return Strike(T, 0.003f, 9.f) * (0.62f * Sine(T, 146.83f, Pitch, -38.f) + 0.38f * Noise.Low)
					+ 0.34f * Bell(T, 233.f, Pitch, 8.f) + 0.30f * Strike(T - 0.08f, 0.05f, 6.f) * Noise.Air;
			case ESfx::ArenaMoodLabor:
				// Electrical hum with a bright relay ping.
				return Strike(T, 0.010f, 8.f) * (0.36f * Sine(T, 110.f, Pitch) + 0.22f * Sine(T, 220.f, Pitch))
					+ 0.38f * Bell(T - 0.06f, 1318.5f, Pitch, 24.f)
					+ 0.22f * Strike(T, 0.002f, 40.f) * Noise.Band;
			case ESfx::ArenaMoodRheinufer:
				// Broad wave wash and a distant gull-like glide.
				return 0.52f * Strike(T, 0.09f, 3.4f) * (Noise.Low + 0.60f * Noise.Air)
					+ 0.34f * Bell(T - 0.16f, 783.99f, Pitch, 8.f);
			case ESfx::ArenaMoodWarmerdamm:
				// Warm three-note promenade chime.
				return 0.48f * Bell(T, 330.f, Pitch, 7.f) + 0.40f * Bell(T - 0.11f, 415.3f, Pitch, 8.f)
					+ 0.36f * Bell(T - 0.22f, 523.25f, Pitch, 9.f)
					+ 0.18f * Strike(T, 0.05f, 4.f) * Noise.Low;
			case ESfx::ArenaMoodNeroberg:
				// High airy bell pair with a light summit breeze.
				return 0.46f * Bell(T, 659.25f, Pitch, 9.f) + 0.42f * Bell(T - 0.13f, 987.77f, Pitch, 11.f)
					+ 0.28f * Strike(T, 0.07f, 5.f) * Noise.Air;
			default:
				return 0.f;
			}
		}
	}

	void Generate(ESfx Sfx, int32 Variation, TArray<int16>& OutPcm)
	{
		if (IsBossDefeatCue(Sfx))
		{
			WS2BossDefeatAudio::Build(OutPcm, SampleRate, Sfx == ESfx::BossDownMetal);
			return;
		}

		const FClipLevel Clip = ClipLevel(Sfx);
		if (Clip.Seconds <= 0.f)
		{
			OutPcm.Reset();
			return;
		}
		constexpr float PitchRatios[VariationCount] = { 1.f, 0.956f, 1.047f };
		constexpr float NoteRatios[VariationCount] = { 1.f, 1.25f, 1.5f };
		constexpr float DartPeakRatios[VariationCount] = { 1.f, 0.91f, 1.06f };
		const int32 Take = FMath::Clamp(Variation, 0, VariationCount - 1);
		const float Pitch = Sfx == ESfx::WeaponNotes ? NoteRatios[Take] : PitchRatios[Take];
		const int32 Samples = FMath::RoundToInt(Clip.Seconds * SampleRate);
		uint32 NoiseState = 0x9E3779B9u ^ ((static_cast<uint32>(Sfx) + 1u) * 0x85EBCA6Bu)
			^ (static_cast<uint32>(Take) * 0xC2B2AE35u);
		float Low = 0.f;
		float Mid = 0.f;
		float Peak = 0.f;
		TArray<float> Signal;
		Signal.SetNumUninitialized(Samples);
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			const float Time = static_cast<float>(Index) / SampleRate;
			NoiseState = 1664525u * NoiseState + 1013904223u;
			const float White = static_cast<float>(NoiseState >> 8u) * (2.f / 16777215.f) - 1.f;
			Low += (White - Low) * 0.075f;
			Mid += (White - Mid) * 0.38f;
			const FNoise Noise{ Low * 1.7f, (Mid - Low) * 1.5f, White - Mid };
			const float Tail = FMath::Min(1.f, static_cast<float>(Samples - 1 - Index) / (SampleRate * 0.012f));
			Signal[Index] = RenderSample(Sfx, Time, Pitch, Noise) * Tail;
			Peak = FMath::Max(Peak, FMath::Abs(Signal[Index]));
		}

		const float TargetPeak = Sfx == ESfx::WeaponDart ? Clip.Peak * DartPeakRatios[Take] : Clip.Peak;
		const float Scale = Peak > 0.f ? TargetPeak * 32767.f / Peak : 0.f;
		OutPcm.SetNumUninitialized(Samples);
		for (int32 Index = 0; Index < Samples; ++Index)
		{
			OutPcm[Index] = static_cast<int16>(FMath::RoundToInt(Signal[Index] * Scale));
		}
	}
}
