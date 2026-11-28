// =============================================================================
//  THE CASTLE - port PC
//  "Hardware" virtuale dell'MSX usato dal gioco:
//   - VRAM del TMS9918 (16 KB): resta la mappa logica del gioco, come sull'MSX
//     (collisioni, porte, oggetti, testo);
//   - V9990 in modo P1: palette, layer A/B, sprite. E' l'unica uscita video;
//   - tastiera (matrice MSX) e joystick;
//   - PSG AY-3-8910 (registri, emulati in CastlePsg.cpp);
//   - interrupt di VBlank (50 Hz come la Philips VG-8020).
//
//  Il codice di gioco gira su un thread dedicato e procede a passo con il
//  thread di Unreal: ogni chiamata a HW_WaitInterrupt() attende il prossimo
//  VBlank, esattamente come i cicli di attesa del codice originale.
// =============================================================================
#pragma once

#include "CastleTypes.h"

namespace Castle
{
	//-------------------------------------------------------------------------
	// TMS9918 - indirizzi della modalita' GRAPHIC1 (default di MSXgl)
	//-------------------------------------------------------------------------
	constexpr u16 g_ScreenPatternLow   = 0x0000;
	constexpr u16 g_ScreenLayoutLow    = 0x1800;
	constexpr u16 g_SpriteAttributeLow = 0x1B00;
	constexpr u16 g_ScreenColorLow     = 0x2000;
	constexpr u16 g_SpritePatternLow   = 0x3800;

	constexpr u8 VDP_SPRITE_HIDE = 213;

	extern u8 g_TmsVram[0x4000];

	u8   VDP_Peek_16K(u16 addr);
	void VDP_Poke_16K(u8 value, u16 addr);
	void VDP_FillVRAM_16K(u8 value, u16 dest, u16 count);
	void VDP_WriteVRAM_16K(const void* src, u16 dest, u16 count);
	void VDP_ReadVRAM_16K(u16 src, u8* dest, u16 count);
	void VDP_ClearVRAM();
	void VDP_SetSpriteSM1(u8 index, u8 x, u8 y, u8 shape, u8 color);
	void VDP_SetSpritePosition(u8 index, u8 x, u8 y);
	void VDP_SetSpriteColorSM1(u8 index, u8 color);
	void VDP_HideSprite(u8 index);
	void VDP_HideAllSprites();
	// Il TMS non e' visibile (l'uscita video e' la V9990): queste non fanno nulla
	inline void VDP_EnableDisplay(bool) {}
	inline void VDP_SetColor(u8) {}
	inline void VDP_SetSpriteFlag(u8) {}

	//-------------------------------------------------------------------------
	// V9990 - modo P1 (256x212, due layer di tile 8x8 4bpp, sprite 16x16)
	//-------------------------------------------------------------------------
	constexpr int V9_SCREEN_W = 256;
	constexpr int V9_SCREEN_H = 212;
	constexpr int V9_SPRITE_COUNT = 125;

	constexpr u8 V9_SPAT_INFO_DISABLE      = 0x10;
	constexpr u8 V9_SPAT_INFO_PRIO_BETWEEN = 0x20;
	constexpr u8 V9_SPAT_INFO_PALETTE(u8 p) { return (u8)(p << 6); }

	struct V9Sprite
	{
		u8 Y;
		u8 Pattern;
		u8 X;
		u8 Info;
	};

	struct V9State
	{
		u8  Palette[64][3];          // RGB 5 bit
		u16 PntA[64 * 64];           // Name table layer A (64x64 celle)
		u16 PntB[64 * 64];           // Name table layer B
		u8  PgtA[128 * 512];         // Pattern layer A: bitmap larga 256 px, 4bpp
		u8  PgtB[128 * 512];         // Pattern layer B
		u8  Sgt[128 * 256];          // Pattern sprite: bitmap larga 256 px, 4bpp
		V9Sprite Spat[V9_SPRITE_COUNT];
		u16 ScrollYA, ScrollYB;
		u16 ScrollXA, ScrollXB;
		u8  PaletteA, PaletteB;      // Palette (0-3) dei due layer
		u8  BackdropColor;
		bool DisplayOn;
	};

	extern V9State g_V9;

	void V9_Reset();
	void V9_SetPaletteEntry(u8 index, const u8* rgb);
	// Compone l'immagine 256x212 (BGRA 8 bit, alfa = 255)
	void V9_Render(u32* out);

	//-------------------------------------------------------------------------
	// Tastiera (matrice MSX, bit a 0 = tasto premuto) e joystick
	//-------------------------------------------------------------------------
	constexpr u8 JOY_PORT_1 = 0b00000011;
	constexpr u8 JOY_PORT_2 = 0b01001100;

	constexpr u8 JOY_INPUT_DIR_NONE  = 0;
	constexpr u8 JOY_INPUT_DIR_UP    = 1 << 0;
	constexpr u8 JOY_INPUT_DIR_DOWN  = 1 << 1;
	constexpr u8 JOY_INPUT_DIR_LEFT  = 1 << 2;
	constexpr u8 JOY_INPUT_DIR_RIGHT = 1 << 3;
	constexpr u8 JOY_INPUT_DIR_MASK  = 0x0F;
	constexpr u8 JOY_INPUT_TRIGGER_A = 1 << 4;
	constexpr u8 JOY_INPUT_TRIGGER_B = 1 << 5;

	inline u8   JOY_GET_DIR(u8 in) { return (u8)(~in & JOY_INPUT_DIR_MASK); }
	inline bool JOY_GET_A(u8 in)   { return (in & JOY_INPUT_TRIGGER_A) == 0; }
	inline bool JOY_GET_B(u8 in)   { return (in & JOY_INPUT_TRIGGER_B) == 0; }

	// Tasti: (bit << 4) | riga, come KEY_xxx di MSXgl
	constexpr u8 KEY_ID(u8 row, u8 bit) { return (u8)((bit << 4) | row); }
	constexpr u8 KEY_ROW(u8 key)  { return key & 0x0F; }
	constexpr u8 KEY_FLAG(u8 key) { return (u8)(1 << (key >> 4)); }
	inline bool IS_KEY_PRESSED(u8 row, u8 key) { return (row & KEY_FLAG(key)) == 0; }

	constexpr u8 KEY_SPACE  = KEY_ID(8, 0);
	constexpr u8 KEY_LEFT   = KEY_ID(8, 4);
	constexpr u8 KEY_UP     = KEY_ID(8, 5);
	constexpr u8 KEY_DOWN   = KEY_ID(8, 6);
	constexpr u8 KEY_RIGHT  = KEY_ID(8, 7);
	constexpr u8 KEY_ESC    = KEY_ID(7, 2);
	constexpr u8 KEY_RETURN = KEY_ID(7, 7);
	constexpr u8 KEY_A      = KEY_ID(2, 6);
	constexpr u8 KEY_Q      = KEY_ID(4, 6);

	u8   Keyboard_Read(u8 row);
	u8   Joystick_Read(u8 port);                  // Bit a 0 = premuto (come l'hardware)
	u8   Joystick_GetDirection(u8 port);          // Bit a 1 = direzione attiva
	bool Joystick_IsButtonPressed(u8 port, u8 trigger);

	// Chiamate dal thread di Unreal prima di ogni frame
	void HW_SetKeyboardRow(u8 row, u8 value);
	void HW_SetJoystick(u8 index, u8 value);

	//-------------------------------------------------------------------------
	// PSG (AY-3-8910)
	//-------------------------------------------------------------------------
	void PSG_Write(u8 reg, u8 value);
	void PSG_Reset();
	// Genera campioni mono a 16 bit (chiamata dal thread audio)
	void PSG_Render(int16_t* out, int numSamples, int sampleRate);

	//-------------------------------------------------------------------------
	// Interrupt di VBlank e thread di gioco
	//-------------------------------------------------------------------------
	constexpr int VBLANK_HZ = 50; // Philips VG-8020 (PAL), la macchina usata dal progetto

	typedef void (*InterruptHandler)();
	void HW_SetInterruptHandler(InterruptHandler handler);

	// Attende il prossimo VBlank ed esegue il gestore dell'interrupt (H_TIMI).
	// Va chiamata da ogni ciclo di attesa del codice di gioco.
	void HW_WaitInterrupt();

	// Avvia / ferma il thread di gioco (entry = main del gioco)
	void Machine_Start(void (*entry)());
	void Machine_Stop();
	// Esegue un VBlank e attende che il gioco sia di nuovo in attesa.
	// Restituisce FALSE se il thread di gioco non e' attivo.
	bool Machine_StepFrame();
	bool Machine_IsRunning();
	// Chiamata dal gioco: chiude il thread di gioco e chiede all'host di uscire
	[[noreturn]] void Machine_RequestExit();
	bool Machine_ExitRequested();
}
