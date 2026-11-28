// =============================================================================
//  THE CASTLE - HUD
// =============================================================================
#include "CastleHUD.h"
#include "CastlePsgSound.h"
#include "Core/CastleMachine.h"

#include "CanvasItem.h"
#include "Components/AudioComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "RHITypes.h"
#include "TextureResource.h"

namespace
{
	constexpr int32 MaxFramesPerTick = 5;   // Recupero massimo se Unreal rallenta
	constexpr float StickThreshold = 0.5f;  // Soglia della levetta analogica
}

ACastleHUD::ACastleHUD()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
}

void ACastleHUD::BeginPlay()
{
	Super::BeginPlay();

	// Schermo della V9990 (256x212), filtrato "nearest" per i pixel netti
	ScreenTexture = UTexture2D::CreateTransient(CastleMachine::ScreenWidth, CastleMachine::ScreenHeight, PF_B8G8R8A8, TEXT("CastleScreen"));
	if (ScreenTexture)
	{
		ScreenTexture->Filter = TF_Nearest;
		ScreenTexture->SRGB = true;
		ScreenTexture->UpdateResource();
	}
	FrameBuffer.SetNumZeroed(CastleMachine::ScreenWidth * CastleMachine::ScreenHeight);

	if (APlayerController* PC = GetOwningPlayerController())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}

	// Avvio del gioco (thread dedicato, a passo con il VBlank)
	CastleMachine::Start();
	bMachineStarted = true;
	TimeAccumulator = 0.0;

	// Audio: PSG emulato in tempo reale
	PsgSound = NewObject<UCastlePsgSound>(this);
	AudioComponent = UGameplayStatics::CreateSound2D(this, PsgSound, 1.0f, 1.0f, 0.0f, nullptr, true, false);
	if (AudioComponent)
		AudioComponent->Play();

	UploadFrame();
}

void ACastleHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AudioComponent)
	{
		AudioComponent->Stop();
		AudioComponent = nullptr;
	}
	if (bMachineStarted)
	{
		CastleMachine::Stop();
		bMachineStarted = false;
	}
	Super::EndPlay(EndPlayReason);
}

void ACastleHUD::UpdateInput()
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
		return;

	auto Down = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key); };

	const float StickX = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	const float StickY = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);

	CastleMachine::InputState In;

	// Tastiera (stessi tasti dell'MSX)
	In.Left = Down(EKeys::Left);
	In.Right = Down(EKeys::Right);
	In.Up = Down(EKeys::Up);
	In.Down = Down(EKeys::Down);
	In.Space = Down(EKeys::SpaceBar);
	In.Return = Down(EKeys::Enter);
	In.Escape = Down(EKeys::Escape) || Down(EKeys::BackSpace); // Backspace: Esc chiude il PIE nell'editor
	In.KeyQ = Down(EKeys::Q);
	In.KeyA = Down(EKeys::A);

	// Gamepad = joystick MSX nella porta 1
	In.JoyLeft = Down(EKeys::Gamepad_DPad_Left) || StickX < -StickThreshold;
	In.JoyRight = Down(EKeys::Gamepad_DPad_Right) || StickX > StickThreshold;
	In.JoyUp = Down(EKeys::Gamepad_DPad_Up) || StickY > StickThreshold;
	In.JoyDown = Down(EKeys::Gamepad_DPad_Down) || StickY < -StickThreshold;
	In.JoyTriggerA = Down(EKeys::Gamepad_FaceButton_Bottom);            // A: salto / conferma
	In.JoyTriggerB = Down(EKeys::Gamepad_FaceButton_Right);             // B: raccogli / usa
	// Le schermate di Game Over e vittoria leggono solo la tastiera
	In.Space |= In.JoyTriggerB || Down(EKeys::Gamepad_FaceButton_Left); // B / X = SPAZIO
	In.Return |= Down(EKeys::Gamepad_Special_Right);                    // Start = RETURN
	In.Escape |= Down(EKeys::Gamepad_Special_Left);                     // Back = ESC

	CastleMachine::SetInput(In);
}

void ACastleHUD::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bMachineStarted)
		return;

	if (!CastleMachine::IsRunning())
	{
		// ESC nel menu iniziale: si chiude il gioco e si torna a Windows
		if (CastleMachine::ExitRequested())
		{
			bMachineStarted = false;
			CastleMachine::Stop();
			UKismetSystemLibrary::QuitGame(this, GetOwningPlayerController(), EQuitPreference::Quit, false);
		}
		return;
	}

	UpdateInput();

	// Passo fisso a 50 Hz, indipendente dalla frequenza dello schermo
	const double Step = 1.0 / CastleMachine::FrameRate;
	TimeAccumulator += DeltaSeconds;

	int32 Frames = 0;
	while (TimeAccumulator >= Step && Frames < MaxFramesPerTick)
	{
		TimeAccumulator -= Step;
		CastleMachine::StepFrame();
		Frames++;
	}
	if (TimeAccumulator > Step * MaxFramesPerTick)
		TimeAccumulator = 0.0; // Troppo indietro (es. finestra trascinata): si riparte

	if (Frames > 0)
		UploadFrame();
}

void ACastleHUD::UploadFrame()
{
	if (!ScreenTexture)
		return;

	CastleMachine::RenderFrame(FrameBuffer.GetData());

	const int32 W = CastleMachine::ScreenWidth;
	const int32 H = CastleMachine::ScreenHeight;
	const int32 Bytes = W * H * 4;

	// I dati devono restare validi finche' il render thread non li ha copiati
	uint8* Data = static_cast<uint8*>(FMemory::Malloc(Bytes));
	FMemory::Memcpy(Data, FrameBuffer.GetData(), Bytes);
	FUpdateTextureRegion2D* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, W, H);

	ScreenTexture->UpdateTextureRegions(0, 1, Region, W * 4, 4, Data,
		[](uint8* SrcData, const FUpdateTextureRegion2D* Regions)
		{
			FMemory::Free(SrcData);
			delete Regions;
		});
}

void ACastleHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
		return;

	const float ScreenW = Canvas->ClipX;
	const float ScreenH = Canvas->ClipY;

	// Fondo nero (bande laterali)
	FCanvasTileItem Background(FVector2D(0.0, 0.0), FVector2D(ScreenW, ScreenH), FLinearColor::Black);
	Background.BlendMode = SE_BLEND_Opaque;
	Canvas->DrawItem(Background);

	if (!ScreenTexture || !ScreenTexture->GetResource())
		return;

	// Area 4:3 centrata, come su un televisore
	float DrawH = ScreenH;
	float DrawW = DrawH * 4.0f / 3.0f;
	if (DrawW > ScreenW)
	{
		DrawW = ScreenW;
		DrawH = DrawW * 3.0f / 4.0f;
	}

	FCanvasTileItem Screen(FVector2D((ScreenW - DrawW) * 0.5f, (ScreenH - DrawH) * 0.5f),
		ScreenTexture->GetResource(), FVector2D(DrawW, DrawH), FLinearColor::White);
	Screen.BlendMode = SE_BLEND_Opaque;
	Canvas->DrawItem(Screen);
}
