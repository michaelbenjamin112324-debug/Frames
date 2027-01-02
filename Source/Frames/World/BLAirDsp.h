#pragma once

#include <cmath>
#include <cstdint>

/**
 * Wind in the ears and a heart under strain, worked out sample by sample instead of played from a file.
 * No Unreal in here, so Tests/air_test.cpp can listen to it. Give it Speed (0 to 1) and Strain (0 to 1), take stereo samples.
 */
struct FBLAirDsp
{
	float Speed = 0.f, Strain = 0.f; // targets, may be set from another thread: a torn read cannot happen to one float

	void Start(float InRate) { *this = FBLAirDsp(); Rate = InRate; }

	void Fill(float* Out, int32_t Samples)
	{
		constexpr float Tau = 6.2831853f;
		for (int32_t Index = 0; Index + 1 < Samples; Index += 2)
		{
			Now += (Speed - Now) * (Speed > Now ? 6.f : 3.f) / Rate; // follows in a sixth of a second, dies down in a third
			Beat += (Strain - Beat) * 2.f / Rate;
			Clock += 1.f / Rate; if (Clock > 1000.f) { Clock -= 1000.f; }
			const float Gust = 0.80f + 0.12f * std::sin(Tau * 0.31f * Clock) + 0.08f * std::sin(Tau * 1.13f * Clock);
			const float Loud = Now * Now * Gust;
			for (int32_t Side = 0; Side < 2; ++Side)
			{
				const float Noise = White(Side);
				// Two state variable filters: a broad rush that climbs with speed, and a thin whistle at the top end
				const float Rush = Band(Side, 0, Noise, 170.f + 900.f * Now, 0.9f), Whistle = Band(Side, 1, Noise, 1500.f + 1900.f * Now + 130.f * std::sin(Tau * (0.7f + 0.2f * Side) * Clock), 0.16f);
				Out[Index + Side] = 0.42f * Loud * Rush + 0.10f * Loud * Now * Now * Whistle;
			}
			if (Beat > 0.01f)
			{
				Pulse += (1.05f + 0.75f * Beat) / Rate; if (Pulse >= 1.f) { Pulse -= 1.f; }
				const float Thump = Knock(Pulse, 0.f) + 0.7f * Knock(Pulse, 0.27f);
				Out[Index] += 0.55f * Beat * Thump; Out[Index + 1] += 0.55f * Beat * Thump;
			}
			for (int32_t Side = 0; Side < 2; ++Side) { Out[Index + Side] = std::tanh(Out[Index + Side]); }
		}
	}

private:
	float Rate = 48000.f, Now = 0.f, Beat = 0.f, Clock = 0.f, Pulse = 0.f;
	float Low[2][2] = {}, Mid[2][2] = {};
	uint32_t Seed[2] = { 22222u, 33333u };

	float White(int32_t Side) { uint32_t& S = Seed[Side]; S ^= S << 13; S ^= S >> 17; S ^= S << 5; return static_cast<float>(S) / 2147483648.f - 1.f; }
	float Band(int32_t Side, int32_t Which, float In, float Hertz, float Damp)
	{
		const float F = 2.f * std::sin(3.1415927f * std::fmin(Hertz, Rate * 0.16f) / Rate);
		Low[Side][Which] += F * Mid[Side][Which];
		Mid[Side][Which] += F * (In - Low[Side][Which] - Damp * Mid[Side][Which]);
		return Mid[Side][Which] * Damp;
	}
	static float Knock(float At, float From)
	{
		const float T = At - From;
		return T < 0.f || T > 0.25f ? 0.f : std::sin(6.2831853f * (46.f * T + 1.1f * (1.f - std::exp(-T * 30.f)))) * std::exp(-T * 22.f) * std::fmin(1.f, T * 220.f);
	}
};
