#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CTTGameMode.generated.h"

/** 시작하면 3D 방과 줄다리기 화면을 띄운다. */
UCLASS()
class ACTTGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACTTGameMode();

protected:
	virtual void BeginPlay() override;
};
