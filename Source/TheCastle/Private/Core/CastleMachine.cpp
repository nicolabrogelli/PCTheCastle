// =============================================================================
//  THE CASTLE - port PC
//  Implementazione dell'interfaccia CastleMachine
// =============================================================================
#include "CastleMachine.h"
#include "CastleGame.h"

namespace CastleMachine
{
	using namespace Castle;

	void Start()
	{
		Machine_Start(CastleMain);
	}

	void StartRoomViewer()
	{
		Machine_Start(CastleRoomViewer);
	}

	void ShowRoom(int room)
	{
		g_ViewerRoom = (u8)room;
	}

	void Stop()
	{
		Machine_Stop();
	}

	bool IsRunning()
	{
		return Machine_IsRunning();
	}

	bool ExitRequested()
	{
		return Machine_ExitRequested();
	}

	void SetInput(const InputState& in)
	{
		// Matrice della tastiera MSX: bit a 0 = tasto premuto
		u8 row8 = 0xFF;
		if (in.Space)  row8 &= (u8)~KEY_FLAG(KEY_SPACE);
		if (in.Left)   row8 &= (u8)~KEY_FLAG(KEY_LEFT);
		if (in.Up)     row8 &= (u8)~KEY_FLAG(KEY_UP);
		if (in.Down)   row8 &= (u8)~KEY_FLAG(KEY_DOWN);
		if (in.Right)  row8 &= (u8)~KEY_FLAG(KEY_RIGHT);

		u8 row7 = 0xFF;
		if (in.Escape) row7 &= (u8)~KEY_FLAG(KEY_ESC);
		if (in.Return) row7 &= (u8)~KEY_FLAG(KEY_RETURN);

		u8 row4 = 0xFF;
		if (in.KeyQ)   row4 &= (u8)~KEY_FLAG(KEY_Q);

		u8 row2 = 0xFF;
		if (in.KeyA)   row2 &= (u8)~KEY_FLAG(KEY_A);

		for (u8 r = 0; r < 11; r++)
			HW_SetKeyboardRow(r, 0xFF);
		HW_SetKeyboardRow(8, row8);
		HW_SetKeyboardRow(7, row7);
		HW_SetKeyboardRow(4, row4);
		HW_SetKeyboardRow(2, row2);

		// Joystick: bit a 0 = premuto
		u8 joy = 0xFF;
		if (in.JoyUp)       joy &= (u8)~JOY_INPUT_DIR_UP;
		if (in.JoyDown)     joy &= (u8)~JOY_INPUT_DIR_DOWN;
		if (in.JoyLeft)     joy &= (u8)~JOY_INPUT_DIR_LEFT;
		if (in.JoyRight)    joy &= (u8)~JOY_INPUT_DIR_RIGHT;
		if (in.JoyTriggerA) joy &= (u8)~JOY_INPUT_TRIGGER_A;
		if (in.JoyTriggerB) joy &= (u8)~JOY_INPUT_TRIGGER_B;
		HW_SetJoystick(0, joy);
		HW_SetJoystick(1, 0xFF);
	}

	bool StepFrame()
	{
		return Machine_StepFrame();
	}

	void RenderFrame(uint32_t* outBGRA)
	{
		V9_Render(outBGRA);
	}

	void RenderAudio(int16_t* out, int numSamples, int sampleRate)
	{
		PSG_Render(out, numSamples, sampleRate);
	}
}
