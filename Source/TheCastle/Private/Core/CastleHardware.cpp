// =============================================================================
//  THE CASTLE - port PC
//  Hardware virtuale: VRAM TMS, V9990 P1, input, sincronizzazione VBlank
// =============================================================================
#include "CastleHardware.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <thread>

namespace Castle
{
	//=========================================================================
	// TMS9918
	//=========================================================================
	u8 g_TmsVram[0x4000];

	u8 VDP_Peek_16K(u16 addr)
	{
		return g_TmsVram[addr & 0x3FFF];
	}

	void VDP_Poke_16K(u8 value, u16 addr)
	{
		g_TmsVram[addr & 0x3FFF] = value;
	}

	void VDP_FillVRAM_16K(u8 value, u16 dest, u16 count)
	{
		for (u16 i = 0; i < count; i++)
			g_TmsVram[(dest + i) & 0x3FFF] = value;
	}

	void VDP_WriteVRAM_16K(const void* src, u16 dest, u16 count)
	{
		const u8* s = (const u8*)src;
		for (u16 i = 0; i < count; i++)
			g_TmsVram[(dest + i) & 0x3FFF] = s[i];
	}

	void VDP_ReadVRAM_16K(u16 src, u8* dest, u16 count)
	{
		for (u16 i = 0; i < count; i++)
			dest[i] = g_TmsVram[(src + i) & 0x3FFF];
	}

	void VDP_ClearVRAM()
	{
		std::memset(g_TmsVram, 0, sizeof(g_TmsVram));
	}

	void VDP_SetSpriteSM1(u8 index, u8 x, u8 y, u8 shape, u8 color)
	{
		u16 a = g_SpriteAttributeLow + index * 4;
		VDP_Poke_16K(y, a);
		VDP_Poke_16K(x, a + 1);
		VDP_Poke_16K(shape, a + 2);
		VDP_Poke_16K(color, a + 3);
	}

	void VDP_SetSpritePosition(u8 index, u8 x, u8 y)
	{
		u16 a = g_SpriteAttributeLow + index * 4;
		VDP_Poke_16K(y, a);
		VDP_Poke_16K(x, a + 1);
	}

	void VDP_SetSpriteColorSM1(u8 index, u8 color)
	{
		VDP_Poke_16K(color, g_SpriteAttributeLow + index * 4 + 3);
	}

	void VDP_HideSprite(u8 index)
	{
		VDP_Poke_16K(VDP_SPRITE_HIDE, g_SpriteAttributeLow + index * 4);
	}

	void VDP_HideAllSprites()
	{
		for (u8 i = 0; i < 32; i++)
			VDP_HideSprite(i);
	}

	//=========================================================================
	// V9990
	//=========================================================================
	V9State g_V9;

	void V9_Reset()
	{
		std::memset(&g_V9, 0, sizeof(g_V9));
		for (int i = 0; i < V9_SPRITE_COUNT; i++)
			g_V9.Spat[i].Info = V9_SPAT_INFO_DISABLE;
	}

	void V9_SetPaletteEntry(u8 index, const u8* rgb)
	{
		index &= 63;
		g_V9.Palette[index][0] = rgb[0] & 0x1F;
		g_V9.Palette[index][1] = rgb[1] & 0x1F;
		g_V9.Palette[index][2] = rgb[2] & 0x1F;
	}

	static inline u32 V9_ToBGRA(u8 index)
	{
		const u8* c = g_V9.Palette[index & 63];
		u32 r = (u32)((c[0] << 3) | (c[0] >> 2));
		u32 g = (u32)((c[1] << 3) | (c[1] >> 2));
		u32 b = (u32)((c[2] << 3) | (c[2] >> 2));
		return 0xFF000000u | (r << 16) | (g << 8) | b;
	}

	// Indice colore (0-15) di un pixel di un layer P1
	static inline u8 V9_LayerPixel(const u16* pnt, const u8* pgt, int x, int y, u16 scrollX, u16 scrollY)
	{
		int vx = (x + scrollX) & 511;
		int vy = (y + scrollY) & 511;
		int tile = pnt[(vy >> 3) * 64 + (vx >> 3)] & 0x1FFF;
		int px = (tile & 31) * 8 + (vx & 7);
		int py = (tile >> 5) * 8 + (vy & 7);
		if (py >= 512)
			return 0;
		u8 b = pgt[py * 128 + (px >> 1)];
		return (px & 1) ? (b & 0x0F) : (b >> 4);
	}

	void V9_Render(u32* out)
	{
		if (!g_V9.DisplayOn)
		{
			u32 black = 0xFF000000u;
			for (int i = 0; i < V9_SCREEN_W * V9_SCREEN_H; i++)
				out[i] = black;
			return;
		}

		static u8 s_LayerAOpaque[V9_SCREEN_W * V9_SCREEN_H];
		const u32 backdrop = V9_ToBGRA(g_V9.BackdropColor);
		const u8 palA = (u8)(g_V9.PaletteA * 16);
		const u8 palB = (u8)(g_V9.PaletteB * 16);

		for (int y = 0; y < V9_SCREEN_H; y++)
		{
			for (int x = 0; x < V9_SCREEN_W; x++)
			{
				u32 color = backdrop;
				u8 b = V9_LayerPixel(g_V9.PntB, g_V9.PgtB, x, y, g_V9.ScrollXB, g_V9.ScrollYB);
				if (b)
					color = V9_ToBGRA(palB + b);
				u8 a = V9_LayerPixel(g_V9.PntA, g_V9.PgtA, x, y, g_V9.ScrollXA, g_V9.ScrollYA);
				s_LayerAOpaque[y * V9_SCREEN_W + x] = a ? 1 : 0;
				if (a)
					color = V9_ToBGRA(palA + a);
				out[y * V9_SCREEN_W + x] = color;
			}
		}

		// Sprite: quello con numero piu' basso ha la priorita' (si disegna per ultimo)
		for (int id = V9_SPRITE_COUNT - 1; id >= 0; id--)
		{
			const V9Sprite& s = g_V9.Spat[id];
			if (s.Info & V9_SPAT_INFO_DISABLE)
				continue;
			const bool behindA = (s.Info & V9_SPAT_INFO_PRIO_BETWEEN) != 0;
			const u8 pal = (u8)((s.Info >> 6) * 16);
			const int sx0 = s.X | ((s.Info & 0x03) << 8);
			const int px0 = (s.Pattern & 15) * 16;
			const int py0 = (s.Pattern >> 4) * 16;
			for (int row = 0; row < 16; row++)
			{
				int sy = (s.Y + 1 + row) & 0xFF; // La V9990 visualizza lo sprite una riga sotto la Y
				if (sy >= V9_SCREEN_H)
					continue;
				for (int col = 0; col < 16; col++)
				{
					int sx = (sx0 + col) & 1023;
					if (sx >= V9_SCREEN_W)
						continue;
					int px = px0 + col;
					u8 bb = g_V9.Sgt[(py0 + row) * 128 + (px >> 1)];
					u8 c = (px & 1) ? (bb & 0x0F) : (bb >> 4);
					if (!c)
						continue;
					if (behindA && s_LayerAOpaque[sy * V9_SCREEN_W + sx])
						continue;
					out[sy * V9_SCREEN_W + sx] = V9_ToBGRA(pal + c);
				}
			}
		}
	}

	//=========================================================================
	// Input
	//=========================================================================
	static std::atomic<u8> s_KeyRows[11];
	static std::atomic<u8> s_Joy[2];

	u8 Keyboard_Read(u8 row)
	{
		return (row < 11) ? s_KeyRows[row].load() : 0xFF;
	}

	u8 Joystick_Read(u8 port)
	{
		return s_Joy[(port >> 6) & 1].load();
	}

	u8 Joystick_GetDirection(u8 port)
	{
		return (u8)(~Joystick_Read(port) & JOY_INPUT_DIR_MASK);
	}

	bool Joystick_IsButtonPressed(u8 port, u8 trigger)
	{
		return (Joystick_Read(port) & trigger) == 0;
	}

	void HW_SetKeyboardRow(u8 row, u8 value)
	{
		if (row < 11)
			s_KeyRows[row].store(value);
	}

	void HW_SetJoystick(u8 index, u8 value)
	{
		s_Joy[index & 1].store(value);
	}

	//=========================================================================
	// Thread di gioco e interrupt di VBlank
	//=========================================================================
	namespace
	{
		struct MachineQuit {}; // Lanciata in HW_WaitInterrupt() per chiudere il thread di gioco

		std::mutex              s_Mutex;
		std::condition_variable s_Cond;
		std::thread             s_Thread;
		InterruptHandler        s_Handler = nullptr;
		int  s_PendingIrq  = 0;
		bool s_GameWaiting = false;
		bool s_Quit        = false;
		bool s_Running     = false;
		std::atomic<bool> s_ExitRequested{ false };
	}

	void HW_SetInterruptHandler(InterruptHandler handler)
	{
		s_Handler = handler;
	}

	void HW_WaitInterrupt()
	{
		{
			std::unique_lock<std::mutex> lock(s_Mutex);
			s_GameWaiting = true;
			s_Cond.notify_all();
			s_Cond.wait(lock, [] { return s_PendingIrq > 0 || s_Quit; });
			if (s_Quit)
				throw MachineQuit();
			s_PendingIrq--;
			s_GameWaiting = false;
		}
		// Gestore dell'interrupt (VSyncCallback del gioco), sul thread di gioco
		if (s_Handler)
			s_Handler();
	}

	void Machine_Start(void (*entry)())
	{
		Machine_Stop();

		for (auto& r : s_KeyRows)
			r.store(0xFF);
		for (auto& j : s_Joy)
			j.store(0xFF);

		{
			std::lock_guard<std::mutex> lock(s_Mutex);
			s_PendingIrq = 0;
			s_GameWaiting = false;
			s_Quit = false;
			s_Running = true;
			s_Handler = nullptr;
			s_ExitRequested = false;
		}

		s_Thread = std::thread([entry]()
		{
			try
			{
				entry();
			}
			catch (const MachineQuit&)
			{
			}
			std::lock_guard<std::mutex> lock(s_Mutex);
			s_Running = false;
			s_Cond.notify_all();
		});

		// Attende che il gioco arrivi alla prima attesa del VBlank
		std::unique_lock<std::mutex> lock(s_Mutex);
		s_Cond.wait_for(lock, std::chrono::seconds(2), [] { return s_GameWaiting || !s_Running; });
	}

	void Machine_Stop()
	{
		{
			std::lock_guard<std::mutex> lock(s_Mutex);
			s_Quit = true;
			s_Cond.notify_all();
		}
		if (s_Thread.joinable())
			s_Thread.join();
		std::lock_guard<std::mutex> lock(s_Mutex);
		s_Running = false;
	}

	bool Machine_StepFrame()
	{
		std::unique_lock<std::mutex> lock(s_Mutex);
		if (!s_Running)
			return false;
		s_PendingIrq++;
		s_Cond.notify_all();
		// Il gioco esegue il frame e torna ad attendere il VBlank. Il timeout evita di
		// bloccare Unreal se il codice di gioco resta in un ciclo senza attese.
		s_Cond.wait_for(lock, std::chrono::milliseconds(250),
			[] { return (s_GameWaiting && s_PendingIrq == 0) || !s_Running; });
		return s_Running;
	}

	bool Machine_IsRunning()
	{
		std::lock_guard<std::mutex> lock(s_Mutex);
		return s_Running;
	}

	void Machine_RequestExit()
	{
		s_ExitRequested = true;
		throw MachineQuit(); // Termina il thread di gioco (vedi Machine_Start)
	}

	bool Machine_ExitRequested()
	{
		return s_ExitRequested;
	}
}
