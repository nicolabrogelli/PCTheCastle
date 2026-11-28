// =============================================================================
//  THE CASTLE - port PC
//  Port del modulo "game_pawn" di MSXgl con la configurazione del gioco
//  (msxgl_config.h): bound 16x16, collisioni in basso al 25% e 75%, bordi
//  DOWN/RIGHT/LEFT che generano eventi, UP/DOWN bloccanti, MAX_Y = 184,
//  mappa delle tile letta dalla VRAM del TMS.
// =============================================================================
#pragma once

#include "CastleTypes.h"

namespace Castle
{
	// Flag del layer
	constexpr u8 PAWN_SPRITE_EVEN = 0x01;
	constexpr u8 PAWN_SPRITE_ODD  = 0x02;
	constexpr u8 PAWN_SPRITE_OR   = 0x04;

	// Flag di aggiornamento
	constexpr u8 PAWN_UPDATE_POSITION  = 0x01;
	constexpr u8 PAWN_UPDATE_PATTERN   = 0x02;
	constexpr u8 PAWN_UPDATE_COLLISION = 0x04;
	constexpr u8 PAWN_UPDATE_DISABLE   = 0x80;

	// Eventi fisici
	enum PAWN_PHYSICS_EVENT
	{
		PAWN_PHYSICS_BORDER_DOWN = 0,
		PAWN_PHYSICS_BORDER_UP,
		PAWN_PHYSICS_BORDER_RIGHT,
		PAWN_PHYSICS_BORDER_LEFT,
		PAWN_PHYSICS_COL_DOWN,
		PAWN_PHYSICS_COL_UP,
		PAWN_PHYSICS_COL_RIGHT,
		PAWN_PHYSICS_COL_LEFT,
		PAWN_PHYSICS_FALL,
	};

	typedef void (*Game_EventCB)();
	typedef void (*Game_PhysicsCB)(u8 event, u8 tile);
	typedef bool (*Game_CollisionCB)(u8 tile);

	struct Game_Sprite
	{
		u8 SpriteID;
		i8 OffsetX;
		i8 OffsetY;
		u8 DataOffset;
		u8 Color;
		u8 Flag;
	};

	struct Game_Frame
	{
		u8 Id;
		u8 Duration;
		Game_EventCB Event;
	};

	struct Game_Action
	{
		const Game_Frame* FrameList;
		u8 FrameNum;
		bool Loop;
		bool Interrupt;
	};

	struct Game_Pawn
	{
		const Game_Sprite* SpriteList;
		u8 SpriteNum;
		const Game_Action* ActionList;
		u8 PositionX;
		u8 PositionY;
		u8 ActionId;
		u8 AnimFrame;
		u8 AnimStep;
		u8 AnimTimer;
		u8 Update;
		u8 Counter;
		i8 MoveX;
		i8 MoveY;
		u8 PhysicsState;
		Game_PhysicsCB PhysicsCB;
		Game_CollisionCB CollisionCB;
	};

	void GamePawn_Initialize(Game_Pawn* pawn, const Game_Sprite* sprtList, u8 sprtNum, u8 sprtID, const Game_Action* actList);
	void GamePawn_SetPosition(Game_Pawn* pawn, u8 x, u8 y);
	void GamePawn_SetAction(Game_Pawn* pawn, u8 id);
	void GamePawn_Update(Game_Pawn* pawn);
	void GamePawn_Draw(Game_Pawn* pawn);
	void GamePawn_SetMovement(Game_Pawn* pawn, i8 dx, i8 dy);
	void GamePawn_InitializePhysics(Game_Pawn* pawn, Game_PhysicsCB pcb, Game_CollisionCB ccb, u8 boundX, u8 boundY);
}
