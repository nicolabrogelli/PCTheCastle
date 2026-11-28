// =============================================================================
//  THE CASTLE - port PC
//  Ex segmento 7 (the-castel_s7_b1.c): menu iniziale in stile arcade,
//  classifica dei 10 migliori punteggi, schermate di turno e di Game Over.
//
//  I pattern TMS (font, sprite MSX1, animazione acqua/lava nella VRAM TMS)
//  non servono: l'unica uscita video e' la V9990.
// =============================================================================
#include "CastleGame.h"

namespace Castle
{
#include "v9990/v9_logo.h"

	//=========================================================================
	// FONT
	//=========================================================================
	void InizializeFont()
	{
		// Sull'MSX: copia del font nei pattern TMS e Print_SetFontEx(' ', '_', offset 192).
		// Il modulo Print del port usa gia' questi valori (CastleSupport.cpp).
		Print_SetPosition(0, 0);
	}

	// Riga di mattoni usata per la cornice del menu
	static const u8 g_MenuBrickRow[32] = {
		154, 149, 148, 149, 146, 147, 149, 151, 149, 145, 149, 152, 149, 153, 149, 154,
		149, 148, 149, 146, 147, 149, 151, 149, 145, 149, 152, 149, 153, 149, 154, 149 };

	// "PLAYER 1" o "PLAYER 2" alla posizione corrente
	static void drawPlayerLabel(u8 player)
	{
		Print_DrawText("PLAYER ");
		Print_DrawChar((player == 2) ? '2' : '1');
	}

	static void drawDecor2x2(u8 x, u8 y, u8 tl, u8 tr, u8 bl, u8 br)
	{
		u16 addr = (u16)(g_ScreenLayoutLow + y * 32 + x);
		VDP_Poke_16K(tl, addr);
		VDP_Poke_16K(tr, addr + 1);
		VDP_Poke_16K(bl, addr + 32);
		VDP_Poke_16K(br, addr + 33);
	}

	// Cornice del castello per i menu
	static void drawMenuFrame()
	{
		VDP_FillVRAM_16K(0xE0, g_ScreenColorLow + 18, 2); // Mattoni grigi (TMS)

		// Pavimento e soffitto
		VDP_WriteVRAM_16K(g_MenuBrickRow, g_ScreenLayoutLow + 2 * 32, 32);
		VDP_WriteVRAM_16K(g_MenuBrickRow, g_ScreenLayoutLow + 21 * 32, 32);

		// Pareti laterali
		for (u8 r = 3; r < 21; r++)
		{
			u8 t = ((r >> 1) & 1) ? 145 : 154;
			VDP_Poke_16K(t, (u16)(g_ScreenLayoutLow + r * 32));
			VDP_Poke_16K(t, (u16)(g_ScreenLayoutLow + r * 32 + 31));
		}

		// Candelabri
		drawDecor2x2(3, 4, 109, 110, 111, 112);
		drawDecor2x2(27, 4, 109, 110, 111, 112);

		// Finestre
		drawDecor2x2(4, 11, 91, 92, 93, 94);
		drawDecor2x2(26, 11, 91, 92, 93, 94);

		// Porta d'uscita appoggiata sul pavimento
		drawDecor2x2(15, 18, 72, 73, 76, 75);
		VDP_Poke_16K(78, g_ScreenLayoutLow + 20 * 32 + 15);
		VDP_Poke_16K(77, g_ScreenLayoutLow + 20 * 32 + 16);
	}

	//=========================================================================
	// MENU INIZIALE E CLASSIFICA
	//=========================================================================
	static const u8  HISCORE_COUNT = 10;
	static const u16 ATTRACT_FRAMES = 400; // Frame senza input prima di alternare titolo e classifica
	static const u8  RANKING_FRAMES = 250; // Durata della classifica dopo l'inserimento del nome

	static const u8 IN_UP    = 0x01;
	static const u8 IN_DOWN  = 0x02;
	static const u8 IN_LEFT  = 0x04;
	static const u8 IN_RIGHT = 0x08;
	static const u8 IN_FIRE  = 0x10;

	struct HiScore
	{
		u16 Score;
		c8 Name[4];
	};

	static HiScore g_HiScores[HISCORE_COUNT];
	static u16 g_LastScore[2]; // Ultimo punteggio di 1UP e 2UP

	static const c8 g_DefaultNames[HISCORE_COUNT][4] = {
		"DRC", "VLD", "BAT", "GHO", "SKL", "SPD", "WTC", "MUM", "WLF", "ZMB"
	};

	static const c8 g_NameChars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789. ";
	static const u8 NAME_CHARS_COUNT = (u8)(sizeof(g_NameChars) - 1);

	static const c8* const g_DifficultyNames[3] = { "EASY  ", "NORMAL", "HARD  " };

	void initHiScores()
	{
		for (u8 i = 0; i < HISCORE_COUNT; i++)
		{
			g_HiScores[i].Score = 0;
			for (u8 c = 0; c < 4; c++)
				g_HiScores[i].Name[c] = g_DefaultNames[i][c];
		}
		g_LastScore[0] = 0;
		g_LastScore[1] = 0;
	}

	void menuWaitFrame()
	{
		while (!g_VBlank)
			HW_WaitInterrupt();
		g_VBlank = FALSE;
	}

	static void menuWait(u8 frames)
	{
		while (frames--)
			menuWaitFrame();
	}

	// Tastiera (frecce, SPAZIO, RETURN) e joystick delle due porte
	static u8 readMenuInput()
	{
		u8 in = 0;
		u8 row8 = Keyboard_Read(8);
		if (!(row8 & 0x20)) in |= IN_UP;
		if (!(row8 & 0x40)) in |= IN_DOWN;
		if (!(row8 & 0x10)) in |= IN_LEFT;
		if (!(row8 & 0x80)) in |= IN_RIGHT;
		if (!(row8 & 0x01)) in |= IN_FIRE;             // SPAZIO
		if (!(Keyboard_Read(7) & 0x80)) in |= IN_FIRE; // RETURN

		for (u8 p = 0; p < 2; p++)
		{
			u8 joy = Joystick_Read(p ? JOY_PORT_2 : JOY_PORT_1);
			u8 dir = JOY_GET_DIR(joy);
			if (dir & JOY_INPUT_DIR_UP) in |= IN_UP;
			if (dir & JOY_INPUT_DIR_DOWN) in |= IN_DOWN;
			if (dir & JOY_INPUT_DIR_LEFT) in |= IN_LEFT;
			if (dir & JOY_INPUT_DIR_RIGHT) in |= IN_RIGHT;
			if (JOY_GET_A(joy)) in |= IN_FIRE;
		}
		return in;
	}

	// Punteggio a 5 cifre
	static void printScore(u8 x, u8 y, u16 value)
	{
		c8 buf[6];
		for (i8 i = 4; i >= 0; i--)
		{
			buf[i] = (c8)('0' + (value % 10));
			value /= 10;
		}
		buf[5] = 0;
		Print_SetPosition(x, y);
		Print_DrawText(buf);
	}

	// Intestazione arcade: 1UP, HI-SCORE e 2UP (righe 0 e 1)
	static void drawScoreHeader()
	{
		Print_SetPosition(2, 0);
		Print_DrawText("1UP");
		Print_SetPosition(12, 0);
		Print_DrawText("HI-SCORE");
		Print_SetPosition(26, 0);
		Print_DrawText("2UP");
		printScore(1, 1, g_LastScore[0]);
		printScore(13, 1, g_HiScores[0].Score);
		printScore(25, 1, g_LastScore[1]);
	}

	static void drawScreenBase()
	{
		VDP_FillVRAM_16K(0, g_ScreenLayoutLow, 32 * 24);
		drawMenuFrame();
		drawScoreHeader();
	}

	static void drawTitleCursor(u8 cursor)
	{
		Print_SetPosition(10, 8);
		Print_DrawText((cursor == 0) ? ">" : " ");
		Print_SetPosition(10, 10);
		Print_DrawText((cursor == 1) ? ">" : " ");
		v9Call(V9OP_SYNC_ROW, 8, 0, 0);
		v9Call(V9OP_SYNC_ROW, 10, 0, 0);
	}

	static void drawTitleDifficulty(u8 difficulty)
	{
		Print_SetPosition(8, 12);
		Print_DrawText("LEVEL  <        >");
		Print_SetPosition(17, 12);
		Print_DrawText(g_DifficultyNames[difficulty]);
		v9Call(V9OP_SYNC_ROW, 12, 0, 0);
	}

	static void drawPushSpace(bool visible)
	{
		if (visible)
		{
			Print_SetPosition(9, 14);
			Print_DrawText("PUSH SPACE KEY");
		}
		else
		{
			VDP_FillVRAM_16K(0, g_ScreenLayoutLow + 14 * 32 + 9, 14);
		}
		v9Call(V9OP_SYNC_ROW, 14, 0, 0);
	}

	static void drawTitle(u8 cursor, u8 difficulty)
	{
		v9Call(V9OP_BEGIN_DRAW, 0, 0, 0);
		drawScreenBase();

		// Logo del titolo (2 righe di tile V9990)
		VDP_WriteVRAM_16K(g_V9Logo, g_ScreenLayoutLow + 4 * 32 + 6, V9_LOGO_WIDTH);
		VDP_WriteVRAM_16K(g_V9Logo + V9_LOGO_WIDTH, g_ScreenLayoutLow + 5 * 32 + 6, V9_LOGO_WIDTH);

		Print_SetPosition(12, 8);
		Print_DrawText("1 PLAYER");
		Print_SetPosition(12, 10);
		Print_DrawText("2 PLAYERS");
		drawTitleCursor(cursor);
		drawTitleDifficulty(difficulty);
		drawPushSpace(TRUE);

		Print_SetPosition(9, 16);
		Print_DrawText("ESC: EXIT GAME");

		Print_SetPosition(2, 23);
		Print_DrawText(" 2026 8BIT SOFTWARE PROJECT ");

		v9Call(V9OP_END_DRAW, 0, 0, 0);
	}

	static void drawHiScoreRow(u8 i, bool visible)
	{
		u8 y = (u8)(6 + i);
		if (visible)
		{
			u8 rank = (u8)(i + 1);
			c8 buf[5];
			buf[0] = (rank >= 10) ? '1' : ' ';
			buf[1] = (c8)('0' + (rank % 10));
			buf[2] = (rank == 1) ? 'S' : (rank == 2) ? 'N' : (rank == 3) ? 'R' : 'T';
			buf[3] = (rank == 1) ? 'T' : ((rank == 2) || (rank == 3)) ? 'D' : 'H';
			buf[4] = 0;
			Print_SetPosition(7, y);
			Print_DrawText(buf);
			printScore(13, y, g_HiScores[i].Score);
			Print_SetPosition(20, y);
			Print_DrawText(g_HiScores[i].Name);
		}
		else
		{
			VDP_FillVRAM_16K(0, (u16)(g_ScreenLayoutLow + y * 32 + 7), 16);
		}
		v9Call(V9OP_SYNC_ROW, y, 0, 0);
	}

	static void drawHiScoreTable()
	{
		v9Call(V9OP_BEGIN_DRAW, 0, 0, 0);
		drawScreenBase();

		Print_SetPosition(12, 4);
		Print_DrawText("BEST 10");
		for (u8 i = 0; i < HISCORE_COUNT; i++)
			drawHiScoreRow(i, TRUE);

		v9Call(V9OP_END_DRAW, 0, 0, 0);
	}

	// Menu iniziale (bloccante). Restituisce (giocatori << 4) | difficolta'
	u8 runTitleScreen(u8 players, u8 difficulty)
	{
		u8 cursor = (players == 2) ? 1 : 0;
		u8 prev = 0xFF; // I tasti gia' premuti vanno rilasciati prima di essere riconosciuti
		bool escPrev = TRUE; // ESC usato nel Game Over per tornare qui: va prima rilasciato
		u16 idle = 0;
		u8 blink = 0;
		bool showTable = FALSE;

		if (difficulty > 2)
			difficulty = 0;

		drawTitle(cursor, difficulty);

		for (;;)
		{
			menuWaitFrame();

			u8 in = readMenuInput();
			u8 pushed = in & (u8)~prev;
			prev = in;
			idle = pushed ? 0 : (u16)(idle + 1);

			// ESC = esci dal gioco e torna a Windows
			bool esc = !(Keyboard_Read(7) & KEY_FLAG(KEY_ESC));
			bool escPushed = esc && !escPrev;
			escPrev = esc;
			if (escPushed && !showTable)
				Machine_RequestExit();
			if (esc)
				idle = 0;

			if (showTable)
			{
				// Classifica: un tasto qualsiasi o il timeout tornano al titolo
				if (pushed || (idle > ATTRACT_FRAMES))
				{
					showTable = FALSE;
					idle = 0;
					drawTitle(cursor, difficulty);
				}
				continue;
			}

			if (idle > ATTRACT_FRAMES)
			{
				showTable = TRUE;
				idle = 0;
				drawHiScoreTable();
				continue;
			}

			if (pushed & IN_FIRE)
			{
				playEffect(SFX_SELECT);
				g_LastScore[0] = 0; // Nuova partita: si azzerano i punteggi dell'intestazione
				g_LastScore[1] = 0;
				return (u8)(((cursor + 1) << 4) | difficulty);
			}
			if (pushed & (IN_UP | IN_DOWN))
			{
				cursor = (pushed & IN_UP) ? 0 : 1;
				playEffect(SFX_JUMP);
				drawTitleCursor(cursor);
			}
			if (pushed & (IN_LEFT | IN_RIGHT))
			{
				if (pushed & IN_LEFT)
					difficulty = (difficulty == 0) ? 2 : (u8)(difficulty - 1);
				else
					difficulty = (difficulty == 2) ? 0 : (u8)(difficulty + 1);
				playEffect(SFX_JUMP);
				drawTitleDifficulty(difficulty);
			}

			blink++;
			if ((blink & 15) == 0)
				drawPushSpace((blink & 16) != 0);
		}
	}

	static void drawNameEntry(const u8* chars, u8 pos)
	{
		for (u8 i = 0; i < 3; i++)
		{
			Print_SetPosition((u8)(13 + i * 2), 13);
			Print_DrawChar(g_NameChars[chars[i]]);
			Print_SetPosition((u8)(13 + i * 2), 14);
			Print_DrawChar((i == pos) ? '^' : ' ');
		}
		v9Call(V9OP_SYNC_ROW, 13, 0, 0);
		v9Call(V9OP_SYNC_ROW, 14, 0, 0);
	}

	// Registra il punteggio a fine partita; TRUE se lo schermo e' stato ridisegnato
	bool recordScore(u8 player, u16 score)
	{
		if (score > 0)
			g_LastScore[(player == 2) ? 1 : 0] = score;

		u8 rank = 0;
		while ((rank < HISCORE_COUNT) && (score <= g_HiScores[rank].Score))
			rank++;
		if ((score == 0) || (rank >= HISCORE_COUNT))
			return FALSE;

		menuWait(100); // Lascia vedere la schermata corrente

		// Inserimento delle iniziali
		v9Call(V9OP_BEGIN_DRAW, 0, 0, 0);
		drawScreenBase();
		Print_SetPosition(8, 4);
		Print_DrawText("CONGRATULATIONS!");
		if (player)
		{
			Print_SetPosition(12, 6);
			drawPlayerLabel(player);
		}
		Print_SetPosition(8, 8);
		Print_DrawText("YOUR SCORE");
		printScore(19, 8, score);
		Print_SetPosition(6, 10);
		Print_DrawText("ENTER YOUR INITIALS");
		Print_SetPosition(4, 16);
		Print_DrawText("UP/DOWN:LETTER  SPACE:OK");
		v9Call(V9OP_END_DRAW, 0, 0, 0);

		u8 chars[3] = { 0, 0, 0 };
		u8 pos = 0;
		u8 prev = 0xFF;
		drawNameEntry(chars, pos);

		while (pos < 3)
		{
			menuWaitFrame();
			u8 in = readMenuInput();
			u8 pushed = in & (u8)~prev;
			prev = in;
			if (!pushed)
				continue;

			if (pushed & IN_UP)
				chars[pos] = (chars[pos] + 1 == NAME_CHARS_COUNT) ? 0 : (u8)(chars[pos] + 1);
			else if (pushed & IN_DOWN)
				chars[pos] = (chars[pos] == 0) ? (u8)(NAME_CHARS_COUNT - 1) : (u8)(chars[pos] - 1);
			else if ((pushed & IN_LEFT) && (pos > 0))
				pos--;
			else if (pushed & (IN_FIRE | IN_RIGHT))
			{
				pos++;
				playEffect(SFX_SELECT);
			}
			if (pos < 3)
				drawNameEntry(chars, pos);
		}

		for (u8 i = HISCORE_COUNT - 1; i > rank; i--)
			g_HiScores[i] = g_HiScores[i - 1];
		g_HiScores[rank].Score = score;
		for (u8 c = 0; c < 3; c++)
			g_HiScores[rank].Name[c] = g_NameChars[chars[c]];
		g_HiScores[rank].Name[3] = 0;

		// Classifica con il nuovo record lampeggiante
		drawHiScoreTable();
		prev = 0xFF;
		for (u8 t = 0; t < RANKING_FRAMES; t++)
		{
			menuWaitFrame();
			if ((t & 15) == 0)
				drawHiScoreRow(rank, (t & 16) != 0);
			u8 in = readMenuInput();
			if (in & (u8)~prev & IN_FIRE)
				break;
			prev = in;
		}
		return TRUE;
	}

	void drawPlayerTurn(u8 player)
	{
		v9Call(V9OP_BEGIN_DRAW, 0, 0, 0);
		VDP_FillVRAM_16K(0, g_ScreenLayoutLow, 32 * 24);

		drawMenuFrame();

		Print_SetPosition(12, 10);
		drawPlayerLabel(player);
		Print_SetPosition(11, 13);
		Print_DrawText("GET READY!");

		v9Call(V9OP_END_DRAW, 0, 0, 0);
	}

	void drawGameOverOptions(u8 player, bool canPass, bool canContinue)
	{
		VDP_FillVRAM_16K(0, g_ScreenLayoutLow + 17 * 32 + 1, 30);

		if (player)
		{
			Print_SetPosition(12, 13);
			drawPlayerLabel(player);
			v9Call(V9OP_SYNC_ROW, 13, 0, 0);
		}

		if (canContinue)
		{
			Print_SetPosition(8, 15);
			Print_DrawText("SPACE - CONTINUE");
			Print_SetPosition(8, 17);
			Print_DrawText(canPass ? "ESC   - PASS TURN" : "ESC   - MAIN MENU");
		}
		else
		{
			Print_SetPosition(8, 17);
			Print_DrawText(canPass ? "SPACE - PASS TURN" : "SPACE - MAIN MENU");
		}

		v9Call(V9OP_SYNC_ROW, 15, 0, 0);
		v9Call(V9OP_SYNC_ROW, 17, 0, 0);
	}
}
