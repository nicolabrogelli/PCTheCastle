// =============================================================================
//  THE CASTLE - port PC
//  Ex segmento 10 (the-castel_s10_b1.c): driver grafico V9990 in modo P1.
//  La VRAM del TMS resta la mappa logica del gioco; qui la si replica sulla
//  V9990 virtuale (CastleHardware), che e' l'unica uscita video.
//  Grafica e tabelle: header generati da tools/v9990_gfx.py (data/v9990).
// =============================================================================
#include "CastleGame.h"

#include <cstring>

namespace Castle
{
#include "v9990/v9_tables.h"
#include "v9990/v9_tiles.h"
#include "v9990/v9_sprites.h"

	static const u8  V9_OFFSET_Y = 10; // Le 192 righe del gioco centrate nelle 212 del P1
	static const u8  V9_MAX_SPRITE = 32;
	static const u8  V9_NO_KIND = 0xFF;

	static const u8 V9_PAL_BRICK = 2;   // Indici 2-4: rampa mattoni (per livello)
	static const u8 V9_PAL_WATER = 5;   // Indici 5-7: acqua (ruotano)
	static const u8 V9_PAL_LAVA = 8;    // Indici 8-10: lava e fiamme (ruotano)
	static const u8 V9_PAL_BG = 3;      // Palette 3 (colori 48-63): fondale sul layer B
	static const u8 V9_PAL_PLAYER = 16; // Palette 1 (colori 16-31): giocatore

	// Animazione della morte del giocatore (posizione Y in 1/4 di pixel)
	static const u8 V9_DEATH_FLASH = 24;
	static const u8 V9_DEATH_MAX = 130;
	static const i8 V9_DEATH_JUMP = -14;
	static const i8 V9_DEATH_VMAX = 20;
	static const u8 V9_ANIM_JUMP = 4;
	static const u8 V9_ANIM_FALL = 6;

	static u8 g_V9Kind[V9_MAX_SPRITE];  // Tipo di nemico assegnato ad ogni sprite (0-7)
	static u8 g_V9X[V9_MAX_SPRITE];     // Ultima X (per capire la direzione)
	static u8 g_V9Y[V9_MAX_SPRITE];     // Ultima Y
	static u8 g_V9Left[V9_MAX_SPRITE];  // 1 = rivolto a sinistra
	static u8 g_V9Tick;
	static u8 g_V9PlayerLeft;
	static u8 g_V9DeathX;
	static i16 g_V9DeathY;
	static i8 g_V9DeathVY;

	static const u8 g_V9DeathWhite[] = { 0x1F, 0x1F, 0x1F };
	static const u8 g_V9DeathRed[]   = { 0x1F, 0x03, 0x02 };

	static void v9WriteSprite(u8 id, u8 y, u8 pattern, u8 x, u8 info)
	{
		V9Sprite& s = g_V9.Spat[id];
		s.Y = y;
		s.Pattern = pattern;
		s.X = x;
		s.Info = info;
	}

	static void v9HideSprite(u8 id)
	{
		g_V9.Spat[id].Info = V9_SPAT_INFO_DISABLE;
	}

	static u8 v9AnimCell(u8 anim)
	{
		const u8* a = &g_V9AnimTable[anim * 3];
		u8 frame = (u8)((g_V9Tick / V9_ANIM_SPEED) % a[1]);
		return g_V9Cells[a[0] + frame];
	}

	static u8 v9AnimInfo(u8 anim)
	{
		return V9_SPAT_INFO_PALETTE(g_V9AnimTable[anim * 3 + 2] & 3);
	}

	static void v9DrawEnemy(u8 id)
	{
		u8 anim = (u8)(V9_ANIM_ENEMY + g_V9Kind[id] * 2 + g_V9Left[id]);
		// -1 come per il giocatore: la V9990 visualizza lo sprite una riga sotto la Y indicata
		v9WriteSprite(id, (u8)(g_V9Y[id] - 1 + V9_OFFSET_Y), v9AnimCell(anim), g_V9X[id], v9AnimInfo(anim));
	}

	static void v9SetColor(u8 index, const u8* rgb)
	{
		V9_SetPaletteEntry(index, rgb);
	}

	static void v9SetDisplay(bool on)
	{
		g_V9.DisplayOn = on;
	}

	static bool v9Init()
	{
		// Modo P1: layer A con la palette 0, layer B (fondale) con la palette 3
		v9SetDisplay(FALSE);
		g_V9.BackdropColor = 0;
		g_V9.PaletteA = 0;
		g_V9.PaletteB = V9_PAL_BG;

		// Palette: 0-15 tile, 16-47 sprite, 48-63 fondale
		for (u8 i = 0; i < 64; i++)
			v9SetColor(i, &g_V9Palette[i * 3]);

		// Pattern del layer A, degli sprite e del fondale (bitmap larghe 256 pixel)
		std::memcpy(g_V9.PgtA, g_V9Tiles, sizeof(g_V9Tiles) < sizeof(g_V9.PgtA) ? sizeof(g_V9Tiles) : sizeof(g_V9.PgtA));
		std::memcpy(g_V9.Sgt, g_V9Sprites, sizeof(g_V9Sprites) < sizeof(g_V9.Sgt) ? sizeof(g_V9Sprites) : sizeof(g_V9.Sgt));
		std::memcpy(g_V9.PgtB, g_V9BgTiles, sizeof(g_V9BgTiles) < sizeof(g_V9.PgtB) ? sizeof(g_V9BgTiles) : sizeof(g_V9.PgtB));

		// Layer B: fondale (muro di pietre dietro al livello), mappa 32x24
		std::memset(g_V9.PntB, 0, sizeof(g_V9.PntB));
		for (u8 r = 0; r < 24; r++)
		{
			for (u8 i = 0; i < 32; i++)
			{
				u16 idx = (u16)((r * 32 + i) * 2);
				g_V9.PntB[r * 64 + i] = (u16)(g_V9BgMap[idx] | (g_V9BgMap[idx + 1] << 8));
			}
		}
		std::memset(g_V9.PntA, 0, sizeof(g_V9.PntA));

		// Centra verticalmente l'area di gioco
		g_V9.ScrollYA = 512 - V9_OFFSET_Y;
		g_V9.ScrollXA = 0;
		g_V9.ScrollYB = 512 - V9_OFFSET_Y;
		g_V9.ScrollXB = 0;

		for (u8 i = 0; i < V9_SPRITE_COUNT; i++)
			v9HideSprite(i);
		for (u8 i = 0; i < V9_MAX_SPRITE; i++)
		{
			g_V9Kind[i] = V9_NO_KIND;
			g_V9Left[i] = 0;
			g_V9X[i] = 0;
			g_V9Y[i] = 0;
		}

		g_V9PlayerLeft = 0;
		g_V9Tick = 0;

		return TRUE;
	}

	// Copia una riga della name table TMS sulla V9990
	static void v9SyncRow(u8 row)
	{
		for (u8 i = 0; i < 32; i++)
			g_V9.PntA[row * 64 + i] = VDP_Peek_16K((u16)(g_ScreenLayoutLow + row * 32 + i));
	}

	// Rampa dei mattoni in base al colore TMS del livello
	static void v9SetLevelColor(u8 color)
	{
		u8 r;
		switch (color >> 4)
		{
		case 0x5: r = 1; break; // blu
		case 0x6: r = 2; break; // marrone
		default:  r = 0; break; // grigio
		}
		const u8* ramp = &g_V9BrickRamps[r * 9];
		for (u8 i = 0; i < 3; i++)
			v9SetColor((u8)(V9_PAL_BRICK + i), ramp + i * 3);
	}

	static void v9CyclePalette(u8 first, u8 step)
	{
		for (u8 i = 0; i < 3; i++)
			v9SetColor((u8)(first + i), &g_V9Palette[(first + ((i + step) % 3)) * 3]);
	}

	static void v9Tick(u8 frame)
	{
		g_V9Tick = frame;

		if ((frame & 7) == 0)
		{
			u8 step = (u8)((frame >> 3) % 3);
			v9CyclePalette(V9_PAL_WATER, step);
			v9CyclePalette(V9_PAL_LAVA, (u8)(2 - step));
		}

		if ((frame % V9_ANIM_SPEED) == 0)
		{
			for (u8 id = 0; id < V9_MAX_SPRITE; id++)
				if (g_V9Kind[id] != V9_NO_KIND)
					v9DrawEnemy(id);
		}
	}

	static void v9PlayerFlash(const u8* rgb)
	{
		for (u8 i = 1; i < 16; i++)
			v9SetColor((u8)(V9_PAL_PLAYER + i), rgb);
	}

	static void v9PlayerRestore()
	{
		for (u8 i = 1; i < 16; i++)
			v9SetColor((u8)(V9_PAL_PLAYER + i), &g_V9Palette[(V9_PAL_PLAYER + i) * 3]);
	}

	// Un passo dell'animazione della morte; 0 = animazione terminata
	static u8 v9DeathStep(u8 step, u8 x, u8 y)
	{
		u8 anim;

		if (step == 0)
		{
			g_V9DeathX = x;
			g_V9DeathY = (i16)(y * 4);
			g_V9DeathVY = V9_DEATH_JUMP;
		}

		if (step < V9_DEATH_FLASH)
		{
			if ((step & 3) == 0)
				v9PlayerFlash((step & 4) ? g_V9DeathWhite : g_V9DeathRed);
			anim = (u8)(V9_ANIM_PLAYER + g_V9PlayerLeft); // Fermo nella posa "idle"
		}
		else
		{
			if (step == V9_DEATH_FLASH)
				v9PlayerRestore();

			g_V9DeathY = (i16)(g_V9DeathY + g_V9DeathVY);
			if (g_V9DeathVY < V9_DEATH_VMAX)
				g_V9DeathVY++;

			// Posa di salto in salita, di caduta in discesa; cambia verso ogni 4 frame
			anim = (u8)(V9_ANIM_PLAYER + ((g_V9DeathVY < 0) ? V9_ANIM_JUMP : V9_ANIM_FALL) + ((step >> 2) & 1));
		}

		i16 sy = (i16)((g_V9DeathY >> 2) - 1 + V9_OFFSET_Y);
		if ((sy >= 212) || (step >= V9_DEATH_MAX))
		{
			v9HideSprite(0);
			v9PlayerRestore();
			return 0;
		}

		v9WriteSprite(0, (u8)sy, v9AnimCell(anim), g_V9DeathX, v9AnimInfo(anim));
		return 1;
	}

	static u8 v9Dispatch(u8 op, u8 a, u8 b, u8 c)
	{
		switch (op)
		{
		case V9OP_INIT:
			return v9Init();

		case V9OP_CELL:
			g_V9.PntA[(b & 63) * 64 + (a & 63)] = c;
			break;

		case V9OP_SYNC_ROW:
			if (a < 64)
				v9SyncRow(a);
			break;

		case V9OP_BEGIN_DRAW:
			VDP_HideAllSprites();
			VDP_EnableDisplay(FALSE);
			v9SetDisplay(FALSE);
			for (u8 i = 0; i < V9_MAX_SPRITE; i++)
			{
				v9HideSprite(i);
				g_V9Kind[i] = V9_NO_KIND;
			}
			break;

		case V9OP_END_DRAW:
			for (u8 r = 0; r < 24; r++)
				v9SyncRow(r);
			VDP_EnableDisplay(TRUE);
			v9SetDisplay(TRUE);
			break;

		case V9OP_LEVEL_COLOR:
			v9SetLevelColor(a);
			break;

		case V9OP_SPR_SHOW:
			// a = id sprite, b = ADDRESS_xxx del nemico (192, 196, ...)
			if (a < V9_MAX_SPRITE)
			{
				g_V9Kind[a] = (u8)(((b - 192) >> 2) & 7);
				g_V9Left[a] = 0;
				v9HideSprite(a); // Visibile al primo posizionamento
			}
			break;

		case V9OP_SPR_POS:
			if ((a < V9_MAX_SPRITE) && (g_V9Kind[a] != V9_NO_KIND))
			{
				if (b < g_V9X[a])
					g_V9Left[a] = 1;
				else if (b > g_V9X[a])
					g_V9Left[a] = 0;
				g_V9X[a] = b;
				g_V9Y[a] = c;
				v9DrawEnemy(a);
			}
			break;

		case V9OP_SPR_HIDE:
			if (a < V9_MAX_SPRITE)
				g_V9Kind[a] = V9_NO_KIND;
			if (a < V9_SPRITE_COUNT)
				v9HideSprite(a);
			break;

		case V9OP_PLAYER:
		{
			// a = X, b = Y, c = indice frame TMS (AnimFrame / 16)
			u8 m = g_V9PlayerMap[c & 7];
			if (m & 0x80)
				g_V9PlayerLeft = 1;
			else if (m & 0x40)
				g_V9PlayerLeft = 0;
			u8 anim = (u8)(V9_ANIM_PLAYER + (m & 0x3F) + g_V9PlayerLeft);
			v9WriteSprite(0, (u8)(b - 1 + V9_OFFSET_Y), v9AnimCell(anim), a, v9AnimInfo(anim));
			break;
		}

		case V9OP_TICK:
			v9Tick(a);
			break;

		case V9OP_DEATH:
			return v9DeathStep(a, b, c);
		}
		return 0;
	}

	u8 v9Call(u8 op, u8 a, u8 b, u8 c)
	{
		return v9Dispatch(op, a, b, c);
	}
}
