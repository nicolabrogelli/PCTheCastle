// =============================================================================
//  THE CASTLE - port PC
//  Interfaccia tra il core del gioco (C++ puro) e il motore che lo ospita
//  (Unreal Engine o l'harness di test headless). Nessuna macro, nessun tipo
//  del codice MSX: si puo' includere ovunque.
// =============================================================================
#pragma once

#include <cstdint>

namespace CastleMachine
{
	constexpr int ScreenWidth = 256;  // Modo P1 della V9990
	constexpr int ScreenHeight = 212;
	constexpr int FrameRate = 50;     // VBlank della Philips VG-8020 (PAL)

	// Stato dei comandi, letto dal gioco come tastiera MSX + joystick
	struct InputState
	{
		bool Left = false;
		bool Right = false;
		bool Up = false;
		bool Down = false;
		bool Space = false;   // Raccogli / usa, conferma nei menu
		bool Return = false;  // Conferma nei menu
		bool Escape = false;  // Game Over: passa il turno / menu
		bool KeyQ = false;    // Debug: stanza successiva
		bool KeyA = false;    // Debug: stanza precedente

		// Joystick (porta 1)
		bool JoyUp = false;
		bool JoyDown = false;
		bool JoyLeft = false;
		bool JoyRight = false;
		bool JoyTriggerA = false; // Salto, conferma nei menu
		bool JoyTriggerB = false; // Raccogli / usa
	};

	void Start();                            // Avvia il thread di gioco
	void StartRoomViewer();                  // Debug: mostra le stanze senza giocare
	void ShowRoom(int room);                 // Debug: stanza da mostrare (0..NUM_LEVELS-1)
	void Stop();                             // Ferma il thread di gioco
	bool IsRunning();
	bool ExitRequested();                    // Il giocatore ha scelto ESC: uscire dal gioco
	void SetInput(const InputState& input);  // Da chiamare prima di StepFrame
	bool StepFrame();                        // Un VBlank (1/50 s di gioco)
	void RenderFrame(uint32_t* outBGRA);     // ScreenWidth x ScreenHeight pixel
	void RenderAudio(int16_t* out, int numSamples, int sampleRate); // Mono 16 bit
}
