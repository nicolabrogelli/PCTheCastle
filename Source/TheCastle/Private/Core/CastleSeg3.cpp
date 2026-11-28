// =============================================================================
//  THE CASTLE - port PC
//  Ex segmento 3 (the-castel_s3_b1.c): inventario, vite, modalita' 2 giocatori
// =============================================================================
#include "CastleGame.h"

#include <cstring>

namespace Castle
{
	static const u8 MAX_ITEM_INVENTORY = 5;

	u8 g_Inventory[MAX_ITEM_INVENTORY] = { 0, 0, 0, 0, 0 };
	u8 g_Lives[MAX_LIVES] = { 0, 0, 0 };

	// Stato salvato del giocatore che non sta giocando (modalita' 2 giocatori)
	struct PlayerSlot
	{
		u16 Score;
		u8 Life;
		u8 Room;
		u8 LevelPrev;
		u8 Inventory[MAX_ITEM_INVENTORY];
		u8 Lives[MAX_LIVES];
		ObjectItem Items[NUM_LEVELS][10]; // Oggetti gia' raccolti / porte aperte in ogni stanza
	};

	PlayerSlot g_OtherPlayer;
	u8 g_CurrentPlayer = 0;

	void Seg3_Reset()
	{
		std::memset(g_Inventory, 0, sizeof(g_Inventory));
		std::memset(g_Lives, 0, sizeof(g_Lives));
		std::memset(&g_OtherPlayer, 0, sizeof(g_OtherPlayer));
		g_CurrentPlayer = 0;
	}

	void initInventory()
	{
		std::memset(g_Inventory, EMPTY_ITEM, sizeof(g_Inventory));
	}

	bool addItemToInventory(u8 item, u8 levelX, u8 levelY, u8 levelHeight)
	{
		for (u8 i = 0; i < MAX_ITEM_INVENTORY; i++)
		{
			if (g_Inventory[i] == EMPTY_ITEM)
			{
				g_Inventory[i] = item;
				setTile((u8)((levelX * 8) + 8 + i * 16), (u8)((u8)((levelHeight * 8) - 16) + levelY * 8), item);
				return TRUE;
			}
		}
		return FALSE;
	}

	bool removeItemFromInventory(u8 item, u8 levelX, u8 levelY, u8 levelHeight)
	{
		for (u8 i = 0; i < MAX_ITEM_INVENTORY; i++)
		{
			if (g_Inventory[i] == item)
			{
				g_Inventory[i] = EMPTY_ITEM;
				setTile((u8)((levelX * 8) + 8 + i * 16), (u8)((u8)((levelHeight * 8) - 16) + levelY * 8), 0);
				return TRUE;
			}
		}
		return FALSE;
	}

	void displayItemToInventory(u8 levelX, u8 levelY, u8 levelHeight)
	{
		for (u8 i = 0; i < MAX_ITEM_INVENTORY; i++)
			setTile((u8)((levelX * 8) + 8 + i * 16), (u8)((u8)((levelHeight * 8) - 16) + levelY * 8), g_Inventory[i]);
	}

	bool hasItemInInventory(u8 item)
	{
		for (u8 i = 0; i < MAX_ITEM_INVENTORY; i++)
		{
			if (g_Inventory[i] == item)
				return TRUE;
		}
		return FALSE;
	}

	void takeActionWithCheck(u8 x, u8 y, u8 tile, u8 checkTile, u8 newTile)
	{
		bool ckTile = hasItemInInventory(checkTile);
		if (!ckTile)
			replaceAndRemoveItem(x, y, tile, newTile);
	}

	void replaceAndRemoveItem(u8 x, u8 y, u8 tile, u8 tileMask)
	{
		ItemsTakenForLevel(x, y, tileMask, 1);
		g_CountItem++;

		setTile(x, y, EMPTY_ITEM);

		addItemToInventory(tile, LEVEL_X, LEVEL_Y, LEVEL_HEIGHT);
	}

	//-------------------------------------------------------------------------

	void initLife()
	{
		std::memset(g_Lives, TILE_HEART, sizeof(g_Lives));
	}

	bool removeLife()
	{
		for (i8 i = MAX_LIVES - 1; i >= 0; i--)
		{
			if (g_Lives[i] == TILE_HEART)
			{
				g_Lives[i] = EMPTY_ITEM;
				setTile((u8)(BASE_X_LIFE + i * OFFSET_X_LIFE), (u8)(4), 0);
				return (i > 0);
			}
		}
		return FALSE;
	}

	void displayLife()
	{
		for (u8 i = 0; i < MAX_LIVES; i++)
			setTile((u8)(BASE_X_LIFE + i * OFFSET_X_LIFE), (u8)(4), g_Lives[i]);
	}

	bool addLife()
	{
		for (u8 i = 0; i < MAX_LIVES; i++)
		{
			if (g_Lives[i] == EMPTY_ITEM)
			{
				g_Lives[i] = TILE_HEART;
				setTile((u8)(BASE_X_LIFE + i * OFFSET_X_LIFE), (u8)(4), TILE_HEART);
				return TRUE;
			}
		}
		return FALSE;
	}

	bool hasLives()
	{
		for (u8 i = 0; i < MAX_LIVES; i++)
		{
			if (g_Lives[i] == TILE_HEART)
				return TRUE;
		}
		return FALSE;
	}

	bool isDanger(u8 x, u8 y)
	{
		bool isRemove = FALSE;

		switch (getTile(x, y))
		{
		case TILE_SKULL:
		case TILE_BONE:
		case TILE_DANGER1:
		case TILE_DANGER2:
		case TILE_DANGER3:
		case TILE_DANGER4:
		case TILE_LAVA:
			isRemove = removeLife();
			if (isRemove == TRUE)
			{
				displayLife();
				playerDeathAnimation();
				drawLevel(g_CurrRoomIdx); // Inizia nuovamente dalla stanza in cui siamo
			}
			else
			{
				playerDeathGameOver();
			}
			return TRUE;
		default:
			return FALSE;
		}
	}

	bool handleUnderwater(u8 PositionX, u8 PositionY)
	{
		if (isUnderTheWater(PositionX, PositionY))
		{
			if (g_IsUnderWater && (g_SecondCounter - g_DelayRemoveLife) > 3)
			{
				bool isRemove = removeLife();
				if (isRemove)
				{
					displayLife();
					g_IsUnderWater = FALSE;
					if (g_PlayerCount == 2)
						g_TurnSwitchPending = TRUE; // Vita persa: il turno passa all'altro giocatore
					return true;
				}
				else
				{
					Game_SetState(State_GameOver);
					return false;
				}
			}
			else if (!g_IsUnderWater)
			{
				g_DelayRemoveLife = g_SecondCounter;
				g_IsUnderWater = TRUE;
			}
		}
		else
		{
			g_IsUnderWater = FALSE;
			g_DelayRemoveLife = 0;
		}

		return false;
	}

	//-------------------------------------------------------------------------
	// MODALITA' 2 GIOCATORI (turni alternati)
	//-------------------------------------------------------------------------

	void initPlayers()
	{
		std::memset(&g_OtherPlayer, 0, sizeof(g_OtherPlayer));
		g_OtherPlayer.Life = MAX_LIVES;
		std::memset(g_OtherPlayer.Lives, TILE_HEART, MAX_LIVES);
		g_CurrentPlayer = 0;
	}

	bool otherPlayerAlive()
	{
		for (u8 i = 0; i < MAX_LIVES; i++)
		{
			if (g_OtherPlayer.Lives[i] == TILE_HEART)
				return TRUE;
		}
		return FALSE;
	}

	static void swapBytes(u8* a, u8* b, u16 size)
	{
		while (size--)
		{
			u8 t = *a;
			*a++ = *b;
			*b++ = t;
		}
	}

	void swapPlayers()
	{
		u16 score = g_Player.Score;
		u8 life = g_Player.Life;
		u8 room = g_CurrRoomIdx;
		u8 levelPrev = g_LevelPrev;

		g_Player.Score = g_OtherPlayer.Score;
		g_Player.Life = g_OtherPlayer.Life;
		g_CurrRoomIdx = g_OtherPlayer.Room;
		g_LevelPrev = g_OtherPlayer.LevelPrev;

		g_OtherPlayer.Score = score;
		g_OtherPlayer.Life = life;
		g_OtherPlayer.Room = room;
		g_OtherPlayer.LevelPrev = levelPrev;

		swapBytes(g_Inventory, g_OtherPlayer.Inventory, MAX_ITEM_INVENTORY);
		swapBytes(g_Lives, g_OtherPlayer.Lives, MAX_LIVES);

		for (u8 level = 0; level < NUM_LEVELS; level++)
			swapBytes((u8*)g_Levels[level].MyItems, (u8*)g_OtherPlayer.Items[level], sizeof(g_OtherPlayer.Items[0]));

		// Il nuovo giocatore parte da fermo
		g_Player.bInAir = FALSE;
		g_Player.VelocityY = 0;
		g_Player.FallStartY = 0;
		g_IsUnderWater = FALSE;
		g_DelayRemoveLife = 0;

		g_CurrentPlayer ^= 1;
	}

	u16 otherPlayerScore()
	{
		return g_OtherPlayer.Score;
	}
}
