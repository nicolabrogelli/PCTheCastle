// =============================================================================
//  THE CASTLE - port PC
//  - Modulo Print di MSXgl in modo testo (font nelle tile 192-255, ' '..'_')
//  - tiles.c
//  - level_defs.c e dati dei livelli (header originali in data/level)
// =============================================================================
#include "CastleGame.h"

#include <cstdarg>
#include <cstdio>

namespace Castle
{
	//=========================================================================
	// PRINT (PRINT_MODE_TEXT, Print_SetFontEx(8, 8, 1, 1, ' ', '_', ...),
	//        PatternOffset = 192, PRINT_USE_VALIDATOR = TRUE)
	//=========================================================================
	static const u8 PRINT_CHAR_FIRST = ' ';
	static const u8 PRINT_CHAR_LAST = '_';
	static const u8 PRINT_PATTERN_OFFSET = 192;
	static const u8 PRINT_SCREEN_WIDTH = 32;

	static u8 s_PrintX = 0;
	static u8 s_PrintY = 0;

	void Print_SetPosition(u8 x, u8 y)
	{
		s_PrintX = x;
		s_PrintY = y;
	}

	// Print_ValidateChar: le minuscole diventano maiuscole, il resto fuori dal font il primo carattere
	static u8 Print_ValidateChar(u8 chr)
	{
		if ((chr < PRINT_CHAR_FIRST) || (chr > PRINT_CHAR_LAST))
		{
			if ((chr >= 'a') && (chr <= 'z'))
				chr = (u8)(chr - 'a' + 'A');
			else
				chr = PRINT_CHAR_FIRST;
		}
		return chr;
	}

	void Print_DrawChar(c8 chr)
	{
		u8 c = Print_ValidateChar((u8)chr);
		u8 shape = (u8)(c - PRINT_CHAR_FIRST + PRINT_PATTERN_OFFSET);
		VDP_Poke_16K(shape, (u16)(g_ScreenLayoutLow + (s_PrintY * PRINT_SCREEN_WIDTH) + s_PrintX));
		s_PrintX++;
	}

	void Print_DrawText(const c8* str)
	{
		while (*str != 0)
		{
			Print_DrawChar(*str);
			str++;
		}
	}

	void String_FormatN(c8* buffer, size_t size, const c8* format, ...)
	{
		va_list args;
		va_start(args, format);
		std::vsnprintf(buffer, size, format, args);
		va_end(args);
	}

	//=========================================================================
	// tiles.c
	//=========================================================================
	u8 getTile(u8 x, u8 y)
	{
		return VDP_Peek_16K((u16)(g_ScreenLayoutLow + (y / 8) * 32 + (x / 8)));
	}

	void setTile(u8 x, u8 y, u8 tile)
	{
		VDP_Poke_16K(tile, (u16)(g_ScreenLayoutLow + (y / 8) * 32 + (x / 8)));
		v9Call(V9OP_CELL, x / 8, y / 8, tile);
	}

	void setTileByTileCoord(u8 x, u8 y, u8 tile)
	{
		VDP_Poke_16K(tile, (u16)(g_ScreenLayoutLow + y * 32 + x));
		v9Call(V9OP_CELL, x, y, tile);
	}

	//=========================================================================
	// Dati dei livelli (header originali del progetto MSX)
	//=========================================================================
#include "level/level001.h"
#include "level/level002.h"
#include "level/level003.h"
#include "level/level004.h"
#include "level/level005.h"
#include "level/level006.h"
#include "level/level007.h"
#include "level/level008.h"
#include "level/level009.h"
#include "level/level010.h"
#include "level/level011.h"
#include "level/level012.h"
#include "level/level013.h"
#include "level/level014.h"
#include "level/level015.h"
#include "level/level016.h"
#include "level/level018.h"
#include "level/level019.h"
#include "level/level020.h"
#include "level/level021.h"
#include "level/level022.h"
#include "level/level023.h"
#include "level/level024.h"
#include "level/level025.h"
#include "level/level026.h"
#include "level/level027.h"
#include "level/level029.h"
#include "level/level030.h"

	// Colori del livello (colors.h)
	static const u8 GREY_LEVEL  = 0xE0;
	static const u8 BLUE_LEVEL  = 0x50;
	static const u8 BROWN_LEVEL = 0x60;

	//=========================================================================
	// level_defs.c - non modificare l'ordine (navigazione tra le stanze)
	//=========================================================================
	LevelDefinition g_Levels[] = {

		{g_Level030, "STRAT GAME", /* 00 */ {1, 0, 0, 0}, {0, 0, 0, 2, 0, 0}, {}, GREY_LEVEL},

		// PRIMO PIANO
		{g_Level001, "LVL:01", /* 01 */ {2, 0, 0, 0}, {2, 0, 0, 1, 1, 0}, {}, GREY_LEVEL},
		{g_Level002, "LVL:02", /* 02 */ {3, 1, 0, 6}, {2, 2, 0, 0, 1, 1}, {}, GREY_LEVEL},
		{g_Level003, "LVL:03", /* 03 */ {4, 2, 5, 0}, {2, 1, 0, 0, 0, 1}, {}, GREY_LEVEL},
		{g_Level004, "LVL:04", /* 04 */ {0, 3, 0, 8}, {1, 0, 0, 1, 1, 2}, {}, GREY_LEVEL},

		// LA TORRE
		{g_Level006, "LVL:06", /* 05 */ {0, 0, 0, 3}, {1, 1, 1, 0, 0, 2}, {}, GREY_LEVEL},

		// PIANO TERRENO LATO SINISTRO
		{g_Level007, "LVL:07", /* 06 */ {7, 0, 2, 0}, {0, 0, 0, 3, 0, 2}, {}, BLUE_LEVEL},
		{g_Level005, "LVL:05", /* 07 */ {0, 6, 0, 0}, {0, 0, 0, 0, 2, 1}, {}, BLUE_LEVEL},

		// PIANO TERRENO LATO DESTRO
		{g_Level008, "LVL:08", /* 08 */ {9, 0, 4, 0}, {0, 0, 1, 2, 0, 1}, {}, BROWN_LEVEL},
		{g_Level009, "LVL:09", /* 09 */ {10, 8, 4, 18}, {2, 0, 0, 2, 0, 3}, {}, BROWN_LEVEL},
		{g_Level010, "LVL:10", /* 10 */ {0, 9, 0, 11}, {2, 0, 0, 1, 0, 1}, {}, GREY_LEVEL},

		{g_Level011, "LVL:11", /* 11 */ {12, 0, 10, 0}, {1, 0, 1, 2, 0, 3}, {}, BROWN_LEVEL},
		{g_Level012, "LVL:12", /* 12 */ {0, 11, 0, 13}, {2, 0, 0, 1, 0, 0}, {}, GREY_LEVEL},

		// PIANO DELLA LAVA
		{g_Level013, "LVL:13", /* 13 */ {14, 0, 12, 0}, {0, 1, 0, 2, 0, 2}, {}, BLUE_LEVEL},
		{g_Level014, "LVL:14", /* 14 */ {0, 13, 12, 15}, {2, 0, 0, 1, 0, 0}, {}, BLUE_LEVEL},
		{g_Level015, "LVL:15", /* 15 */ {16, 0, 14, 0}, {1, 1, 0, 2, 0, 0}, {}, BLUE_LEVEL},
		{g_Level016, "LVL:16", /* 16 */ {0, 15, 17, 0}, {2, 1, 0, 2, 0, 1}, {}, BLUE_LEVEL},

		// LIVELLI SPARSI (non spostarli: l'array e' mappato dalle porte)
		{g_Level027, "LVL:27", /* 17 */ {19, 0, 0, 16}, {1, 1, 1, 0, 1, 2}, {}, BROWN_LEVEL},
		{g_Level025, "LVL:25", /* 18 */ {0, 0, 9, 0}, {0, 0, 0, 3, 0, 1}, {}, BROWN_LEVEL},
		{g_Level026, "LVL:26", /* 19 */ {0, 17, 20, 0}, {3, 0, 0, 0, 0, 2}, {}, BROWN_LEVEL},

		{g_Level018, "LVL:18", /* 20 */ {21, 0, 19, 0}, {3, 0, 0, 0, 0, 3}, {}, GREY_LEVEL},
		{g_Level019, "LVL:19", /* 21 */ {22, 20, 0, 0}, {1, 1, 0, 1, 0, 1}, {}, GREY_LEVEL},
		{g_Level020, "LVL:20", /* 22 */ {23, 21, 0, 0}, {0, 0, 0, 2, 1, 0}, {}, GREY_LEVEL},

		{g_Level021, "LVL:21", /* 23 */ {24, 22, 0, 0}, {1, 0, 0, 2, 0, 2}, {}, GREY_LEVEL},
		{g_Level022, "LVL:22", /* 24 */ {25, 23, 0, 0}, {3, 0, 0, 0, 0, 2}, {}, GREY_LEVEL},
		{g_Level023, "LVL:23", /* 25 */ {1, 24, 0, 0}, {2, 0, 0, 1, 0, 2}, {}, GREY_LEVEL},

		{g_Level029, "GAME OVER", /* 26 */ {0, 9, 0, 0}, {0, 0, 0, 0, 0, 0}, {}, 0xE0},
		{g_Level024, "WINNER", /* 27 */ {0, 9, 0, 0}, {0, 0, 0, 0, 0, 0}, {}, 0xE0},
	};

	const u8 g_LevelCount = (u8)numberof(g_Levels);

	void restoreLevel()
	{
		// Come l'originale: l'ultima stanza (WINNER) non viene azzerata
		for (u8 level = 0; level < (int)numberof(g_Levels) - 1; level++)
		{
			for (u8 element = 0; element < 10; element++)
			{
				g_Levels[level].MyItems[element].x = 0;
				g_Levels[level].MyItems[element].y = 0;
				g_Levels[level].MyItems[element].tile = 0;
				g_Levels[level].MyItems[element].visible = 0;
			}
		}
	}
}
