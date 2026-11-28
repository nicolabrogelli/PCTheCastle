// =============================================================================
//  THE CASTLE - port PC
//  Emulazione del PSG AY-3-8910 dell'MSX (toni, rumore, mixer, volumi).
//  Il player del gioco (CastleAudio.cpp, ex segmento 8) scrive i registri una
//  volta per VBlank; questo modulo genera i campioni per Unreal.
//  L'inviluppo hardware non e' emulato: il player del gioco non lo usa.
// =============================================================================
#include "CastleHardware.h"

#include <cstring>
#include <mutex>

namespace Castle
{
	namespace
	{
		constexpr double PSG_CLOCK = 1789772.5; // Hz

		// Livelli d'uscita logaritmici dell'AY-3-8910 (normalizzati)
		const float g_VolumeTable[16] = {
			0.0f, 0.00999f, 0.01445f, 0.02105f, 0.03070f, 0.04555f, 0.06450f, 0.10736f,
			0.12659f, 0.20499f, 0.29221f, 0.37284f, 0.49253f, 0.63532f, 0.80558f, 1.0f
		};

		std::mutex s_RegMutex;
		u8 s_Regs[16];

		// Stato dei generatori (solo thread audio)
		u32  s_ToneCount[3];
		u8   s_ToneOut[3];
		u32  s_NoiseCount;
		u32  s_NoiseLfsr = 1;
		u8   s_NoiseOut;
		double s_StepAcc;
		float  s_HpIn, s_HpOut; // Filtro passa-alto (toglie la componente continua)
	}

	void PSG_Write(u8 reg, u8 value)
	{
		if (reg < 16)
		{
			std::lock_guard<std::mutex> lock(s_RegMutex);
			s_Regs[reg] = value;
		}
	}

	void PSG_Reset()
	{
		std::lock_guard<std::mutex> lock(s_RegMutex);
		std::memset(s_Regs, 0, sizeof(s_Regs));
		s_Regs[7] = 0xBF; // tutto spento
	}

	void PSG_Render(int16_t* out, int numSamples, int sampleRate)
	{
		u8 regs[16];
		{
			std::lock_guard<std::mutex> lock(s_RegMutex);
			std::memcpy(regs, s_Regs, sizeof(regs));
		}

		u32 tonePeriod[3];
		float level[3];
		for (int ch = 0; ch < 3; ch++)
		{
			u32 p = regs[ch * 2] | ((regs[ch * 2 + 1] & 0x0F) << 8);
			tonePeriod[ch] = p ? p : 1;
			level[ch] = g_VolumeTable[regs[8 + ch] & 0x0F];
		}
		u32 noisePeriod = regs[6] & 0x1F;
		if (!noisePeriod)
			noisePeriod = 1;
		const u8 mixer = regs[7];

		// Si avanza a passi di clock/8: un'onda quadra cambia stato ogni "periodo" passi
		const double stepsPerSample = (PSG_CLOCK / 8.0) / (double)sampleRate;

		for (int i = 0; i < numSamples; i++)
		{
			s_StepAcc += stepsPerSample;
			int steps = (int)s_StepAcc;
			s_StepAcc -= steps;

			float acc = 0.0f;
			for (int s = 0; s < steps; s++)
			{
				for (int ch = 0; ch < 3; ch++)
				{
					if (++s_ToneCount[ch] >= tonePeriod[ch])
					{
						s_ToneCount[ch] = 0;
						s_ToneOut[ch] ^= 1;
					}
				}
				// Il rumore si aggiorna a clock/16/periodo
				if (++s_NoiseCount >= noisePeriod * 2)
				{
					s_NoiseCount = 0;
					u32 bit = (s_NoiseLfsr ^ (s_NoiseLfsr >> 3)) & 1;
					s_NoiseLfsr = (s_NoiseLfsr >> 1) | (bit << 16);
					s_NoiseOut = (u8)(s_NoiseLfsr & 1);
				}

				float mix = 0.0f;
				for (int ch = 0; ch < 3; ch++)
				{
					bool toneOff  = (mixer >> ch) & 1;
					bool noiseOff = (mixer >> (ch + 3)) & 1;
					bool on = (s_ToneOut[ch] || toneOff) && (s_NoiseOut || noiseOff);
					if (on)
						mix += level[ch];
				}
				acc += mix;
			}
			float sample = steps ? acc / (float)steps : 0.0f;
			sample *= (1.0f / 3.0f);

			// Passa-alto ~20 Hz
			float hp = sample - s_HpIn + 0.997f * s_HpOut;
			s_HpIn = sample;
			s_HpOut = hp;

			float v = hp * 0.9f * 32767.0f;
			if (v > 32767.0f) v = 32767.0f;
			if (v < -32768.0f) v = -32768.0f;
			out[i] = (int16_t)v;
		}
	}
}
