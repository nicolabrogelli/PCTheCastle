// =============================================================================
//  THE CASTLE - port PC
//  Ex the-castel.c: stato del gioco, fisica del giocatore, interazioni,
//  disegno delle stanze, macchina a stati e main.
//
//  Differenze rispetto all'MSX:
//   - niente banking (SetActiveSegment): le chiamate sono dirette;
//   - i cicli di attesa sulla tastiera chiamano HW_WaitInterrupt() (sull'MSX
//     l'interrupt arrivava comunque durante il ciclo);
//   - le scritture oltre i 10 oggetti per stanza (che sull'MSX sporcavano la
//     memoria) vengono ignorate.
// =============================================================================
#include "CastleGame.h"

#include <cstring>

namespace Castle
{
	//=========================================================================
	// Configurazione (come in the-castel.c)
	//=========================================================================

	// DEBUG: scorrimento stanze con i tasti Q (avanti) e A (indietro)
	// Impostare a 0 per disabilitarlo nella versione finale
#define DEBUG_ROOM_NAV 1

	// DEBUG: possibilita' di continuare la partita al Game Over (SPAZIO - CONTINUE)
#define ENABLE_CONTINUE 0

	static const u8 PLAYER_TURN_FRAMES = 100; // Durata della schermata "PLAYER n" (circa 2 secondi)

	//=========================================================================
	// Animazioni del giocatore
	//=========================================================================
	static const Game_Sprite g_PlayerSpriteLayers[] = {
		{ 0, 0, 0, 4, COLOR_WHITE, 0 },
		{ 4, 0, 0, 8, COLOR_DARK_RED, 0 },
	};

	static const Game_Frame g_PlayerFramesIdle[] = {
		{ IDLE_PLAYER_FRAME_4, 64, nullptr },
		{ IDLE_PLAYER_FRAME_2, 24, nullptr },
	};
	static const Game_Frame g_PlayerFramesMove[] = {
		{ MOVE_PLAYER_FRAME_3, 10, nullptr },
	};
	static const Game_Frame g_PlayerFramesMoveRight[] = {
		{ MOVE_PLAYER_FRAME_7, 10, nullptr },
	};
	static const Game_Frame g_PlayerFramesJump[] = {
		{ JUMP_PLAYER_FRAME_5, 4, nullptr },
	};
	static const Game_Frame g_PlayerFramesFall[] = {
		{ FALL_PLAYER_FRAME_6, 4, nullptr },
	};

	enum ANIM_ACTION_ID
	{
		ACTION_IDLE = 0,
		ACTION_MOVE,
		ACTION_JUMP,
		ACTION_FALL,
		ACTION_MOVE_RIGHT
	};

	static const Game_Action g_PlayerAnimActions[] = {
		{ g_PlayerFramesIdle, (u8)numberof(g_PlayerFramesIdle), TRUE, TRUE },
		{ g_PlayerFramesMove, (u8)numberof(g_PlayerFramesMove), TRUE, TRUE },
		{ g_PlayerFramesJump, (u8)numberof(g_PlayerFramesJump), TRUE, TRUE },
		{ g_PlayerFramesFall, (u8)numberof(g_PlayerFramesFall), TRUE, TRUE },
		{ g_PlayerFramesMoveRight, (u8)numberof(g_PlayerFramesMoveRight), TRUE, TRUE },
	};

	//=========================================================================
	// MEMORY DATA
	//=========================================================================
	u8 g_LevelUncompress[LEVEL_SIZE];

	Character g_Player;
	CharacterEnemy g_Skeletor[MAX_ENEMY];
	CharacterEnemy g_Ghost[MAX_GHOST];
	CharacterEnemy g_Spider[MAX_SPIDER];
	CharacterEnemy g_Bat[MAX_BAT];
	CharacterEnemy g_platformV[MAX_SLIDING_PLATFORM];
	CharacterEnemy g_platformH[MAX_SLIDING_PLATFORM];

	u8 g_PawnCount = 0;
	u8 g_PrevRoomIdx = 0;
	u8 g_CurrRoomIdx = 0;
#if DEBUG_ROOM_NAV
	static u8 g_DbgRoomKeyPrev = 0;
#endif
	u8 g_GhostCount = 0;
	u8 g_SpiderCount = 0;
	u8 g_BatCount = 0;
	u8 g_SlideCountH = 0;
	u8 g_SlideCountV = 0;
	u8 g_ImmunityCount = 0;
	u8 g_SecondCounter = 0;
	u8 g_DangerCounter = 0;
	u8 g_Frame = 0;
	u8 g_DelayRemoveLife = 0;
	bool g_IsUnderWater = FALSE;

	bool g_PlayerDiedFromFall = FALSE;
	bool g_WasOnPlatform = FALSE;
	i8 g_PlatformOffsetX = 0;  // Posizione X del player relativa alla piattaforma orizzontale (0 = centro)
	u8 g_LastSafeY = 0;

	u8 g_PlayerCount = 1;            // Numero di giocatori selezionato nel menu (1 o 2)
	bool g_TurnSwitchPending = FALSE; // TRUE dopo una morte: al frame successivo si passa il turno

	enum DifficultyLevel
	{
		DIFFICULTY_EASY = 0,    // Nessun danno da caduta
		DIFFICULTY_NORMAL = 1,  // Solo danno da altezza
		DIFFICULTY_HARD = 2,    // Tutti i danni
		DIFFICULTY_EXTREME = 3
	};

	DifficultyLevel g_GameDifficulty = DIFFICULTY_EASY;

	bool g_RefreshInventary = FALSE;
	u8 g_TimetoDeath = TIME_TO_DEATH;
	u8 g_LevelPrev = 0; // 0 = porta successiva, 1 = porta precedente, 3 = ascensore
	u8 g_GameFrame = 0;
	u8 g_CountItem = 0;

	bool g_GameOverPending = FALSE; // TRUE quando la morte ha gia' portato al Game Over
	bool g_DeathIsGameOver = FALSE; // TRUE durante l'animazione della morte che porta al Game Over

	struct CacheLevel
	{
		u8 X;
		u8 Y;
		u8 Width;
		u8 Height;
		u8* Layout;
	};

	static CacheLevel g_CacheLevel[] = {
		{ 0, 0, 32, 24, g_LevelUncompress },
	};

	//=========================================================================
	// Macchina a stati (MSXgl game/state.c)
	//=========================================================================
	static GameState g_GameState = nullptr;
	static GameState g_GamePrevState = nullptr;

	void Game_SetState(GameState newState)
	{
		g_GamePrevState = g_GameState;
		g_GameState = newState;
	}

	static void Game_UpdateState()
	{
		bool bFrameFinish = FALSE;
		while ((g_GameState != nullptr) && !bFrameFinish)
			bFrameFinish = g_GameState();
	}

	// Valori iniziali delle variabili globali (sull'MSX li impostava l'avvio della ROM)
	static void ResetGlobals()
	{
		std::memset(&g_Player, 0, sizeof(g_Player));
		std::memset(g_Skeletor, 0, sizeof(g_Skeletor));
		std::memset(g_Ghost, 0, sizeof(g_Ghost));
		std::memset(g_Spider, 0, sizeof(g_Spider));
		std::memset(g_Bat, 0, sizeof(g_Bat));
		std::memset(g_platformV, 0, sizeof(g_platformV));
		std::memset(g_platformH, 0, sizeof(g_platformH));
		g_PawnCount = g_PrevRoomIdx = g_CurrRoomIdx = 0;
#if DEBUG_ROOM_NAV
		g_DbgRoomKeyPrev = 0;
#endif
		g_GhostCount = g_SpiderCount = g_BatCount = g_SlideCountH = g_SlideCountV = 0;
		g_ImmunityCount = g_SecondCounter = g_DangerCounter = g_Frame = g_DelayRemoveLife = 0;
		g_IsUnderWater = FALSE;
		g_PlayerDiedFromFall = FALSE;
		g_WasOnPlatform = FALSE;
		g_PlatformOffsetX = 0;
		g_LastSafeY = 0;
		g_PlayerCount = 1;
		g_TurnSwitchPending = FALSE;
		g_GameDifficulty = DIFFICULTY_EASY;
		g_RefreshInventary = FALSE;
		g_TimetoDeath = TIME_TO_DEATH;
		g_LevelPrev = 0;
		g_GameFrame = 0;
		g_CountItem = 0;
		g_GameOverPending = FALSE;
		g_DeathIsGameOver = FALSE;
		g_GameState = g_GamePrevState = nullptr;
		for (u8 i = 0; i < g_LevelCount; i++)
			std::memset(g_Levels[i].MyItems, 0, sizeof(g_Levels[i].MyItems));
		Seg3_Reset();
		Seg4_Reset();
	}

	//=========================================================================
	// Cambio turno e morte del giocatore
	//=========================================================================

	static void switchPlayerTurn(bool redraw)
	{
		g_TurnSwitchPending = FALSE;
		g_PlayerDiedFromFall = FALSE;
		g_GameOverPending = FALSE;
		g_ImmunityCount = 0;
		g_RefreshInventary = FALSE;

		swapPlayers();

		drawPlayerTurn(g_CurrentPlayer + 1);

		for (u8 i = 0; i < PLAYER_TURN_FRAMES; i++)
			WaitVBlank();

		if (redraw)
			drawLevel(g_CurrRoomIdx);
	}

	void playerDeathAnimation()
	{
		if (g_GameOverPending)
			return; // Animazione gia' mostrata in questo frame: si sta andando al Game Over

		deathAnimationLoop();

		if ((g_PlayerCount == 2) && !g_DeathIsGameOver)
		{
			if (otherPlayerAlive())
				switchPlayerTurn(FALSE); // Vita persa: il turno passa all'altro giocatore
		}
	}

	void playerDeathGameOver()
	{
		g_DeathIsGameOver = TRUE; // Nessun cambio di turno: decide la schermata di Game Over
		playerDeathAnimation();
		g_DeathIsGameOver = FALSE;
		g_GameOverPending = TRUE;
		Game_SetState(State_GameOver);
	}

	//=========================================================================
	// Fisica
	//=========================================================================

	static void physicsEventPlayer(u8 event, u8 tile)
	{
		(void)tile;
		switch (event)
		{
		case PAWN_PHYSICS_BORDER_DOWN:
		case PAWN_PHYSICS_COL_DOWN:
			g_Player.bInAir = FALSE;
			g_LastSafeY = 0;

			if ((g_GameDifficulty >= DIFFICULTY_HARD) && g_Player.FallStartY > 0 && (g_Player.Pawn.PositionY - g_Player.FallStartY) > g_Player.FallDamageThreshold)
			{
				bool isRemove = removeLife();
				if (isRemove)
				{
					g_Player.Life--;
					g_PlayerDiedFromFall = TRUE;
					g_Player.FallStartY = 0;
					g_Player.FallDamageThreshold = FALL_DEAD;
				}
				else
				{
					bool hasLivesLeft = hasLives();
					if (!hasLivesLeft)
						playerDeathGameOver();
				}
			}
			else if (g_Player.FallStartY > 0)
			{
				// Caduta sicura (non letale)
				g_Player.FallStartY = 0;
			}
			break;

		case PAWN_PHYSICS_FALL:
			if (!g_Player.bInAir)
			{
				g_Player.bInAir = TRUE;
				g_Player.VelocityY = 0;
				g_Player.FallStartY = g_Player.Pawn.PositionY; // Inizio della caduta
				g_Player.FallDamageThreshold = FALL_DEAD;
			}
			break;
		}
	}

	static bool physicsCollision(u8 tile)
	{
		return (tile > 115 && tile < 184);
	}

	bool physicsCollisionEnemy(u8 x, u8 y)
	{
		return getTile(x, y) >= 100;
	}

	static void physicsCollisionPlayerAndGenericEnemy(Character* ply, CharacterEnemy* genericEnemy, u8 enemyNumber)
	{
		Game_Pawn* pawn = &ply->Pawn;

		for (u8 nEnemy = 0; nEnemy < enemyNumber; nEnemy++)
		{
			CharacterEnemy* enemy = &genericEnemy[nEnemy];
			if (enemy->State != 1)
				continue;

			// Come sull'MSX la differenza viene troncata a 8 bit con segno
			bool isCollision = collisionCheck((i8)(enemy->X - pawn->PositionX), (i8)(enemy->Y - pawn->PositionY));
			if (!isCollision)
				continue;

			bool hasAmphora = hasItemInInventory(TILE_AMPHORA);
			if (hasAmphora)
			{
				if (g_ImmunityCount < IMMUNITY)
				{
					g_ImmunityCount++;
				}
				else
				{
					removeItemFromInventory(TILE_AMPHORA, LEVEL_X, LEVEL_Y, LEVEL_HEIGHT);
					g_ImmunityCount = 0;
				}
				continue;
			}

			bool hasCrucifix = hasItemInInventory(TILE_CRUCIFIX);
			if (hasCrucifix)
			{
				VDP_HideSprite(enemy->SpriteId);
				v9Call(V9OP_SPR_HIDE, enemy->SpriteId, 0, 0);
				updateScore(g_Player.Score);
				enemy->State = 0;

				removeItemFromInventory(TILE_CRUCIFIX, LEVEL_X, LEVEL_Y, LEVEL_HEIGHT);

				g_Player.Score += 500;
				continue;
			}

			bool isRemove = removeLife();
			if (isRemove)
			{
				g_Player.Life--;
				displayLife();
				playerDeathAnimation(); // Suona anche l'effetto della morte
				drawLevel(g_CurrRoomIdx);
			}
			else
			{
				bool hasLivesLeft = hasLives();
				if (!hasLivesLeft)
					playerDeathGameOver();
			}

			return; // Il giocatore e' morto: inutile controllare gli altri nemici
		}
	}

	bool isUnderTheWater(u8 x, u8 y)
	{
		return getTile(x, y) == TILE_WATER;
	}

	void ItemsTakenForLevel(u8 x, u8 y, u8 tile, u8 visible)
	{
		if (g_CountItem >= 10)
			return; // Sull'MSX si sarebbe scritto oltre la fine dell'array
		ObjectItem& item = g_Levels[g_CurrRoomIdx].MyItems[g_CountItem];
		item.x = x;
		item.y = y;
		item.tile = tile;
		item.visible = visible;
	}

	void playEffect(u8 idEffect)
	{
		Audio_PlaySFX(idEffect);
	}

	static void changeLevel(u8 x, u8 y, u8 key, u8 door);

	static bool interact(u8 x, u8 y)
	{
		u8 tile = getTile(x, y);
		if (tile < 60)
			return FALSE;

		switch (tile)
		{
		case TILE_HEART:
			if (addLife())
			{
				g_Player.Life++;
				ItemsTakenForLevel(x, y, TILE_MASK_HEART, 1);
				g_CountItem++;
				setTile(x, y, EMPTY_ITEM);
			}
			return TRUE;

		case TILE_DOOR0:
		case TILE_MASK_DOOR1:
		case TILE_MASK_DOOR2:
		case TILE_MASK_DOOR3:
		case TILE_DOOR_NEXT:
			g_LevelPrev = 0;
			drawLevel(g_Levels[g_CurrRoomIdx].DoorLevel.NextDoorLevel);
			return FALSE;

		case TILE_DOOR_PREV:
			g_LevelPrev = 1;
			drawLevel(g_Levels[g_CurrRoomIdx].DoorLevel.PrevDoorLevel);
			return FALSE;

		case TILE_DOOR1:
		case TILE_DOOR2:
		case TILE_DOOR3:
		{
			u8 requiredKey = (tile == TILE_DOOR1) ? TILE_KEY1 : (tile == TILE_DOOR2) ? TILE_KEY2 : TILE_KEY3;
			u8 doorMask = (tile == TILE_DOOR1) ? TILE_MASK_DOOR1 : (tile == TILE_DOOR2) ? TILE_MASK_DOOR2 : TILE_MASK_DOOR3;

			if (tile == TILE_DOOR3 && g_CurrRoomIdx == 1)
			{
				bool hasKey = hasItemInInventory(TILE_KEY1);
				if (hasKey)
					Game_SetState(State_GameWinner);
				else
					messageInGame("No way out");
			}
			else
			{
				bool hasKey = hasItemInInventory(requiredKey);
				if (hasKey)
					changeLevel(x, y, requiredKey, doorMask);
				else
					messageInGame("Is Closed!");
			}
			return FALSE;
		}

		case TILE_KEY1:
		case TILE_KEY2:
		case TILE_KEY3:
		{
			u8 keyMask = (tile == TILE_KEY1) ? TILE_MASK_KEY1 : (tile == TILE_KEY2) ? TILE_MASK_KEY2 : TILE_MASK_KEY3;
			replaceAndRemoveItem(x, y, tile, keyMask);
			playEffect(SFX_KEY);
			return TRUE;
		}

		case TILE_AMPHORA:
			takeActionWithCheck(x, y, tile, TILE_AMPHORA, TILE_MASK_AMPHORA);
			playEffect(SFX_AMPHORA);
			return TRUE;

		case TILE_CRUCIFIX:
			takeActionWithCheck(x, y, tile, TILE_CRUCIFIX, TILE_EMPTY);
			playEffect(SFX_ITEM);
			return TRUE;
		}

		updateScore(g_Player.Score);
		return FALSE;
	}

	static void changeLevel(u8 x, u8 y, u8 key, u8 door)
	{
		removeItemFromInventory(key, LEVEL_X, LEVEL_Y, LEVEL_HEIGHT);
		ItemsTakenForLevel(x, y, door, 1);
		g_CountItem++;

		g_LevelPrev = 0;
		drawLevel(g_Levels[g_CurrRoomIdx].DoorLevel.NextDoorLevel);
	}

	static bool isPassage(u8 x, u8 y)
	{
		u8 tile = getTile(x, y);

		if (tile == TILE_UP_DOOR || tile == TILE_DOWN_DOOR)
		{
			g_LevelPrev = 3;
			drawLevel(tile == TILE_UP_DOOR ? g_Levels[g_CurrRoomIdx].DoorLevel.UpDoorLevel : g_Levels[g_CurrRoomIdx].DoorLevel.DownDoorLevel);
			return TRUE;
		}

		return FALSE;
	}

	static void updateLevel(int roomIdx, int size)
	{
		std::memcpy(g_CacheLevel[0].Layout, g_Levels[roomIdx].Layout, size);
	}

	//=========================================================================
	// Disegno della stanza
	//=========================================================================
	void drawLevel(u8 levelIdx)
	{
		Audio_OnRoom(levelIdx); // Musica della stanza

		v9Call(V9OP_BEGIN_DRAW, 0, 0, 0); // Nasconde gli sprite e spegne i display

		VDP_FillVRAM_16K(g_Levels[levelIdx].ColorLevel, g_ScreenColorLow + 18, 2);
		v9Call(V9OP_LEVEL_COLOR, g_Levels[levelIdx].ColorLevel, 0, 0);

		g_PrevRoomIdx = g_CurrRoomIdx;
		g_CurrRoomIdx = levelIdx;
		g_PawnCount = 0;
		g_GhostCount = 0;
		g_SpiderCount = 0;
		g_BatCount = 0;
		g_SecondCounter = 0;
		g_DangerCounter = 0;
		g_CountItem = 0;
		g_SlideCountH = 0;
		g_SlideCountV = 0;
		g_TimetoDeath = TIME_TO_DEATH;

		g_LastSafeY = 0;
		g_WasOnPlatform = FALSE;
		g_Player.FallStartY = 0;
		g_Player.FallDamageThreshold = FALL_DEAD;

		// Ad ogni cambio di stanza l'anfora viene tolta dall'inventario (aiuto momentaneo)
		if (hasItemInInventory(TILE_AMPHORA))
			removeItemFromInventory(TILE_AMPHORA, LEVEL_X, LEVEL_Y, LEVEL_HEIGHT);

		for (u8 i = 0; i < MAX_CACHE_OBJECT; i++)
		{
			if (g_Levels[g_CurrRoomIdx].MyItems[i].visible == 1)
				g_CountItem++;
		}

		// Pulizia dello schermo
		VDP_FillVRAM_16K(0, g_ScreenLayoutLow, 32 * 24);

		updateLevel(g_CurrRoomIdx, LEVEL_SIZE);

		// Disegno della stanza riga per riga
		for (u8 riga = 0; riga < g_CacheLevel[0].Height; ++riga)
		{
			VDP_WriteVRAM_16K(g_CacheLevel[0].Layout + g_CacheLevel[0].Width * riga,
				(u16)(g_ScreenLayoutLow + (32 * (riga + g_CacheLevel[0].Y)) + (g_CacheLevel[0].X)), g_CacheLevel[0].Width);

			for (u8 colonna = 0; colonna < g_CacheLevel[0].Width; ++colonna)
			{
				u8 tile = g_CacheLevel[0].Layout[g_CacheLevel[0].Width * riga + colonna];
				if (((tile == TILE_START_POS) && (g_LevelPrev == 0)) || ((tile == TILE_BACK_POS_PLYER) && (g_LevelPrev == 1)) || ((tile == TILE_BACK_POS_PLY_PLATFOTM) && (g_LevelPrev == 3)))
				{
					u8 x = (u8)(g_CacheLevel[0].X + colonna);
					u8 y = (u8)(g_CacheLevel[0].Y + riga);
					GamePawn_SetPosition(&g_Player.Pawn, (u8)(x * 8), (u8)((y - 3) * 8));
					setTileByTileCoord(x, y, TILE_EMPTY);
				}
				else if ((tile == TILE_STAR_POS_ENEMY) && (g_PawnCount < g_Levels[g_CurrRoomIdx].MyEnemyType.SkeletonNumber))
				{
					g_PawnCount = positionGenericEnemy(TILE_STAR_POS_ENEMY, g_PawnCount, &g_Skeletor[0], ADDRESS_SHELETOR, FIRST_ID_SKELETOR, riga, colonna, 0, "Scheletor", 0);
				}
				else if ((tile == TILE_POS_GHOST) && (g_GhostCount < g_Levels[g_CurrRoomIdx].MyEnemyType.GhostNumber))
				{
					g_GhostCount = positionGenericEnemy(TILE_POS_GHOST, g_GhostCount, &g_Ghost[0], ADDRESS_GHOST, FIRST_ID_GHOST, riga, colonna, 0, "Ghost", 0);
				}
				else if ((tile == TILE_POS_SPIDER) && (g_SpiderCount < g_Levels[g_CurrRoomIdx].MyEnemyType.SpiderNumber))
				{
					g_SpiderCount = positionGenericEnemy(TILE_POS_SPIDER, g_SpiderCount, &g_Spider[0], ADDRESS_SPIDER, FIRST_ID_SPIDER, riga, colonna, 0, "Spider", 0);
				}
				else if ((tile == TILE_POS_BAT) && (g_BatCount < g_Levels[g_CurrRoomIdx].MyEnemyType.BatNumber))
				{
					g_BatCount = positionGenericEnemy(TILE_POS_BAT, g_BatCount, &g_Bat[0], ADDRESS_BAT, FIRST_ID_BAT, riga, colonna, 0, "Bat", 0);
				}
				else if ((tile == TILE_POS_PLATFORM_O) && (g_SlideCountH < g_Levels[g_CurrRoomIdx].MyEnemyType.SliderNumberH))
				{
					g_SlideCountH = positionGenericEnemy(TILE_POS_PLATFORM_O, g_SlideCountH, &g_platformH[0], ADDRESS_PLATFORM, FIRST_ID_SLIDE_H, riga, colonna, 0, "platform H", 0);
				}
				else if ((tile == TILE_POS_PLATFORM_V) && (g_SlideCountV < g_Levels[g_CurrRoomIdx].MyEnemyType.SliderNumberV))
				{
					g_SlideCountV = positionGenericEnemy(TILE_POS_PLATFORM_V, g_SlideCountV, &g_platformV[0], ADDRESS_PLATFORM, FIRST_ID_SLIDE_V, riga, colonna, 0, "platform V", 1);
				}
			}
		}

		hideSprite(g_PawnCount, MAX_ENEMY, FIRST_ID_SKELETOR);
		hideSprite(g_GhostCount, MAX_GHOST, FIRST_ID_GHOST);
		hideSprite(g_SpiderCount, MAX_SPIDER, FIRST_ID_SPIDER);
		hideSprite(g_BatCount, MAX_BAT, FIRST_ID_BAT);
		hideSprite(g_SlideCountH, MAX_SLIDING_PLATFORM, FIRST_ID_SLIDE_H);
		hideSprite(g_SlideCountV, MAX_SLIDING_PLATFORM, FIRST_ID_SLIDE_V);

		if (levelIdx > 0)
		{
			updateScore(g_Player.Score);

			if (g_CurrRoomIdx != START_GAME && g_CurrRoomIdx != GAME_OVER && g_CurrRoomIdx != GAME_WINNER)
			{
				displayItemToInventory(LEVEL_X, LEVEL_Y, LEVEL_HEIGHT);
				displayLife();
			}
		}

		// Terminato il disegno si rimettono gli oggetti gia' raccolti
		for (u8 i = 0; i < 10; i++)
		{
			if (g_Levels[g_CurrRoomIdx].MyItems[i].visible == 1)
				setTile(g_Levels[g_CurrRoomIdx].MyItems[i].x, g_Levels[g_CurrRoomIdx].MyItems[i].y, g_Levels[g_CurrRoomIdx].MyItems[i].tile);
		}

		// Si tolgono le tile di posizionamento del giocatore non utilizzate
		for (u8 riga = 0; riga < g_CacheLevel[0].Height; ++riga)
		{
			for (u8 colonna = 0; colonna < g_CacheLevel[0].Width; ++colonna)
			{
				u8 tile = g_CacheLevel[0].Layout[g_CacheLevel[0].Width * riga + colonna];
				if ((tile == TILE_START_POS) || (tile == TILE_BACK_POS_PLYER) || (tile == TILE_BACK_POS_PLY_PLATFOTM))
				{
					u8 x = (u8)(g_CacheLevel[0].X + colonna);
					u8 y = (u8)(g_CacheLevel[0].Y + riga);
					setTileByTileCoord(x, y, TILE_EMPTY);
				}
			}
		}

		v9Call(V9OP_END_DRAW, 0, 0, 0); // Copia la mappa sulla V9990 e riaccende i display
	}

	//=========================================================================
	// Giocatore
	//=========================================================================
	static void initCharacter(Character* ply, u8 id)
	{
		std::memset(ply, 0, sizeof(*ply));

		if (id == 0)
		{
			Game_Pawn* pawn = &ply->Pawn;
			GamePawn_Initialize(pawn, g_PlayerSpriteLayers, (u8)numberof(g_PlayerSpriteLayers), 0, g_PlayerAnimActions);
			GamePawn_SetPosition(pawn, 223, 128);
			GamePawn_InitializePhysics(pawn, physicsEventPlayer, physicsCollision, 16, 16);
		}
	}

	static void updateCharacter(Character* ply)
	{
		ply->DX = 0;
		ply->DY = 0;
		u8 dir = 0, act = ACTION_IDLE;

		// Movimento orizzontale
		if (ply->Input & INPUT_RIGHT)
		{
			ply->DX++;
			ply->bMoving = TRUE;
			dir = 1;
		}
		else if (ply->Input & INPUT_LEFT)
		{
			ply->DX--;
			ply->bMoving = TRUE;
		}
		else
		{
			ply->bMoving = FALSE;
		}

		// Movimento verticale
		if (ply->bInAir)
		{
			ply->DY -= ply->VelocityY / 4;

			ply->VelocityY -= GRAVITY;
			if (ply->VelocityY < -FORCE)
				ply->VelocityY = -FORCE;
		}
		else if (ply->Input & INPUT_JUMP)
		{
			ply->bInAir = TRUE;
			ply->VelocityY = FORCE;
			playEffect(SFX_JUMP);
		}
		else if (ply->Input & INPUT_GET)
		{
			if (interact((u8)(ply->Pawn.PositionX + 8), (u8)(ply->Pawn.PositionY + 12)) || interact(ply->Pawn.PositionX, (u8)(ply->Pawn.PositionY + 12)))
			{
			}
		}

		// Stato dell'animazione
		if (ply->bInAir)
		{
			if (ply->VelocityY >= 0)
			{
				act = ACTION_JUMP;
			}
			else
			{
				bool onV = FALSE, onH = FALSE, jumpFromPlatform = FALSE;
				if ((g_Levels[g_CurrRoomIdx].MyEnemyType.SliderNumberH || g_Levels[g_CurrRoomIdx].MyEnemyType.SliderNumberV) > 0)
				{
					onV = isOnPlatform(&ply->Pawn.PositionX, &ply->Pawn.PositionY, g_SlideCountV, g_platformV);
					if (!onV)
						onH = isOnPlatform(&ply->Pawn.PositionX, &ply->Pawn.PositionY, g_SlideCountH, g_platformH);
				}
				if (onV || onH)
				{
					act = ply->bMoving ? ((dir == 1) ? ACTION_MOVE_RIGHT : ACTION_MOVE) : ACTION_IDLE;

					// Piattaforma orizzontale: il player segue il suo spostamento
					// (posizione relativa alla piattaforma, 0 = centro; l'input la modifica)
					if (onH)
					{
						for (u8 i = 0; i < g_SlideCountH; i++)
						{
							CharacterEnemy* p = &g_platformH[i];
							if ((ply->Pawn.PositionX + 10 >= p->X) && (ply->Pawn.PositionX <= p->X + 10) &&
								(ply->Pawn.PositionY + 16 == p->Y))
							{
								if (!g_WasOnPlatform)
									g_PlatformOffsetX = 0; // Atterraggio: il player si posiziona al centro
								else
									g_PlatformOffsetX += ply->DX;

								// La piattaforma si muove dopo il player: si anticipa il suo passo
								i16 target = (i16)((i16)p->X + g_PlatformOffsetX + ((p->Direction < 0) ? -1 : 1));
								ply->DX = (i8)(target - (i16)ply->Pawn.PositionX);
								break;
							}
						}
					}
					// isOnPlatform ha gia' appoggiato il player sopra la piattaforma
					ply->DY = 0;
					// Velocita' leggermente negativa: il frame successivo ricontrolla la piattaforma
					ply->VelocityY = -1;

					g_LastSafeY = ply->Pawn.PositionY;
					g_Player.FallStartY = 0;
					g_WasOnPlatform = TRUE;

					// Salto dalla piattaforma
					if (ply->Input & INPUT_JUMP)
					{
						ply->VelocityY = FORCE;
						act = ACTION_JUMP;
						g_WasOnPlatform = FALSE;
						jumpFromPlatform = TRUE;
					}
				}
				else
				{
					act = ACTION_FALL;
					g_WasOnPlatform = FALSE;

					if ((g_GameDifficulty >= DIFFICULTY_HARD) && g_Player.FallStartY == 0 && g_LastSafeY > 0)
					{
						g_Player.FallStartY = g_LastSafeY;
						g_Player.FallDamageThreshold = FALL_DEAD;
					}
				}

				if (jumpFromPlatform)
					playEffect(SFX_JUMP);
			}
		}
		else
		{
			g_WasOnPlatform = FALSE;

			if (ply->bMoving)
				act = (dir == 1) ? ACTION_MOVE_RIGHT : ACTION_MOVE;
		}

		GamePawn_SetAction(&ply->Pawn, act);
		GamePawn_SetMovement(&ply->Pawn, ply->DX, ply->DY);
		GamePawn_Update(&ply->Pawn);
	}

	static void genericControl()
	{
		u8 x = (u8)(g_Player.Pawn.PositionX + 8);
		u8 y1 = (u8)(g_Player.Pawn.PositionY + 12);
		u8 y2 = (u8)(g_Player.Pawn.PositionY + 4);
		bool isSound = false;

		if (handleUnderwater(g_Player.Pawn.PositionX, g_Player.Pawn.PositionY))
		{
			g_Player.Life--;
			isSound = true;
		}

		// Controllo pericolo
		if (isDanger(x, y1) || isDanger(x, y2))
		{
			g_Player.Life--; // Il suono e' gia' stato emesso dall'animazione della morte
		}

		// Raccolta degli oggetti
		if (handleItemCollection(x, y1, y2))
		{
			g_Player.Score += 100;
			updateScore(g_Player.Score);
			playEffect(SFX_ITEM);
		}

		if (isPassage(x, y1) || isPassage(x, y2))
		{
		}

		if (isSound)
			playEffect(SFX_HURT);
	}

	static void VDP_ReplacementPartialArea(u8 riga)
	{
		VDP_WriteVRAM_16K(g_CacheLevel[0].Layout + g_CacheLevel[0].Width * riga,
			(u16)(g_ScreenLayoutLow + (32 * (riga + g_CacheLevel[0].Y)) + (g_CacheLevel[0].X)), g_CacheLevel[0].Width);
		v9Call(V9OP_SYNC_ROW, riga, 0, 0);
	}

	//=========================================================================
	// Stati del gioco
	//=========================================================================
	bool State_Initialize()
	{
		VDP_EnableDisplay(FALSE);
		VDP_SetColor(0);
		VDP_ClearVRAM();

		InizializeFont();
		initHiScores(); // Classifica dei 10 migliori punteggi

		// Il gioco richiede la V9990 (GFX9000): qui e' sempre presente
		v9Call(V9OP_INIT, 0, 0, 0);

		setColorTiles();

		VDP_SetSpriteFlag(0);

		Game_SetState(State_SelectDifficulty);

		return FALSE;
	}

	bool State_SelectDifficulty()
	{
		Audio_PlaySong(MUS_TITLE);

		u8 choice = runTitleScreen(g_PlayerCount, (u8)g_GameDifficulty);

		g_PlayerCount = choice >> 4;
		g_GameDifficulty = (DifficultyLevel)(choice & 0x0F);
		Game_SetState(State_Preset);

		return TRUE;
	}

	bool State_Game()
	{
		// Modalita' 2 giocatori: dopo una vita persa il turno passa all'altro giocatore
		if (g_TurnSwitchPending)
		{
			g_TurnSwitchPending = FALSE;
			bool otherAlive = otherPlayerAlive();
			if (otherAlive)
			{
				switchPlayerTurn(TRUE);
				return TRUE;
			}
		}

		// Morte per caduta
		if (g_PlayerDiedFromFall)
		{
			g_PlayerDiedFromFall = FALSE;
			g_LevelPrev = 0;

			playerDeathAnimation();

			drawLevel(g_CurrRoomIdx);
			return TRUE;
		}

		WaitVBlank();

		// Animazioni V9990: palette di acqua/lava e frame dei nemici
		v9Call(V9OP_TICK, g_GameFrame, 0, 0);

		GamePawn_Draw(&g_Player.Pawn);
		v9Call(V9OP_PLAYER, g_Player.Pawn.PositionX, g_Player.Pawn.PositionY, (u8)(g_Player.Pawn.AnimFrame / 16));

		updateCharacter(&g_Player);

		genericControl();

		readInputControl(&g_Player);

#if DEBUG_ROOM_NAV
		// DEBUG: Q = stanza successiva, A = stanza precedente (una stanza per pressione)
		{
			u8 keys = 0;
			u8 pressed;
			if (IS_KEY_PRESSED(Keyboard_Read(KEY_ROW(KEY_Q)), KEY_Q)) keys |= 0x01;
			if (IS_KEY_PRESSED(Keyboard_Read(KEY_ROW(KEY_A)), KEY_A)) keys |= 0x02;
			pressed = keys & (u8)~g_DbgRoomKeyPrev;
			g_DbgRoomKeyPrev = keys;

			if ((pressed & 0x01) && g_CurrRoomIdx < LAST_LEVEL)
			{
				drawLevel(g_CurrRoomIdx + 1);
				return TRUE;
			}
			if ((pressed & 0x02) && g_CurrRoomIdx > START_GAME + 1)
			{
				drawLevel(g_CurrRoomIdx - 1);
				return TRUE;
			}
		}
#endif

		if (g_Frame == 50)
		{
			g_SecondCounter++;
			g_Frame = 0;

			// Tempo rimanente per terminare la stanza senza perdere una vita
			if (g_CurrRoomIdx != START_GAME && g_CurrRoomIdx != GAME_OVER && g_CurrRoomIdx != GAME_WINNER)
			{
				if (g_GameDifficulty > DIFFICULTY_EASY)
				{
					g_TimetoDeath--;

					drawMessageWithTimer(28, 0, 30, 0, "T:", "%02i", g_TimetoDeath);

					if (g_TimetoDeath == 0)
					{
						bool isRemove = removeLife();

						if (isRemove == TRUE)
						{
							g_Player.Life--;
							displayLife();
							playerDeathAnimation();
							drawLevel(g_CurrRoomIdx); // Si riparte dalla stanza in cui siamo
						}
						else
						{
							playerDeathGameOver();
						}
					}
				}

				if (g_RefreshInventary)
				{
					VDP_ReplacementPartialArea(22);
					displayItemToInventory(LEVEL_X, LEVEL_Y, LEVEL_HEIGHT);
					g_RefreshInventary = FALSE;
				}
			}
		}

		if (g_GameFrame % 2 == 0)
		{
			g_DangerCounter++;

			updateGenericEnemy(&g_Skeletor[0], g_Levels[g_CurrRoomIdx].MyEnemyType.SkeletonNumber, FIRST_ID_SKELETOR);
			updateGenericEnemy(&g_Ghost[0], g_Levels[g_CurrRoomIdx].MyEnemyType.GhostNumber, FIRST_ID_GHOST);
			updateGenericEnemy(&g_Spider[0], g_Levels[g_CurrRoomIdx].MyEnemyType.SpiderNumber, FIRST_ID_SPIDER);
			updateGenericEnemy(&g_Bat[0], g_Levels[g_CurrRoomIdx].MyEnemyType.BatNumber, FIRST_ID_BAT);
			updateGenericEnemy(&g_platformH[0], g_Levels[g_CurrRoomIdx].MyEnemyType.SliderNumberH, FIRST_ID_SLIDE_H);
			updateGenericEnemy(&g_platformV[0], g_Levels[g_CurrRoomIdx].MyEnemyType.SliderNumberV, FIRST_ID_SLIDE_V);

			physicsCollisionPlayerAndGenericEnemy(&g_Player, &g_Skeletor[0], g_Levels[g_CurrRoomIdx].MyEnemyType.SkeletonNumber);
			physicsCollisionPlayerAndGenericEnemy(&g_Player, &g_Ghost[0], g_Levels[g_CurrRoomIdx].MyEnemyType.GhostNumber);
			physicsCollisionPlayerAndGenericEnemy(&g_Player, &g_Spider[0], g_Levels[g_CurrRoomIdx].MyEnemyType.SpiderNumber);
			physicsCollisionPlayerAndGenericEnemy(&g_Player, &g_Bat[0], g_Levels[g_CurrRoomIdx].MyEnemyType.BatNumber);
		}

		return TRUE;
	}

	bool State_Preset()
	{
		restoreLevel();

		initCharacter(&g_Player, 0);
		g_GameOverPending = FALSE;

		initInventory();
		initLife();
		initPlayers(); // Stato iniziale del secondo giocatore (usato solo in modalita' 2 giocatori)

		g_Player.Life = MAX_LIVES;
		g_TurnSwitchPending = FALSE;
		g_LevelPrev = 0;

		if (g_PlayerCount == 2)
		{
			// Schermata "PLAYER 1" prima di iniziare
			drawPlayerTurn(1);

			for (u8 i = 0; i < PLAYER_TURN_FRAMES; i++)
				WaitVBlank();
		}

		drawLevel(0);

		Game_SetState(State_Game);

		return TRUE;
	}

	// Tasti della schermata di Game Over
	static bool IsSpacePressed() { return IS_KEY_PRESSED(Keyboard_Read(8), KEY_SPACE); }
	static bool IsEscPressed()   { return IS_KEY_PRESSED(Keyboard_Read(7), KEY_ESC); }

	bool State_GameOver()
	{
		u8 room = g_CurrRoomIdx; // Stanza in cui il giocatore e' morto (per il continue)
		(void)room;

		// Modalita' 2 giocatori: se l'altro giocatore ha ancora vite gli si passa il turno
		g_TurnSwitchPending = FALSE;
		bool canPass = FALSE;
		if (g_PlayerCount == 2)
			canPass = otherPlayerAlive();

		drawLevel(GAME_OVER); // drawLevel fa partire anche la musica del game over

		u8 playerNum = (g_PlayerCount == 2) ? (u8)(g_CurrentPlayer + 1) : 0;
		// Il punteggio va registrato ora: con il continue si azzera
		if (recordScore(playerNum, g_Player.Score))
			drawLevel(GAME_OVER); // Nuovo record: si torna alla schermata di Game Over
		drawGameOverOptions(playerNum, canPass, ENABLE_CONTINUE);

		// Attende il rilascio dello SPAZIO (puo' essere ancora premuto per un salto)
		while (IsSpacePressed())
			HW_WaitInterrupt();

		// SPAZIO = continua (solo con ENABLE_CONTINUE), ESC = passa il turno / menu principale
		for (;;)
		{
			bool space = IsSpacePressed();
			bool esc = IsEscPressed();
#if ENABLE_CONTINUE
			if (space)
			{
				// Continue: si riparte dalla stanza della morte con tutte le vite
				playEffect(SFX_SELECT);
				initLife();
				g_Player.Life = MAX_LIVES;
				g_Player.Score = 0;
				g_GameOverPending = FALSE;
				g_PlayerDiedFromFall = FALSE;
				Game_SetState(State_Game);
				if (canPass)
				{
					g_CurrRoomIdx = room;
					g_TurnSwitchPending = TRUE;
				}
				else
				{
					drawLevel(room);
				}
				return TRUE;
			}
#else
			esc |= space; // Senza continue SPAZIO ed ESC fanno la stessa cosa
#endif
			if (esc)
			{
				if (canPass)
				{
					// Il giocatore abbandona (resta senza vite): continua solo l'altro
					playEffect(SFX_SELECT);
					g_Player.Score = 0; // Gia' registrato in classifica
					g_GameOverPending = FALSE;
					g_PlayerDiedFromFall = FALSE;
					g_CurrRoomIdx = room;
					g_TurnSwitchPending = TRUE;
					Game_SetState(State_Game);
					return TRUE;
				}
				break;
			}
			HW_WaitInterrupt();
		}

		Game_SetState(State_SelectDifficulty); // Torna al menu iniziale

		return TRUE;
	}

	bool State_GameWinner()
	{
		drawLevel(27);

		// Attende la pressione del solo tasto SPAZIO (riga 8 = 254)
		while (Keyboard_Read(8) != 254)
			HW_WaitInterrupt();

		// Registrazione dei punteggi (in 2 giocatori anche quello del giocatore in attesa)
		u16 otherScore = 0;
		if (g_PlayerCount == 2)
			otherScore = otherPlayerScore();
		recordScore((g_PlayerCount == 2) ? (u8)(g_CurrentPlayer + 1) : 0, g_Player.Score);
		if (g_PlayerCount == 2)
			recordScore((u8)(2 - g_CurrentPlayer), otherScore);

		Game_SetState(State_SelectDifficulty); // Torna al menu iniziale

		return TRUE;
	}

	//=========================================================================
	// MAIN
	//=========================================================================
	static void VSyncCallback()
	{
		VSyncCallbackBanck();
		Audio_Update();
	}

	// Strumento di debug (harness headless): disegna le stanze una alla volta,
	// senza far girare la partita. La stanza da mostrare arriva da g_ViewerRoom.
	volatile u8 g_ViewerRoom = 0;

	void CastleRoomViewer()
	{
		ResetGlobals();
		VDP_ClearVRAM();
		V9_Reset();
		PSG_Reset();
		Audio_Init();
		HW_SetInterruptHandler(VSyncCallback);

		State_Initialize();
		restoreLevel();
		initCharacter(&g_Player, 0);
		initInventory();
		initLife();
		g_Player.Life = MAX_LIVES;
		g_LevelPrev = 0;

		u8 shown = 0xFF;
		for (;;)
		{
			if (g_ViewerRoom != shown)
			{
				shown = g_ViewerRoom;
				drawLevel(shown);
			}
			WaitVBlank();
		}
	}

	void CastleMain()
	{
		ResetGlobals();
		VDP_ClearVRAM();
		V9_Reset();
		PSG_Reset();

		Audio_Init();
		Audio_PlaySong(MUS_TITLE);

		HW_SetInterruptHandler(VSyncCallback);

		Game_SetState(State_Initialize);

		// Game_MainLoop (GAME_USE_VSYNC = FALSE): solo aggiornamento degli stati
		for (;;)
			Game_UpdateState();
	}
}
