#include "CTTIre.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr float ArmLength = 27.f;
	constexpr float ShoulderHeight = 134.f;
	constexpr float ShoulderWidth = 15.f;
	constexpr float PoseSpeed = 5.f;

	struct FPoseShape
	{
		FVector RightHand;
		FVector LeftHand;
		FRotator Head;
		/** 앞으로 숙이는 각도 */
		float Lean;
	};

	// 이레는 +X를 본다. 이레의 오른쪽이 +Y이고, 부러진 뿔은 왼쪽(-Y)이다.
	FPoseShape GetShape(ECTTPose Pose, float Time)
	{
		const FVector HoldRight(27.f, 15.f, 112.f), HoldLeft(27.f, -15.f, 108.f);
		switch (Pose)
		{
		case ECTTPose::Horn:
			return { HoldRight, FVector(6.f, -19.f, 177.f), FRotator(-3.f, 0.f, -7.f), 0.f };
		case ECTTPose::Eyes:
			return { HoldRight, HoldLeft, FRotator(-9.f, 38.f, 0.f), 0.f };
		case ECTTPose::Hair:
			return { FVector(10.f, 21.f + 5.f * FMath::Sin(Time * 2.5f), 157.f - 6.f * FMath::Sin(Time * 2.5f)), HoldLeft, FRotator(0.f, -8.f, 9.f), 0.f };
		case ECTTPose::Chain:
			return { FVector(30.f + 5.f * FMath::Cos(Time * 5.f), 4.f, 131.f + 7.f * FMath::Sin(Time * 5.f)), FVector(29.f, -5.f, 129.f), FRotator(-10.f, 0.f, 0.f), 0.f };
		case ECTTPose::Wait:
			return { FVector(16.f, 5.f, 147.f), FVector(20.f, 6.f, 112.f), FRotator(0.f, 6.f, 9.f), 4.f };
		case ECTTPose::Tense:
			return { FVector(23.f, 3.f, 116.f), FVector(23.f, -3.f, 114.f), FRotator(-9.f, 0.f, 0.f), 0.f };
		case ECTTPose::Near:
			return { FVector(40.f, 13.f, 124.f), FVector(40.f, -13.f, 122.f), FRotator(9.f, 0.f, 7.f), 11.f };
		case ECTTPose::Worry:
			return { FVector(44.f, 9.f, 124.f), HoldLeft, FRotator(-2.f, 0.f, -9.f), 5.f };
		default:
			return { HoldRight, HoldLeft, FRotator(0.f, 0.f, 3.f), 0.f };
		}
	}
}

ACTTIre::ACTTIre()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Torso = CreateDefaultSubobject<USceneComponent>(TEXT("Torso"));
	Torso->SetupAttachment(RootComponent);
	Head = CreateDefaultSubobject<USceneComponent>(TEXT("Head"));
	Head->SetupAttachment(Torso);
	Head->SetRelativeLocation(FVector(0.f, 0.f, 148.f));
	LongHair = CreateDefaultSubobject<USceneComponent>(TEXT("LongHair"));
	LongHair->SetupAttachment(Torso);
	LongHair->SetRelativeLocation(Head->GetRelativeLocation());
	Pupils = CreateDefaultSubobject<USceneComponent>(TEXT("Pupils"));
	Pupils->SetupAttachment(Head);
}

UMaterialInterface* ACTTIre::MakeMaterial(UObject* Outer, const FLinearColor& Color, float Glow)
{
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(
		LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Placeholder/M_Solid.M_Solid")), Outer);
	Material->SetVectorParameterValue(TEXT("Color"), Color);
	Material->SetScalarParameterValue(TEXT("Glow"), Glow);
	return Material;
}

UStaticMeshComponent* ACTTIre::AddMesh(AActor* Owner, USceneComponent* Parent, const TCHAR* Mesh, UMaterialInterface* Material,
	const FVector& Location, const FVector& Scale, const FRotator& Rotation)
{
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(Owner);
	Component->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Placeholder/%s.%s"), Mesh, Mesh)));
	Component->SetMaterial(0, Material);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetupAttachment(Parent);
	Component->SetRelativeTransform(FTransform(Rotation, Location, Scale));
	Component->RegisterComponent();
	return Component;
}

void ACTTIre::BeginPlay()
{
	Super::BeginPlay();

	UMaterialInterface* Dress = MakeMaterial(this, FLinearColor(0.030f, 0.022f, 0.036f));
	UMaterialInterface* White = MakeMaterial(this, FLinearColor(0.62f, 0.58f, 0.66f));
	UMaterialInterface* Skin = MakeMaterial(this, FLinearColor(0.86f, 0.68f, 0.68f));
	UMaterialInterface* Silver = MakeMaterial(this, FLinearColor(0.50f, 0.46f, 0.56f));
	UMaterialInterface* Crimson = MakeMaterial(this, FLinearColor(0.20f, 0.004f, 0.022f));
	UMaterialInterface* Horn = MakeMaterial(this, FLinearColor(0.035f, 0.022f, 0.032f));
	UMaterialInterface* Iris = MakeMaterial(this, FLinearColor(0.75f, 0.01f, 0.03f), 0.5f);
	UMaterialInterface* Ink = MakeMaterial(this, FLinearColor(0.02f, 0.005f, 0.012f));
	UMaterialInterface* Lip = MakeMaterial(this, FLinearColor(0.32f, 0.03f, 0.06f));

	AddMesh(this, Torso, TEXT("SM_Body"), Dress, FVector::ZeroVector, FVector(0.72f, 1.f, 1.f));

	// 머리는 턱이 z=0, 정수리가 z=26쯤이다.
	AddMesh(this, Head, TEXT("SM_Ball"), Skin, FVector(0.f, 0.f, 15.f), FVector(0.215f, 0.205f, 0.23f));
	AddMesh(this, Head, TEXT("SM_Ball"), Skin, FVector(3.6f, 0.f, 8.f), FVector(0.135f, 0.135f, 0.16f));
	AddMesh(this, LongHair, TEXT("SM_HairBack"), Silver);
	AddMesh(this, LongHair, TEXT("SM_HairSide"), Silver);
	AddMesh(this, LongHair, TEXT("SM_HairBack"), Crimson, FVector(1.2f, 0.f, -3.f), FVector(0.93f, 0.93f, 0.99f));
	AddMesh(this, Head, TEXT("SM_HairFront"), Silver);
	AddMesh(this, Head, TEXT("SM_HornLong"), Horn);
	AddMesh(this, Head, TEXT("SM_HornBroken"), Horn);
	AddMesh(this, Head, TEXT("SM_Mouth"), Lip, FVector(10.1f, 0.f, 6.2f));
	for (const float Side : { -1.f, 1.f })
	{
		AddMesh(this, Head, TEXT("SM_Ball"), White, FVector(9.3f, Side * 4.1f, 13.f), FVector(0.022f, 0.042f, 0.026f), FRotator(0.f, Side * 20.f, 0.f));
		AddMesh(this, Pupils, TEXT("SM_Ball"), Iris, FVector(9.95f, Side * 4.f, 13.f), FVector(0.018f, 0.025f, 0.027f), FRotator(0.f, Side * 20.f, 0.f));
		AddMesh(this, Pupils, TEXT("SM_Ball"), Ink, FVector(10.7f, Side * 4.1f, 13.f), FVector(0.005f, 0.004f, 0.018f));
		// 반쯤 감긴 눈꺼풀과 눈썹
		AddMesh(this, Head, TEXT("SM_Cube"), Ink, FVector(10.2f, Side * 4.3f, 14.3f), FVector(0.016f, 0.05f, 0.006f), FRotator(0.f, Side * 20.f, Side * 7.f));
	}

	BuildArm(Right, Dress, White, Skin);
	BuildArm(Left, Dress, White, Skin);
	const FPoseShape Shape = GetShape(Pose, 0.f);
	Right.Target = Shape.RightHand;
	Left.Target = Shape.LeftHand;
}

void ACTTIre::BuildArm(FArm& Arm, UMaterialInterface* Dress, UMaterialInterface* White, UMaterialInterface* Skin)
{
	Arm.Upper = AddMesh(this, Torso, TEXT("SM_Limb"), Dress, FVector::ZeroVector, FVector(1.f, 1.15f, 1.15f));
	Arm.Lower = AddMesh(this, Torso, TEXT("SM_Limb"), Dress, FVector::ZeroVector, FVector(0.95f, 0.92f, 0.92f));
	Arm.Cuff = AddMesh(this, Arm.Lower, TEXT("SM_Limb"), White, FVector(27.f, 0.f, 0.f), FVector(-0.24f, 1.15f, 1.15f));
	Arm.Hand = AddMesh(this, Arm.Lower, TEXT("SM_Ball"), Skin, FVector(31.f, 0.f, 0.f), FVector(0.095f, 0.05f, 0.065f));
}

void ACTTIre::PlaceArm(FArm& Arm, float Side)
{
	const FVector Shoulder(0.f, Side * ShoulderWidth, ShoulderHeight);
	const FVector ToHand = Arm.Target - Shoulder;
	const float Reach = FMath::Clamp(ToHand.Size(), 1.f, ArmLength * 2.f - 0.5f);
	const FVector Forward = ToHand.GetSafeNormal();
	// 팔꿈치는 아래 바깥쪽으로 굽힌다.
	const FVector Bend = FVector::VectorPlaneProject(FVector(-0.3f, Side * 0.8f, -1.f), Forward).GetSafeNormal();
	const FVector Elbow = Shoulder + Forward * Reach * 0.5f + Bend * FMath::Sqrt(FMath::Square(ArmLength) - FMath::Square(Reach * 0.5f));
	Arm.Upper->SetRelativeLocationAndRotation(Shoulder, (Elbow - Shoulder).Rotation());
	Arm.Lower->SetRelativeLocationAndRotation(Elbow, (Shoulder + Forward * Reach - Elbow).Rotation());
}

void ACTTIre::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;

	const FPoseShape Shape = GetShape(Pose, Time);
	const FVector Breath(0.f, 0.f, 0.5f * FMath::Sin(Time * 1.6f));
	Right.Target = FMath::VInterpTo(Right.Target, Shape.RightHand + Breath, DeltaSeconds, PoseSpeed);
	Left.Target = FMath::VInterpTo(Left.Target, Shape.LeftHand + Breath, DeltaSeconds, PoseSpeed);
	PlaceArm(Right, 1.f);
	PlaceArm(Left, -1.f);

	Head->SetRelativeRotation(FMath::RInterpTo(Head->GetRelativeRotation(), Shape.Head, DeltaSeconds, PoseSpeed));
	LongHair->SetRelativeRotation(Head->GetRelativeRotation() * 0.25f);
	Torso->SetRelativeRotation(FMath::RInterpTo(Torso->GetRelativeRotation(), FRotator(-Shape.Lean, 0.f, 0.f), DeltaSeconds, PoseSpeed));
	// 시선을 피할 때는 눈도 같은 쪽으로 흐른다.
	const FVector Look = Pose == ECTTPose::Eyes ? FVector(-0.2f, 1.1f, -0.4f) : FVector::ZeroVector;
	Pupils->SetRelativeLocation(FMath::VInterpTo(Pupils->GetRelativeLocation(), Look, DeltaSeconds, PoseSpeed));
}

ECTTPose ACTTIre::PoseFor(ECTTHabit Habit)
{
	switch (Habit)
	{
	case ECTTHabit::Horn: return ECTTPose::Horn;
	case ECTTHabit::Eyes: return ECTTPose::Eyes;
	case ECTTHabit::Hair: return ECTTPose::Hair;
	default: return ECTTPose::Chain;
	}
}

FVector ACTTIre::GetChainHand() const
{
	// 한 손이 버릇에 쓰이면 다른 손이 사슬을 쥔다.
	const bool bLeftHolds = Pose == ECTTPose::Hair || Pose == ECTTPose::Wait || Pose == ECTTPose::Worry || Pose == ECTTPose::Chain;
	const FArm& Arm = bLeftHolds ? Left : Right;
	return Arm.Hand ? Arm.Hand->GetComponentLocation() : GetActorLocation();
}
