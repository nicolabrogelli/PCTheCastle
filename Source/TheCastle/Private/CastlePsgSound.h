// =============================================================================
//  THE CASTLE - Suono procedurale: emulazione del PSG AY-3-8910 dell'MSX
// =============================================================================
#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "CastlePsgSound.generated.h"

UCLASS()
class UCastlePsgSound : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	static constexpr int32 PsgSampleRate = 44100;

	UCastlePsgSound(const FObjectInitializer& ObjectInitializer);

	// Thread audio: genera i campioni dai registri del PSG scritti dal gioco
	virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;
};
