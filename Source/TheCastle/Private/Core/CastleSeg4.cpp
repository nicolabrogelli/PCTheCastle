// =============================================================================
//  THE CASTLE - port PC
//  Ex segmento 4 (the-castel_s4_b1.c): HUD, nemici, piattaforme, input, VBlank
// =============================================================================
#include "CastleGame.h"

namespace Castle
{
	static const u8 DEATH_PAUSE = 20; // Frame di attesa a schermo vuoto dopo l'animazione della morte

	bool g_VBlank = FALSE;  // Flag di sincronizzazione verticale (impostato dall'interrupt)
	u8 g_6thFrameCount = 0; // Contatore dei frame

	void Seg4_Reset()
	{
		g_VBlank = FALSE;
		g_6thFrameCount = 0;
	}

	void updateScore(u16 score)
	{
		// Nelle stanze speciali non si aggiorna nulla
		if (g_CurrRoomIdx == START_GAME ||
			g_CurrRoomIdx == GAME_OVER ||
			g_CurrRoomIdx == GAME_WINNER)
		{
			return;
		}

		drawMessageWithTimer(0, 0, 4, 0, "LVL:", "%02i", g_CurrRoomIdx);

		// In modalita' 2 giocatori si indica il giocatore di turno
		drawMessageWithTimer(7, 0, 13, 0,
			(g_PlayerCount == 2) ? ((g_CurrentPlayer == 0) ? "P1 SC:" : "P2 SC:") : "SCORE:",
			"%04i", (i16)score);

		drawMessageWithTimer(18, 0, 0, 0, "LIFE:", "", 0);

		drawMessageWithTimer(28, 0, 30, 0, "T:", "%02i", g_TimetoDeath);
	}

	void drawMessageWithTimer(u8 x1, u8 y1, u8 x2, u8 y2, const c8* messaggio, const c8* format, i16 value)
	{
		Print_SetPosition(x1, y1);
		Print_DrawText(messaggio);
		c8 buffer[20];
		String_Format(buffer, format, (int)value);
		Print_SetPosition(x2, y2);
		Print_DrawText(buffer);
		v9Call(V9OP_SYNC_ROW, y1, 0, 0);
	}

	void messageInGame(const c8* message)
	{
		c8 StrFormat[30];
		String_Format(StrFormat, "%s", message);
		Print_SetPosition(12, 22);
		Print_DrawText(StrFormat);
		v9Call(V9OP_SYNC_ROW, 22, 0, 0);

		g_RefreshInventary = TRUE;
	}

	void setColorTiles()
	{
		// Color table del TMS (non visibile: i colori veri sono quelli della V9990)
		VDP_FillVRAM_16K(0X80, g_ScreenColorLow + 8, 2);
		VDP_FillVRAM_16K(0x70, g_ScreenColorLow + 10, 1);
		VDP_FillVRAM_16K(0x50, g_ScreenColorLow + 11, 1);
		VDP_FillVRAM_16K(0xA0, g_ScreenColorLow + 12, 1);
		VDP_FillVRAM_16K(0xB0, g_ScreenColorLow + 13, 2);
		VDP_FillVRAM_16K(0xE0, g_ScreenColorLow + 18, 2);
		VDP_FillVRAM_16K(0xB0, g_ScreenColorLow + 26, 2);
	}

	bool isOnPlatform(u8* X, u8* Y, u8 slideCount, CharacterEnemy* platform)
	{
		for (u8 i = 0; i < slideCount; i++)
		{
			if ((*X < platform[i].X - 10) || (*X > platform[i].X + 10))
			{
				// Fuori dalla piattaforma
			}
			else
			{
				// Tolleranza di 2px sopra la piattaforma: quella verticale in discesa si allontana dai piedi
				if ((*Y + 18 > platform[i].Y) && (*Y + 17 < platform[i].Y + 8))
				{
					*Y = (u8)(platform[i].Y - 16);
					return TRUE;
				}
			}
		}
		return FALSE;
	}

	static void adjustXYEnemy(CharacterEnemy* genericEnemy, u8 idFirstSprite, u8 nEnemy)
	{
		if (genericEnemy->Direction < 0)
		{
			if (genericEnemy->MoveHV == 0)
				genericEnemy->X--;
			else
				genericEnemy->Y--;
		}
		else
		{
			if (genericEnemy->MoveHV == 0)
				genericEnemy->X++;
			else
				genericEnemy->Y++;
		}

		VDP_SetSpritePosition((u8)(idFirstSprite + nEnemy), genericEnemy->X, genericEnemy->Y);
		v9Call(V9OP_SPR_POS, (u8)(idFirstSprite + nEnemy), genericEnemy->X, genericEnemy->Y);
	}

	void updateGenericEnemy(CharacterEnemy* genericEnemy, u8 enemyNumber, u8 idFirstSprite)
	{
		for (u8 nEnemy = 0; nEnemy < enemyNumber; nEnemy++)
		{
			CharacterEnemy* enemy = &genericEnemy[nEnemy];
			if (enemy->State == 1)
			{
				if (physicsCollisionEnemy((u8)(enemy->X + 7), enemy->Y) == 1)
					enemy->Direction *= -1;

				adjustXYEnemy(&genericEnemy[nEnemy], idFirstSprite, nEnemy);
			}
		}
	}

	static void spritePosition(u8 x, u8 y, CharacterEnemy* genericEnemy, u8 baseSprite, u8 enemyCount, const c8* type, u8 moveHV)
	{
		CharacterEnemy* generic = &genericEnemy[enemyCount];
		generic->X = (u8)(x * 8);
		generic->Y = (u8)((y - 1) * 8);
		generic->Direction = (g_GameFrame % 2) ? 1 : -1;
		generic->TypeEnemy = type;
		generic->SpriteId = (u8)(baseSprite + enemyCount);
		generic->State = 1;
		generic->MoveHV = moveHV;
	}

	static bool getItem(u8 x, u8 y)
	{
		switch (getTile(x, y))
		{
		case TILE_MONEY:
		case TILE_GOLD_CUP:
			setTile(x, y, EMPTY_ITEM);
			ItemsTakenForLevel(x, y, TILE_MASK_MONEY, 1);
			return TRUE;
		case TILE_TIME_UP:
			setTile(x, y, EMPTY_ITEM);
			if (g_TimetoDeath < 60)
			{
				u8 offset = (u8)(60 - g_TimetoDeath);
				if (offset > 10)
				{
					g_TimetoDeath += 10;
				}
				else
				{
					u8 res = (u8)(10 - offset);
					g_TimetoDeath += res;
				}
			}
			return TRUE;
		}

		return FALSE;
	}

	static u8 spriteColor(u8 indexShape)
	{
		switch (indexShape)
		{
		case 192: return COLOR_LIGHT_RED;   // Ragno
		case 200: return COLOR_CYAN;        // Fantasma
		case 204: return COLOR_MAGENTA;     // Pipistrello
		case 208: return COLOR_DARK_YELLOW; // Piattaforma
		default:  return COLOR_WHITE;       // Scheletro e altri
		}
	}

	static void managementSprite(u8 x, u8 y, u8 baseSprite, u8 enemyCount, u8 indexShape)
	{
		VDP_SetSpriteSM1((u8)(baseSprite + enemyCount), x, y, indexShape, spriteColor(indexShape));
		v9Call(V9OP_SPR_SHOW, (u8)(baseSprite + enemyCount), indexShape, 0);
	}

	void hideSprite(u8 count, u8 maxElement, u8 baseSprite)
	{
		for (u8 i = count; i < maxElement; ++i)
		{
			VDP_HideSprite((u8)(baseSprite + i));
			v9Call(V9OP_SPR_HIDE, (u8)(baseSprite + i), 0, 0);
		}
	}

	bool collisionCheck(i8 dx, i8 dy)
	{
		u16 sqrtDist = (u16)((dx * dx) + (dy * dy));
		return sqrtDist < 13 * 13;
	}

	//-------------------------------------------------------------------------

	static bool isMoveRight(u8 row8)
	{
		return IS_KEY_PRESSED(row8, KEY_RIGHT) || (Joystick_GetDirection(JOY_PORT_1) == JOY_INPUT_DIR_RIGHT) || (Joystick_GetDirection(JOY_PORT_2) == JOY_INPUT_DIR_RIGHT);
	}

	static bool isMoveLeft(u8 row8)
	{
		return IS_KEY_PRESSED(row8, KEY_LEFT) || (Joystick_GetDirection(JOY_PORT_1) == JOY_INPUT_DIR_LEFT) || (Joystick_GetDirection(JOY_PORT_2) == JOY_INPUT_DIR_LEFT);
	}

	static bool isMoveJump(u8 row8)
	{
		return IS_KEY_PRESSED(row8, KEY_UP) || Joystick_IsButtonPressed(JOY_PORT_1, JOY_INPUT_TRIGGER_A) || Joystick_IsButtonPressed(JOY_PORT_2, JOY_INPUT_TRIGGER_A);
	}

	static bool isInteractObject(u8 row8)
	{
		return IS_KEY_PRESSED(row8, KEY_SPACE) || Joystick_IsButtonPressed(JOY_PORT_1, JOY_INPUT_TRIGGER_B) || Joystick_IsButtonPressed(JOY_PORT_2, JOY_INPUT_TRIGGER_B);
	}

	void VSyncCallbackBanck()
	{
		g_VBlank = TRUE;

		g_6thFrameCount++;
		if (g_6thFrameCount == 6)
			g_6thFrameCount = 0;
	}

	// Attende il V-Blank (salta un frame ogni 6, come l'originale)
	void WaitVBlank()
	{
		for (;;)
		{
			while (!g_VBlank)
				HW_WaitInterrupt();
			g_VBlank = FALSE;

			if (g_6thFrameCount)
				break;
		}

		g_Frame++;
		g_GameFrame++;
	}

	void deathAnimationLoop()
	{
		u8 oldFrame = g_Frame;
		u8 x = g_Player.Pawn.PositionX;
		u8 y = g_Player.Pawn.PositionY;
		u8 step = 0;
		u8 pause = DEATH_PAUSE;

		playEffect(SFX_DEATH);

		while (pause)
		{
			WaitVBlank();
			v9Call(V9OP_TICK, g_GameFrame, 0, 0); // Acqua e lava continuano ad animarsi

			if (step != 0xFF)
			{
				if (v9Call(V9OP_DEATH, step, x, y))
					step++;
				else
					step = 0xFF; // Animazione finita: breve pausa
			}
			else
			{
				pause--;
			}
		}

		g_Frame = oldFrame; // Non alterare il conteggio dei secondi del livello
	}

	void readInputControl(Character* player)
	{
		u8 row8 = Keyboard_Read(8);

		player->Input = 0;

		if (isMoveRight(row8))
			player->Input |= INPUT_RIGHT;
		if (isMoveLeft(row8))
			player->Input |= INPUT_LEFT;
		if (isMoveJump(row8))
			player->Input |= INPUT_JUMP;
		if (isInteractObject(row8))
			player->Input |= INPUT_GET;
	}

	u8 positionGenericEnemy(u8 TILE_POS_GENERIC_ENEMY, u8 enemyCount, CharacterEnemy* enemy,
		u8 idxSprite, u8 baseSprite, u8 riga, u8 colonna, u8 levelIdx, const c8* Name, u8 moveHV)
	{
		// Come l'originale: il layout controllato e' quello di g_Levels[levelIdx] (il chiamante passa 0)
		const u8* layout = g_Levels[levelIdx].Layout;
		u8 width = LEVEL_WIDTH;
		int left = width * riga + colonna - 1;
		int up = width * (riga - 1) + colonna;
		u8 leftTile = (left >= 0) ? layout[left] : 0;
		u8 upTile = (up >= 0) ? layout[up] : 0;

		if (leftTile != TILE_POS_GENERIC_ENEMY && upTile != TILE_POS_GENERIC_ENEMY)
		{
			managementSprite(colonna, riga, baseSprite, enemyCount, idxSprite);
			spritePosition(colonna, riga, enemy, baseSprite, enemyCount, Name, moveHV);

			setTileByTileCoord(colonna, riga, TILE_EMPTY); // Rimuove la tile iniziale
			enemyCount++;
		}

		return enemyCount;
	}

	bool handleItemCollection(u8 x, u8 y1, u8 y2)
	{
		bool isElement = getItem(x, y1) || getItem(x, y2);
		if (isElement)
		{
			g_CountItem++;
			return TRUE;
		}
		return FALSE;
	}
}
