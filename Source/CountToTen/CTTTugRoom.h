#pragma once

#include "CTTTugMatch.h"
#include "GameFramework/Actor.h"
#include "CTTTugRoom.generated.h"

class ACTTIre;
class UCameraComponent;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

/** 3D 방에서 벌이는 하룻밤의 줄다리기. 규칙(FCTTTugNight)을 들고 카메라, 사슬, 이레를 움직인다. */
UCLASS()
class ACTTTugRoom : public AActor
{
	GENERATED_BODY()

public:
	ACTTTugRoom();

	virtual void Tick(float DeltaSeconds) override;

	void StartNight(int32 Day, int32 BraceLevel);
	void OpenLock(int32 Lock);
	void AnswerSwap(bool bSwap);
	void Brace();
	/** 당긴 뒤 다음 자물쇠나 다음 판으로 */
	void Continue();
	void RestartNight();

	const FCTTTugNight& GetNight() const { return Night; }
	bool IsWaiting() const;
	/** 마지막으로 움직인 칸. 문 쪽이 + */
	int32 GetMoved() const { return Moved; }
	int32 GetNightsLost() const { return NightsLost; }
	const TArray<FString>& GetNotes() const { return Notes; }

protected:
	virtual void BeginPlay() override;

private:
	void BuildRoom();
	void BindKeys();
	void BeginRound();
	void ChoosePose();
	void PlaceCamera(float DeltaSeconds);
	void PlaceLocks(float DeltaSeconds);
	void PlaceChain();
	int32 FindLockUnderMouse() const;
	void ClickLock();
	void PressConfirm();
	void PressTrick();
	void LogMatch() const;

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Chain;

	UPROPERTY()
	TObjectPtr<USceneComponent> DoorHinge;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Locks;

	UPROPERTY()
	TObjectPtr<ACTTIre> Ire;

	FCTTTugNight Night{ 1, 0, static_cast<int32>(FMath::Rand32()) };
	TArray<FString> Notes;
	int32 Moved = 0;
	int32 NightsLost = 0;
	float RoundTime = 0.f;
	/** 화면에 보이는 위치. 0은 이레, 1은 문 */
	float ShownPosition = 0.f;
	/** 1이면 문을 돌아본다 */
	float DoorLook = 0.f;
};
