#include "CTTGameMode.h"
#include "CTTTugScreen.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

ACTTGameMode::ACTTGameMode()
{
	// 아직 걸어 다닐 몸이 없다.
	DefaultPawnClass = nullptr;
}

void ACTTGameMode::BeginPlay()
{
	Super::BeginPlay();

	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Viewport || !Player)
	{
		return;
	}

	Viewport->AddViewportWidgetContent(SNew(SCTTTugScreen));
	Player->SetShowMouseCursor(true);
	Player->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
}
