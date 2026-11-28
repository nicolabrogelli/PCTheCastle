// =============================================================================
//  THE CASTLE - port PC
//  Ex segmento 8 (the-castel_s8_b1.c): player PSG del gioco (musica a 3 canali
//  + effetti sul canale C). Legge gli stessi dati generati da tools/psg_audio.py
//  (data/psg/psg_data.h) e scrive i registri del PSG emulato.
// =============================================================================
#include "CastleGame.h"

namespace Castle
{
	static const u8 AUDIO_START_GAME = 0;
	static const u8 AUDIO_LAST_LEVEL = 25;
	static const u8 AUDIO_GAME_OVER = 26;
	static const u8 AUDIO_GAME_WINNER = 27;

	static const u8 AUDIO_NO_DRUM = 0xFF;
	static const u8 AUDIO_SFX_CHANNEL = 2; // Gli effetti usano il canale C

	// Comandi nei dati dei canali
	static const u8 CMD_INSTRUMENT = 0xE0;
	static const u8 CMD_DRUM = 0xF0;
	static const u8 CMD_LOOP_POINT = 0xFD;
	static const u8 CMD_LOOP = 0xFE;
	static const u8 CMD_END = 0xFF;

	// Tipi usati dai dati generati
	struct AudioInst
	{
		const u8* Env;  // Inviluppo del volume, 0xFF = tieni l'ultimo valore
		u8 VibDelay;    // Frame prima del vibrato
		u8 VibShift;    // Ampiezza del vibrato = periodo >> VibShift (0 = niente)
	};

	struct AudioDrum
	{
		const u8* Env;  // Inviluppo del volume
		u8 Noise;       // Periodo del rumore (0 = niente rumore)
		u16 Tone;       // Periodo del tono iniziale (0 = niente tono)
		i16 Sweep;      // Variazione del periodo per frame
	};

	struct AudioChannel
	{
		const u8* Pos;
		const u8* Loop;
		u8 Wait;
		u8 Inst;
		u8 Note;
		u8 Drum;
		u8 Time;
		bool Ended;
	};

#include "psg/psg_data.h"

	static AudioChannel g_AudioChan[3];
	static u8 g_AudioSong = 0xFF;
	static bool g_AudioMusicOn = FALSE;
	bool g_AudioIngameMusic = TRUE; // AUDIO_INGAME_MUSIC

	static const u8* g_AudioSfx = nullptr;
	static u8 g_AudioSfxPrio = 0;

	static u16 g_AudioPeriod[3];
	static u8 g_AudioVol[3];
	static u8 g_AudioMixer;
	static u8 g_AudioNoise;

	static u8 envAt(const u8* env, u8 t)
	{
		u8 i = 0;
		while (i < t && env[i + 1] != 0xFF)
			i++;
		return env[i];
	}

	static void channelStep(AudioChannel* c)
	{
		for (;;)
		{
			u8 b = *c->Pos++;
			if (b == CMD_END)
			{
				c->Pos--;
				c->Ended = TRUE;
				c->Note = 0;
				c->Drum = AUDIO_NO_DRUM;
				return;
			}
			if (b == CMD_LOOP)
			{
				c->Pos = c->Loop;
				continue;
			}
			if (b == CMD_LOOP_POINT)
			{
				c->Loop = c->Pos;
				continue;
			}
			if ((b & 0xF0) == CMD_INSTRUMENT)
			{
				c->Inst = b & 0x0F;
				continue;
			}
			if ((b & 0xF0) == CMD_DRUM)
			{
				c->Drum = b & 0x0F;
				c->Note = 0;
			}
			else
			{
				c->Drum = AUDIO_NO_DRUM;
				c->Note = b;
			}
			c->Wait = *c->Pos++;
			c->Time = 0;
			return;
		}
	}

	static void channelUpdate(u8 ch)
	{
		AudioChannel* c = &g_AudioChan[ch];
		u8 toneBit = (u8)(1 << ch);
		u8 noiseBit = (u8)(8 << ch);

		if (!c->Ended && c->Wait == 0)
			channelStep(c);

		g_AudioVol[ch] = 0;

		if (c->Drum != AUDIO_NO_DRUM)
		{
			const AudioDrum* d = &g_PsgDrum[c->Drum];
			g_AudioVol[ch] = envAt(d->Env, c->Time);
			if (d->Tone)
			{
				g_AudioPeriod[ch] = (u16)(d->Tone + (i16)c->Time * d->Sweep);
				g_AudioMixer &= (u8)~toneBit;
			}
			if (d->Noise)
			{
				g_AudioNoise = d->Noise;
				g_AudioMixer &= (u8)~noiseBit;
			}
		}
		else if (c->Note)
		{
			const AudioInst* in = &g_PsgInst[c->Inst];
			u16 p = g_PsgNotes[c->Note];
			if (in->VibShift && c->Time >= in->VibDelay)
			{
				u16 d = (u16)(p >> in->VibShift);
				u8 phase = (c->Time >> 1) & 3;
				if (phase == 1)
					p = (u16)(p + d);
				else if (phase == 3)
					p = (u16)(p - d);
			}
			g_AudioPeriod[ch] = p;
			g_AudioVol[ch] = envAt(in->Env, c->Time);
			g_AudioMixer &= (u8)~toneBit;
		}

		if (c->Time < 0xFF)
			c->Time++;
		if (c->Wait)
			c->Wait--;
	}

	static void psgWrite(u8 reg, u8 value)
	{
		PSG_Write(reg, value);
	}

	void Audio_Init()
	{
		g_AudioSong = 0xFF;
		g_AudioMusicOn = FALSE;
		g_AudioIngameMusic = TRUE;
		g_AudioSfx = nullptr;
		g_AudioSfxPrio = 0;
		for (u8 i = 0; i < 3; i++)
		{
			g_AudioChan[i].Ended = TRUE;
			g_AudioChan[i].Note = 0;
			g_AudioChan[i].Drum = AUDIO_NO_DRUM;
			psgWrite((u8)(8 + i), 0);
		}
	}

	void Audio_PlaySong(u8 id)
	{
		for (u8 i = 0; i < 3; i++)
		{
			AudioChannel* c = &g_AudioChan[i];
			c->Pos = c->Loop = g_PsgSongs[id][i];
			c->Wait = 0;
			c->Inst = 0;
			c->Note = 0;
			c->Drum = AUDIO_NO_DRUM;
			c->Time = 0;
			c->Ended = FALSE;
		}
		g_AudioSong = id;
		g_AudioMusicOn = TRUE;
	}

	void Audio_PauseMusic()  { g_AudioMusicOn = FALSE; }
	void Audio_ResumeMusic() { g_AudioMusicOn = TRUE; }

	void Audio_PlaySFX(u8 id)
	{
		u8 prio = g_PsgSfxPrio[id];
		if (g_AudioSfx && prio < g_AudioSfxPrio)
			return;
		g_AudioSfx = g_PsgSfx[id];
		g_AudioSfxPrio = prio;
	}

	void Audio_OnRoom(u8 levelIdx)
	{
		if (levelIdx > AUDIO_START_GAME && levelIdx <= AUDIO_LAST_LEVEL)
		{
			if (!g_AudioIngameMusic)
				Audio_PauseMusic();
			else if (g_AudioSong != MUS_INGAME)
				Audio_PlaySong(MUS_INGAME);  // Entrando nel primo livello
			else
				Audio_ResumeMusic();         // Cambio stanza o morte: continua senza ripartire
		}
		else if (levelIdx == AUDIO_GAME_OVER)
			Audio_PlaySong(MUS_GAMEOVER);
		else if (levelIdx == AUDIO_GAME_WINNER)
			Audio_PlaySong(MUS_WINNER);
		else
			Audio_ResumeMusic();
	}

	void Audio_Update()
	{
		g_AudioMixer = 0x3F; // tutto spento
		g_AudioNoise = 0;

		if (g_AudioMusicOn && g_AudioSong != 0xFF)
		{
			channelUpdate(0);
			channelUpdate(1);
			channelUpdate(2);
		}
		else
		{
			g_AudioVol[0] = g_AudioVol[1] = g_AudioVol[2] = 0;
		}

		// L'effetto sostituisce il canale C della musica
		if (g_AudioSfx)
		{
			u8 ctrl = g_AudioSfx[0];
			if (ctrl == 0xFF)
			{
				g_AudioSfx = nullptr;
			}
			else
			{
				g_AudioMixer |= 0x24;
				g_AudioVol[AUDIO_SFX_CHANNEL] = ctrl & 0x0F;
				if (ctrl & 0x10)
				{
					g_AudioPeriod[AUDIO_SFX_CHANNEL] = (u16)(g_AudioSfx[2] | ((u16)g_AudioSfx[3] << 8));
					g_AudioMixer &= (u8)~0x04;
				}
				if (ctrl & 0x20)
				{
					g_AudioNoise = g_AudioSfx[1];
					g_AudioMixer &= (u8)~0x20;
				}
				g_AudioSfx += 4;
			}
		}

		for (u8 i = 0; i < 3; i++)
		{
			psgWrite((u8)(i * 2), (u8)(g_AudioPeriod[i] & 0xFF));
			psgWrite((u8)(i * 2 + 1), (u8)((g_AudioPeriod[i] >> 8) & 0x0F));
		}
		psgWrite(6, g_AudioNoise & 0x1F);
		psgWrite(7, (u8)(g_AudioMixer | 0x80));
		psgWrite(8, g_AudioVol[0]);
		psgWrite(9, g_AudioVol[1]);
		psgWrite(10, g_AudioVol[2]);
	}
}
