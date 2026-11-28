// =============================================================================
//  THE CASTLE - Suono procedurale del PSG
// =============================================================================
#include "CastlePsgSound.h"
#include "Core/CastleMachine.h"

UCastlePsgSound::UCastlePsgSound(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetSampleRate(PsgSampleRate);
	NumChannels = 1;
	Duration = INDEFINITELY_LOOPING_DURATION;
	bLooping = false;
	SoundGroup = SOUNDGROUP_Default;
}

int32 UCastlePsgSound::OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples)
{
	OutAudio.Reset();
	OutAudio.AddUninitialized(NumSamples * sizeof(int16));
	CastleMachine::RenderAudio(reinterpret_cast<int16*>(OutAudio.GetData()), NumSamples, PsgSampleRate);
	return NumSamples;
}
