// =============================================================================
//  THE CASTLE - port PC
//  Dichiarazioni condivise dal codice di gioco: equivalente di the-castel.h,
//  tiles_defs.h, level_defs.h, character.h, enemy.h, v9_api.h, audio_api.h
//  e degli "extern" sparsi tra i segmenti del progetto MSX.
//
//  Il banking della ROM (SetActiveSegment / SET_BANK_SEGMENT) non serve piu':
//  tutte le funzioni sono raggiungibili direttamente.
// =============================================================================
#pragma once

#include "CastleTypes.h"
#include "CastleHardware.h"
#include "CastlePawn.h"

namespace Castle
{
	//=========================================================================
	// the-castel.h
	//=========================================================================
	constexpr u8 EMPTY_ITEM = 0;
	constexpr u8 BASE_X_LIFE = 190;
	constexpr u8 OFFSET_X_LIFE = 8;
	constexpr u8 TILE_EMPTY = 0;
	constexpr u8 TIME_TO_DEATH = 60;

	constexpr u8 MAX_ENEMY = 3;
	constexpr u8 MAX_GHOST = 3;
	constexpr u8 MAX_SPIDER = 3;
	constexpr u8 MAX_BAT = 3;
	constexpr u8 MAX_SLIDING_PLATFORM = 3;

	constexpr u8 ADDRESS_SPIDER   = 192;
	constexpr u8 ADDRESS_SHELETOR = 196;
	constexpr u8 ADDRESS_GHOST    = 200;
	constexpr u8 ADDRESS_BAT      = 204;
	constexpr u8 ADDRESS_PLATFORM = 208;

	constexpr u8 FIRST_ID_SKELETOR = 6;
	constexpr u8 FIRST_ID_GHOST    = 9;
	constexpr u8 FIRST_ID_SPIDER   = 12;
	constexpr u8 FIRST_ID_BAT      = 15;
	constexpr u8 FIRST_ID_SLIDE_H  = 18;
	constexpr u8 FIRST_ID_SLIDE_V  = 21;

	constexpr u8 MAX_LIVES = 3;
	constexpr u8 IMMUNITY = 50;
	constexpr u8 LAST_LEVEL = 25;
	constexpr u8 START_GAME = 0;
	constexpr u8 GAME_OVER = LAST_LEVEL + 1;
	constexpr u8 GAME_WINNER = 27;
	constexpr u8 MAX_CACHE_OBJECT = 5;
	constexpr u8 NUM_LEVELS = 28;

	constexpr i8 FORCE = 15;
	constexpr i8 GRAVITY = 1;

	constexpr u8 FALL_DEAD = 40;
	constexpr u16 LEVEL_SIZE = 32 * 24;
	constexpr u8 LEVEL_WIDTH = 32;
	constexpr u8 LEVEL_HEIGHT = 24;
	constexpr u8 LEVEL_X = 0;
	constexpr u8 LEVEL_Y = 0;

	// Frame (pattern TMS) del giocatore
	constexpr u8 MOVE_PLAYER_FRAME_3 = 3 * 16;
	constexpr u8 MOVE_PLAYER_FRAME_7 = 7 * 16;
	constexpr u8 FALL_PLAYER_FRAME_6 = 6 * 16;
	constexpr u8 JUMP_PLAYER_FRAME_5 = 5 * 16;
	constexpr u8 IDLE_PLAYER_FRAME_4 = 4 * 16;
	constexpr u8 IDLE_PLAYER_FRAME_2 = 2 * 16;

	// Colori MSX (solo per gli sprite TMS, non visibili)
	constexpr u8 COLOR_DARK_RED = 6;
	constexpr u8 COLOR_CYAN = 7;
	constexpr u8 COLOR_LIGHT_RED = 9;
	constexpr u8 COLOR_DARK_YELLOW = 10;
	constexpr u8 COLOR_MAGENTA = 13;
	constexpr u8 COLOR_WHITE = 15;

	//=========================================================================
	// tiles_defs.h (solo le tile usate dalla logica)
	//=========================================================================
	constexpr u8 TILE_LAVA = 64;
	constexpr u8 TILE_MASK_DOOR1 = 65;
	constexpr u8 TILE_MASK_DOOR2 = 66;
	constexpr u8 TILE_MASK_DOOR3 = 67;
	constexpr u8 TILE_DOOR0 = 68;
	constexpr u8 TILE_DOOR1 = 69;
	constexpr u8 TILE_DOOR2 = 70;
	constexpr u8 TILE_DOOR_PREV = 71;
	constexpr u8 TILE_DOOR3 = 74;
	constexpr u8 TILE_DOOR_NEXT = 78;
	constexpr u8 TILE_HEART = 79;
	constexpr u8 TILE_WATER = 80;
	constexpr u8 TILE_UP_DOOR = 81;
	constexpr u8 TILE_DOWN_DOOR = 82;
	constexpr u8 TILE_TIME_UP = 83;
	constexpr u8 TILE_AMPHORA = 95;
	constexpr u8 TILE_KEY1 = 96;
	constexpr u8 TILE_KEY2 = 97;
	constexpr u8 TILE_KEY3 = 98;
	constexpr u8 TILE_MONEY = 99;
	constexpr u8 TILE_CRUCIFIX = 104;
	constexpr u8 TILE_DANGER1 = 105;
	constexpr u8 TILE_DANGER2 = 106;
	constexpr u8 TILE_DANGER3 = 107;
	constexpr u8 TILE_DANGER4 = 108;
	constexpr u8 TILE_GOLD_CUP = 113;
	constexpr u8 TILE_SKULL = 114;
	constexpr u8 TILE_BONE = 115;
	constexpr u8 TILE_STAR_POS_ENEMY = 124;
	constexpr u8 TILE_START_POS = 127;
	constexpr u8 TILE_POS_GHOST = 128;
	constexpr u8 TILE_POS_SPIDER = 129;
	constexpr u8 TILE_POS_BAT = 130;
	constexpr u8 TILE_POS_PLATFORM_O = 132;
	constexpr u8 TILE_POS_PLATFORM_V = 133;
	constexpr u8 TILE_BACK_POS_PLYER = 134;
	constexpr u8 TILE_BACK_POS_PLY_PLATFOTM = 135;
	constexpr u8 TILE_MASK_HEART = 187;
	constexpr u8 TILE_MASK_AMPHORA = 188;
	constexpr u8 TILE_MASK_KEY1 = 189;
	constexpr u8 TILE_MASK_KEY2 = 190;
	constexpr u8 TILE_MASK_KEY3 = 191;
	constexpr u8 TILE_MASK_MONEY = 192;

	//=========================================================================
	// character.h / enemy.h
	//=========================================================================
	struct Character
	{
		bool bMoving;
		bool bInAir;
		i8 VelocityY;
		i8 DX;
		i8 DY;
		u8 Input;
		u16 Score;
		u8 Life;
		Game_Pawn Pawn;
		i16 FallStartY;
		u8 FallDamageThreshold;
	};

	struct CharacterEnemy
	{
		u8 X;
		u8 Y;
		i8 VelocityY;
		u8 State;            // 1 = visibile, 0 = invisibile
		i16 Direction;       // 1 = destra/giu', -1 = sinistra/su
		const c8* TypeEnemy;
		u8 SpriteId;
		u8 MoveHV;           // 0 = orizzontale, 1 = verticale
	};

	enum INPUT_ACTION
	{
		INPUT_RIGHT = 0b00000001,
		INPUT_LEFT  = 0b00000010,
		INPUT_JUMP  = 0b00000100,
		INPUT_GET   = 0b00001000,
	};

	//=========================================================================
	// level_defs.h
	//=========================================================================
	struct ObjectItem
	{
		u8 x;
		u8 y;
		u8 visible;
		u8 tile;
	};

	struct EnemyType
	{
		u8 SkeletonNumber;
		u8 GhostNumber;
		u8 SpiderNumber;
		u8 BatNumber;
		u8 SliderNumberH;
		u8 SliderNumberV;
	};

	struct DoorLevelDef
	{
		u8 NextDoorLevel;
		u8 PrevDoorLevel;
		u8 UpDoorLevel;
		u8 DownDoorLevel;
	};

	struct LevelDefinition
	{
		const u8* Layout;
		const c8* Name;
		DoorLevelDef DoorLevel;
		EnemyType MyEnemyType;
		ObjectItem MyItems[10];
		u8 ColorLevel;
	};

	extern LevelDefinition g_Levels[];
	extern const u8 g_LevelCount;
	void restoreLevel();

	//=========================================================================
	// Stato del gioco (the-castel.c)
	//=========================================================================
	typedef bool (*GameState)();
	void Game_SetState(GameState newState);

	extern Character g_Player;
	extern u8 g_CurrRoomIdx;
	extern u8 g_CountItem;
	extern bool g_IsUnderWater;
	extern u8 g_DelayRemoveLife;
	extern u8 g_SecondCounter;
	extern u8 g_LevelPrev;
	extern u8 g_PlayerCount;
	extern bool g_TurnSwitchPending;
	extern u8 g_TimetoDeath;
	extern bool g_RefreshInventary;
	extern u8 g_GameFrame;
	extern u8 g_Frame;
	extern u8 g_CurrentPlayer;

	bool State_Initialize();
	bool State_Game();
	bool State_GameOver();
	bool State_Preset();
	bool State_SelectDifficulty();
	bool State_GameWinner();

	bool physicsCollisionEnemy(u8 x, u8 y);
	bool isUnderTheWater(u8 x, u8 y);
	void ItemsTakenForLevel(u8 x, u8 y, u8 tile, u8 visible);
	void playEffect(u8 idEffect);
	void drawLevel(u8 levelIdx);
	void playerDeathAnimation();
	void playerDeathGameOver();
	void CastleMain();
	void CastleRoomViewer();        // Debug: solo disegno delle stanze
	extern volatile u8 g_ViewerRoom;

	//=========================================================================
	// tiles.c
	//=========================================================================
	u8 getTile(u8 x, u8 y);
	void setTile(u8 x, u8 y, u8 tile);
	void setTileByTileCoord(u8 x, u8 y, u8 tile);

	//=========================================================================
	// Segmento 3 - inventario, vite, 2 giocatori
	//=========================================================================
	void initInventory();
	bool addItemToInventory(u8 item, u8 levelX, u8 levelY, u8 levelHeight);
	bool removeItemFromInventory(u8 item, u8 levelX, u8 levelY, u8 levelHeight);
	void displayItemToInventory(u8 levelX, u8 levelY, u8 levelHeight);
	bool hasItemInInventory(u8 item);
	void takeActionWithCheck(u8 x, u8 y, u8 tile, u8 checkTile, u8 newTile);
	void replaceAndRemoveItem(u8 x, u8 y, u8 tile, u8 tileMask);
	void initLife();
	bool removeLife();
	void displayLife();
	bool addLife();
	bool hasLives();
	bool isDanger(u8 x, u8 y);
	bool handleUnderwater(u8 PositionX, u8 PositionY);
	void initPlayers();
	bool otherPlayerAlive();
	void swapPlayers();
	u16 otherPlayerScore();
	void Seg3_Reset();

	//=========================================================================
	// Segmento 4 - HUD, nemici, input, VBlank
	//=========================================================================
	extern bool g_VBlank;
	void drawMessageWithTimer(u8 x1, u8 y1, u8 x2, u8 y2, const c8* messaggio, const c8* format, i16 value);
	void updateScore(u16 score);
	void messageInGame(const c8* message);
	void setColorTiles();
	bool isOnPlatform(u8* X, u8* Y, u8 slideCount, CharacterEnemy* platform);
	void updateGenericEnemy(CharacterEnemy* genericEnemy, u8 enemyNumber, u8 idFirstSprite);
	void hideSprite(u8 count, u8 maxElement, u8 baseSprite);
	bool collisionCheck(i8 dx, i8 dy);
	void VSyncCallbackBanck();
	void WaitVBlank();
	void deathAnimationLoop();
	void readInputControl(Character* player);
	u8 positionGenericEnemy(u8 TILE_POS_GENERIC_ENEMY, u8 enemyCount, CharacterEnemy* enemy,
		u8 idxSprite, u8 baseSprite, u8 riga, u8 colonna, u8 levelIdx, const c8* Name, u8 moveHV);
	bool handleItemCollection(u8 x, u8 y1, u8 y2);
	void Seg4_Reset();

	//=========================================================================
	// Segmento 7 - menu, classifica, schermate
	//=========================================================================
	void InizializeFont();
	void initHiScores();
	u8 runTitleScreen(u8 players, u8 difficulty);
	bool recordScore(u8 player, u16 score);
	void drawPlayerTurn(u8 player);
	void drawGameOverOptions(u8 player, bool canPass, bool canContinue);
	void menuWaitFrame();

	//=========================================================================
	// Segmento 8 - player audio PSG (audio_api.h / audio_ids.h)
	//=========================================================================
	constexpr u8 MUS_TITLE = 0;
	constexpr u8 MUS_GAMEOVER = 1;
	constexpr u8 MUS_WINNER = 2;
	constexpr u8 MUS_INGAME = 3;

	constexpr u8 SFX_ITEM = 0;
	constexpr u8 SFX_KEY = 1;
	constexpr u8 SFX_AMPHORA = 2;
	constexpr u8 SFX_DEATH = 3;
	constexpr u8 SFX_HURT = 4;
	constexpr u8 SFX_JUMP = 5;
	constexpr u8 SFX_SELECT = 6;

	void Audio_Init();
	void Audio_PlaySong(u8 id);
	void Audio_PauseMusic();
	void Audio_ResumeMusic();
	void Audio_PlaySFX(u8 id);
	void Audio_OnRoom(u8 levelIdx);
	void Audio_Update();

	//=========================================================================
	// Segmento 10 - driver V9990 (v9_api.h)
	//=========================================================================
	enum V9_OPERATION
	{
		V9OP_INIT = 0,
		V9OP_CELL,
		V9OP_SYNC_ROW,
		V9OP_BEGIN_DRAW,
		V9OP_END_DRAW,
		V9OP_LEVEL_COLOR,
		V9OP_SPR_SHOW,
		V9OP_SPR_POS,
		V9OP_SPR_HIDE,
		V9OP_PLAYER,
		V9OP_TICK,
		V9OP_DEATH,
	};
	u8 v9Call(u8 op, u8 a, u8 b, u8 c);

	//=========================================================================
	// Modulo Print di MSXgl (modo testo) e String_Format
	//=========================================================================
	void Print_SetPosition(u8 x, u8 y);
	void Print_DrawChar(c8 chr);
	void Print_DrawText(const c8* str);
	void String_FormatN(c8* buffer, size_t size, const c8* format, ...);
	template <size_t N, typename... Args>
	inline void String_Format(c8 (&buffer)[N], const c8* format, Args... args)
	{
		String_FormatN(buffer, N, format, args...);
	}
}
