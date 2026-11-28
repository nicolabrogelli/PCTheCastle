// =============================================================================
//  THE CASTLE - port PC
//  Port di MSXgl/engine/src/game_pawn.c (stessa logica, stessa aritmetica a 8 bit)
// =============================================================================
#include "CastlePawn.h"
#include "CastleHardware.h"

#include <cstring>

namespace Castle
{
	// Configurazione del gioco (msxgl_config.h)
	constexpr u8 GET_BOUND_X = 16;
	constexpr u8 GET_BOUND_Y = 16;
	constexpr u8 GAMEPAWN_BORDER_MIN_Y = 0;
	constexpr u8 GAMEPAWN_BORDER_MAX_Y = 184;
	constexpr u8 GAMEPAWN_TILEMAP_WIDTH = 32;

	static inline u8 GAMEPAWN_GET_TILE(u8 x, u8 y)
	{
		return VDP_Peek_16K((u16)(g_ScreenLayoutLow + (y * GAMEPAWN_TILEMAP_WIDTH) + x));
	}

	u8 g_Game_CellX;
	u8 g_Game_CellY;

	void GamePawn_Initialize(Game_Pawn* pawn, const Game_Sprite* sprtList, u8 sprtNum, u8 sprtID, const Game_Action* actList)
	{
		(void)sprtID;
		std::memset(pawn, 0, sizeof(Game_Pawn));
		pawn->SpriteList = sprtList;
		pawn->SpriteNum = sprtNum;
		pawn->ActionList = actList;

		GamePawn_SetAction(pawn, 0);

		// GamePawnSprite_Initialize (modo sprite MSX1)
		for (u8 i = 0; i < sprtNum; i++)
		{
			u8 color = sprtList[i].Color;
			if (sprtList[i].Flag & PAWN_SPRITE_OR)
				color |= 0x40; // VDP_SPRITE_CC
			VDP_SetSpriteColorSM1(sprtList[i].SpriteID, color);
		}
	}

	void GamePawn_SetPosition(Game_Pawn* pawn, u8 x, u8 y)
	{
		pawn->PositionX = x;
		pawn->PositionY = y;
		pawn->MoveX = 0;
		pawn->MoveY = 0;
		pawn->Update |= PAWN_UPDATE_POSITION;
	}

	void GamePawn_SetAction(Game_Pawn* pawn, u8 id)
	{
		if (pawn->ActionId != id)
		{
			pawn->ActionId = id;
			pawn->AnimTimer = 0;
			pawn->AnimStep = 0;
			pawn->Update |= PAWN_UPDATE_PATTERN;
		}
	}

	// Controlla le colonne di collisione in basso (25% e 75% del bound).
	// Restituisce TRUE (e la tile) alla prima tile solida.
	static bool CheckDownCells(Game_Pawn* p, u8 targetX, u8& tileOut)
	{
		u8 lastCell = 0xFF;
		const u8 offsets[2] = { (u8)(GET_BOUND_X / 4), (u8)(GET_BOUND_X - (GET_BOUND_X / 4)) };
		for (u8 o : offsets)
		{
			g_Game_CellX = (u8)((targetX + o) / 8);
			if (g_Game_CellX != lastCell)
			{
				lastCell = g_Game_CellX;
				u8 tile = GAMEPAWN_GET_TILE(g_Game_CellX, g_Game_CellY);
				tileOut = tile;
				if (p->CollisionCB(tile))
					return true;
			}
		}
		return false;
	}

	void GamePawn_Update(Game_Pawn* pawn)
	{
		Game_Pawn* p = pawn;

		if (p->Update & PAWN_UPDATE_DISABLE)
			return;

		const Game_Action* act = &p->ActionList[p->ActionId];

		// Fine del passo di animazione corrente
		if (p->AnimTimer >= act->FrameList[p->AnimStep].Duration)
		{
			p->AnimTimer = 0;
			p->AnimStep++;
			p->Update |= PAWN_UPDATE_PATTERN;
		}

		// Fine dell'ultimo passo
		if (p->AnimStep >= act->FrameNum)
		{
			if (act->Loop)
			{
				p->AnimTimer = 0;
				p->AnimStep = 0;
				p->Update |= PAWN_UPDATE_PATTERN;
			}
			else
			{
				GamePawn_SetAction(p, 0);
				return;
			}
		}

		const Game_Frame* frame = &act->FrameList[p->AnimStep];
		if (frame->Event != nullptr)
			frame->Event();

		p->AnimFrame = frame->Id;
		p->AnimTimer++;
		p->Counter++;

		if (p->Update & PAWN_UPDATE_COLLISION)
		{
			u8 targetX = (u8)(p->PositionX + p->MoveX);
			u8 targetY = (u8)(p->PositionY + p->MoveY);

			//.................................................................
			// Movimento verticale - in basso (bordo DOWN: evento + blocco)
			if (p->MoveY > 0)
			{
				if (targetY + GET_BOUND_Y >= GAMEPAWN_BORDER_MAX_Y)
				{
					p->PhysicsCB(PAWN_PHYSICS_BORDER_DOWN, 0);
					targetY = (u8)(GAMEPAWN_BORDER_MAX_Y - GET_BOUND_Y);
				}
				else
				{
					g_Game_CellY = (u8)((targetY + GET_BOUND_Y) / 8);
					g_Game_CellX = 0xFF;
					u8 tile = 0;
					if (CheckDownCells(p, targetX, tile))
					{
						p->PhysicsCB(PAWN_PHYSICS_COL_DOWN, tile);
						targetY = (u8)((g_Game_CellY * 8) - GET_BOUND_Y);
						goto skipVertical;
					}
				}
			}
			//.................................................................
			// Movimento verticale - in alto (bordo UP: solo blocco)
			else if (p->MoveY < 0)
			{
				if (targetY > p->PositionY)
				{
					targetY = GAMEPAWN_BORDER_MIN_Y;
				}
				else
				{
					g_Game_CellX = (u8)((targetX + (GET_BOUND_X / 2)) / 8);
					g_Game_CellY = (u8)(targetY / 8);
					u8 tile = GAMEPAWN_GET_TILE(g_Game_CellX, g_Game_CellY);
					if (p->CollisionCB(tile))
					{
						p->PhysicsCB(PAWN_PHYSICS_COL_UP, tile);
						targetY = (u8)((g_Game_CellY * 8) + 8);
					}
				}
			}
			//.................................................................
			// Nessun movimento verticale - controllo del pavimento
			else
			{
				if (targetY + GET_BOUND_Y < GAMEPAWN_BORDER_MAX_Y)
				{
					u8 tile = 0;
					g_Game_CellY = (u8)((targetY + GET_BOUND_Y) / 8);
					g_Game_CellX = 0xFF;
					if (CheckDownCells(p, targetX, tile))
						goto skipVertical;
					p->PhysicsCB(PAWN_PHYSICS_FALL, tile);
				}
			}
		skipVertical:
			//.................................................................
			// Movimento orizzontale - a destra (bordo RIGHT: solo evento)
			if (p->MoveX > 0)
			{
				if ((u8)(targetX + GET_BOUND_X) < p->PositionX)
				{
					p->PhysicsCB(PAWN_PHYSICS_BORDER_RIGHT, 0);
				}
				else
				{
					g_Game_CellX = (u8)((targetX + GET_BOUND_X) / 8);
					g_Game_CellY = (u8)((targetY + (GET_BOUND_Y / 2)) / 8);
					u8 tile = GAMEPAWN_GET_TILE(g_Game_CellX, g_Game_CellY);
					if (p->CollisionCB(tile))
					{
						p->PhysicsCB(PAWN_PHYSICS_COL_RIGHT, tile);
						targetX = (u8)((g_Game_CellX * 8) - GET_BOUND_X);
					}
				}
			}
			//.................................................................
			// Movimento orizzontale - a sinistra (bordo LEFT: solo evento)
			else if (p->MoveX < 0)
			{
				if (targetX > p->PositionX)
				{
					p->PhysicsCB(PAWN_PHYSICS_BORDER_LEFT, 0);
				}
				else
				{
					g_Game_CellX = (u8)(targetX / 8);
					g_Game_CellY = (u8)((targetY + (GET_BOUND_Y / 2)) / 8);
					u8 tile = GAMEPAWN_GET_TILE(g_Game_CellX, g_Game_CellY);
					if (p->CollisionCB(tile))
					{
						p->PhysicsCB(PAWN_PHYSICS_COL_LEFT, tile);
						targetX = (u8)((g_Game_CellX * 8) + 8);
					}
				}
			}

			p->PositionX = targetX;
			p->PositionY = targetY;
			p->Update |= PAWN_UPDATE_POSITION;
			p->Update &= (u8)~PAWN_UPDATE_COLLISION;
		}
	}

	// Rendering sugli sprite del TMS (non visibili, ma tengono aggiornata la
	// tabella attributi in VRAM come sull'MSX)
	void GamePawn_Draw(Game_Pawn* pawn)
	{
		Game_Pawn* p = pawn;

		if ((p->Update & (PAWN_UPDATE_PATTERN | PAWN_UPDATE_POSITION)) == 0)
			return;
		if (p->Update & PAWN_UPDATE_DISABLE)
			return;

		for (u8 i = 0; i < p->SpriteNum; i++)
		{
			const Game_Sprite* s = &p->SpriteList[i];
			if (s->Flag & PAWN_SPRITE_EVEN)
			{
				if ((p->Counter & 1) != 0)
					continue;
				p->Update |= PAWN_UPDATE_PATTERN;
			}
			else if (s->Flag & PAWN_SPRITE_ODD)
			{
				if ((p->Counter & 1) == 0)
					continue;
				p->Update |= PAWN_UPDATE_PATTERN;
			}

			u16 dest = (u16)(g_SpriteAttributeLow + (s->SpriteID * 4));
			VDP_Poke_16K((u8)(p->PositionY + s->OffsetY - 1), dest);
			VDP_Poke_16K((u8)(p->PositionX + s->OffsetX), dest + 1);
			if (p->Update & PAWN_UPDATE_PATTERN)
				VDP_Poke_16K((u8)(p->AnimFrame + s->DataOffset), dest + 2);
		}

		p->Update &= (u8)~(PAWN_UPDATE_PATTERN | PAWN_UPDATE_POSITION);
	}

	void GamePawn_SetMovement(Game_Pawn* pawn, i8 dx, i8 dy)
	{
		pawn->MoveX = dx;
		pawn->MoveY = dy;
		pawn->Update |= PAWN_UPDATE_COLLISION;
	}

	void GamePawn_InitializePhysics(Game_Pawn* pawn, Game_PhysicsCB pcb, Game_CollisionCB ccb, u8 boundX, u8 boundY)
	{
		(void)boundX;
		(void)boundY;
		pawn->PhysicsCB = pcb;
		pawn->CollisionCB = ccb;
	}
}
