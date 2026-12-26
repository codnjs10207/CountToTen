#pragma once

#include "CTTTugMatch.h"
#include "GameFramework/Actor.h"
#include "CTTIre.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;

enum class ECTTPose : uint8 { Calm, Horn, Eyes, Hair, Chain, Wait, Tense, Near, Worry };

/** 도형으로 만든 임시 이레. 진짜 모델이 오면 이 클래스만 바꾼다. */
UCLASS()
class ACTTIre : public AActor
{
	GENERATED_BODY()

public:
	ACTTIre();

	virtual void Tick(float DeltaSeconds) override;

	static ECTTPose PoseFor(ECTTHabit Habit);

	/** 사슬을 쥔 손의 위치 */
	FVector GetChainHand() const;

	ECTTPose Pose = ECTTPose::Calm;

	/** 색과 빛남을 정한 /Game/Placeholder 재질 */
	static UMaterialInterface* MakeMaterial(UObject* Outer, const FLinearColor& Color, float Glow = 0.f);
	static UStaticMeshComponent* AddMesh(AActor* Owner, USceneComponent* Parent, const TCHAR* Mesh, UMaterialInterface* Material,
		const FVector& Location = FVector::ZeroVector, const FVector& Scale = FVector::OneVector, const FRotator& Rotation = FRotator::ZeroRotator);

protected:
	virtual void BeginPlay() override;

private:
	struct FArm
	{
		TObjectPtr<UStaticMeshComponent> Upper;
		TObjectPtr<UStaticMeshComponent> Lower;
		TObjectPtr<UStaticMeshComponent> Cuff;
		TObjectPtr<UStaticMeshComponent> Hand;
		FVector Target = FVector::ZeroVector;
	};

	void BuildArm(FArm& Arm, UMaterialInterface* Dress, UMaterialInterface* White, UMaterialInterface* Skin);
	void PlaceArm(FArm& Arm, float Side);

	UPROPERTY()
	TObjectPtr<USceneComponent> Torso;

	UPROPERTY()
	TObjectPtr<USceneComponent> Head;

	/** 긴 머리. 고개를 기울여도 조금만 따라간다. */
	UPROPERTY()
	TObjectPtr<USceneComponent> LongHair;

	UPROPERTY()
	TObjectPtr<USceneComponent> Pupils;

	/** 팔 메시들은 액터가 컴포넌트로 붙들고 있다. */
	FArm Right;
	FArm Left;
	float Time = 0.f;
};
