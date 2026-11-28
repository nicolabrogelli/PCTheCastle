// =============================================================================
//  THE CASTLE - HUD: fa girare la "macchina" MSX + V9990 a 50 Hz, legge
//  tastiera e gamepad e disegna lo schermo 256x212 a tutta finestra (4:3).
// =============================================================================
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CastleHUD.generated.h"

class UTexture2D;
class UAudioComponent;
class UCastlePsgSound;

UCLASS()
class ACastleHUD : public AHUD
{
	GENERATED_BODY()

public:
	ACastleHUD();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void DrawHUD() override;

private:
	void UpdateInput();
	void UploadFrame();

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> ScreenTexture;

	UPROPERTY(Transient)
	TObjectPtr<UCastlePsgSound> PsgSound;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> AudioComponent;

	TArray<uint32> FrameBuffer;
	double TimeAccumulator = 0.0;
	bool bMachineStarted = false;
};
