#include "CTTTugRoom.h"
#include "CTTIre.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogCTTTug, Log, All);

namespace
{
	constexpr float NearestX = 95.f;
	constexpr float FarthestX = 640.f;
	constexpr float DoorX = 800.f;
	/** 이보다 오래 고르면 턱을 괴고 초를 센다. */
	constexpr float WaitSeconds = 4.f;
	constexpr float LockDistance = 45.f;
	constexpr float LinkPitch = 7.4f;

	FAutoConsoleCommandWithWorldAndArgs NightCommand(TEXT("CTT.Night"),
		TEXT("그날 밤을 바로 시작합니다. 예: CTT.Night 4 2 (4일차, 버티기 2번)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			for (TActorIterator<ACTTTugRoom> Room(World); Room; ++Room)
			{
				Room->StartNight(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1, Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 0);
			}
		}));
}

ACTTTugRoom::ACTTTugRoom()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetFieldOfView(60.f);
	Camera->SetConstraintAspectRatio(true);
	Camera->SetAspectRatio(16.f / 9.f);

	Chain = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Chain"));
	Chain->SetupAttachment(RootComponent);
	Chain->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	DoorHinge = CreateDefaultSubobject<USceneComponent>(TEXT("DoorHinge"));
	DoorHinge->SetupAttachment(RootComponent);
	DoorHinge->SetRelativeLocation(FVector(DoorX, -55.f, 0.f));
}

void ACTTTugRoom::BeginPlay()
{
	Super::BeginPlay();

	BuildRoom();
	Ire = GetWorld()->SpawnActor<ACTTIre>(GetActorLocation(), GetActorRotation());
	if (APlayerController* Player = GetWorld()->GetFirstPlayerController())
	{
		Player->SetViewTarget(this);
		EnableInput(Player);
		BindKeys();
	}
	StartNight(1, 0);
}

void ACTTTugRoom::BuildRoom()
{
	UMaterialInterface* Stone = ACTTIre::MakeMaterial(this, FLinearColor(0.13f, 0.095f, 0.15f));
	UMaterialInterface* Floor = ACTTIre::MakeMaterial(this, FLinearColor(0.085f, 0.055f, 0.09f));
	UMaterialInterface* Wood = ACTTIre::MakeMaterial(this, FLinearColor(0.15f, 0.045f, 0.045f));
	UMaterialInterface* Iron = ACTTIre::MakeMaterial(this, FLinearColor(0.20f, 0.17f, 0.21f));
	UMaterialInterface* Sigil = ACTTIre::MakeMaterial(this, FLinearColor(0.85f, 0.02f, 0.06f), 2.5f);
	UMaterialInterface* Dawn = ACTTIre::MakeMaterial(this, FLinearColor(0.95f, 0.72f, 0.62f), 2.f);
	UMaterialInterface* Flame = ACTTIre::MakeMaterial(this, FLinearColor(1.f, 0.45f, 0.15f), 5.f);

	auto Box = [this](UMaterialInterface* Material, const FVector& Center, const FVector& Size)
	{
		ACTTIre::AddMesh(this, RootComponent, TEXT("SM_Cube"), Material, Center, Size / 100.f);
	};
	Box(Floor, FVector(250.f, 0.f, -10.f), FVector(1140.f, 700.f, 20.f));
	Box(Stone, FVector(250.f, 0.f, 390.f), FVector(1140.f, 700.f, 20.f));
	Box(Stone, FVector(-310.f, 0.f, 190.f), FVector(20.f, 700.f, 400.f));
	for (const float Side : { -1.f, 1.f })
	{
		Box(Stone, FVector(250.f, Side * 340.f, 190.f), FVector(1140.f, 20.f, 400.f));
		Box(Stone, FVector(DoorX + 10.f, Side * 200.f, 190.f), FVector(20.f, 290.f, 400.f));
		for (const float X : { -220.f, 130.f, 480.f })
		{
			Box(Stone, FVector(X, Side * 300.f, 190.f), FVector(56.f, 56.f, 400.f));
			Box(Iron, FVector(X, Side * 268.f, 214.f), FVector(8.f, 14.f, 10.f));
			ACTTIre::AddMesh(this, RootComponent, TEXT("SM_Ball"), Flame, FVector(X, Side * 266.f, 230.f), FVector(0.08f, 0.08f, 0.17f));
		}
		// 이레 뒤쪽 벽의 장식 기둥
		Box(Wood, FVector(-295.f, Side * 130.f, 190.f), FVector(14.f, 18.f, 400.f));
	}
	Box(Stone, FVector(DoorX + 10.f, 0.f, 320.f), FVector(20.f, 110.f, 160.f));
	Box(Dawn, FVector(DoorX + 60.f, 0.f, 120.f), FVector(4.f, 300.f, 300.f));

	ACTTIre::AddMesh(this, DoorHinge, TEXT("SM_Cube"), Wood, FVector(0.f, 55.f, 120.f), FVector(0.08f, 1.1f, 2.4f));
	for (const float Z : { 50.f, 190.f })
	{
		ACTTIre::AddMesh(this, DoorHinge, TEXT("SM_Cube"), Iron, FVector(-5.f, 50.f, Z), FVector(0.03f, 1.f, 0.1f));
	}
	ACTTIre::AddMesh(this, DoorHinge, TEXT("SM_Ball"), Iron, FVector(-9.f, 98.f, 115.f), FVector(0.09f));

	for (const float Scale : { 1.15f, 1.02f, 0.62f })
	{
		ACTTIre::AddMesh(this, RootComponent, TEXT("SM_Ring"), Sigil, FVector(0.f, 0.f, 0.6f), FVector(Scale, Scale, 0.4f));
	}
	// 시계 눈금 열 개
	for (int32 Mark = 0; Mark < 10; ++Mark)
	{
		const FRotator Turn(0.f, Mark * 36.f, 0.f);
		ACTTIre::AddMesh(this, RootComponent, TEXT("SM_Cube"), Sigil, Turn.RotateVector(FVector(82.f, 0.f, 0.6f)), FVector(0.3f, 0.02f, 0.01f), Turn);
	}

	Chain->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Placeholder/SM_Link.SM_Link")));
	Chain->SetMaterial(0, Iron);
	for (int32 Lock = 0; Lock < FCTTTugMatch::NumLocks; ++Lock)
	{
		Locks.Add(ACTTIre::AddMesh(this, Camera, TEXT("SM_Lock"), ACTTIre::MakeMaterial(this, FLinearColor(0.13f, 0.12f, 0.16f))));
		Locks[Lock]->SetCastShadow(false);
		UStaticMeshComponent* Keyhole = ACTTIre::AddMesh(this, Locks[Lock], TEXT("SM_Ball"), Sigil, FVector(5.f, 0.f, 0.2f), FVector(0.016f, 0.022f, 0.036f));
		Keyhole->SetCastShadow(false);
	}

	auto Light = [this](const FVector& Location, const FLinearColor& Color, float Candelas, float Radius, bool bShadow)
	{
		UPointLightComponent* Lamp = NewObject<UPointLightComponent>(this);
		Lamp->SetupAttachment(RootComponent);
		Lamp->SetRelativeLocation(Location);
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity(Candelas);
		Lamp->SetLightColor(Color);
		Lamp->SetAttenuationRadius(Radius);
		Lamp->SetCastShadows(bShadow);
		Lamp->RegisterComponent();
	};
	Light(FVector(190.f, 120.f, 270.f), FLinearColor(0.95f, 0.82f, 1.f), 26.f, 900.f, true);
	Light(FVector(-150.f, 0.f, 210.f), FLinearColor(1.f, 0.12f, 0.2f), 12.f, 520.f, false);
	Light(FVector(500.f, -120.f, 250.f), FLinearColor(1.f, 0.6f, 0.42f), 12.f, 800.f, false);

	FPostProcessSettings& Look = Camera->PostProcessSettings;
	Look.bOverride_AutoExposureMinBrightness = Look.bOverride_AutoExposureMaxBrightness = true;
	Look.AutoExposureMinBrightness = Look.AutoExposureMaxBrightness = 1.f;
	Look.bOverride_AutoExposureBias = true;
	Look.AutoExposureBias = 0.f;
	Look.bOverride_VignetteIntensity = true;
	Look.VignetteIntensity = 0.7f;
	Look.bOverride_MotionBlurAmount = true;
	Look.MotionBlurAmount = 0.f;
	Look.AddBlendable(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Placeholder/M_Toon.M_Toon")), 1.f);
}

void ACTTTugRoom::BindKeys()
{
	const FKey Numbers[] = { EKeys::One, EKeys::Two, EKeys::Three };
	for (int32 Lock = 0; Lock < FCTTTugMatch::NumLocks; ++Lock)
	{
		FInputKeyBinding Binding(FInputChord(Numbers[Lock]), IE_Pressed);
		Binding.KeyDelegate.GetDelegateForManualSet().BindWeakLambda(this, [this, Lock] { OpenLock(Lock); });
		InputComponent->KeyBindings.Add(Binding);
	}
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ACTTTugRoom::ClickLock);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ACTTTugRoom::PressConfirm);
	InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ACTTTugRoom::PressTrick);
}

void ACTTTugRoom::StartNight(int32 Day, int32 BraceLevel)
{
	Night = FCTTTugNight(FMath::Clamp(Day, 1, FCTTTugMatch::LastDay), BraceLevel, FMath::Rand32());
	Notes.Reset();
	NightsLost = 0;
	ShownPosition = static_cast<float>(Night.Match.Position) / Night.Match.ChainLength();
	BeginRound();
}

void ACTTTugRoom::BeginRound()
{
	RoundTime = 0.f;
	Moved = 0;
}

void ACTTTugRoom::OpenLock(int32 Lock)
{
	const int32 OldPosition = Night.Match.Position;
	if (!Night.Open(Lock))
	{
		return;
	}
	Moved = Night.Match.Position - OldPosition;

	// 버릇의 뜻은 풀어 쓰지 않는다. 알아채는 것은 플레이어의 몫이다.
	static const TCHAR* Names[] = { TEXT("뿔 만지기"), TEXT("시선 피하기"), TEXT("머리카락 넘기기"), TEXT("사슬 감기") };
	FString Shown;
	for (const ECTTHabit Habit : Night.Match.Habits)
	{
		Shown += (Shown.IsEmpty() ? TEXT("") : TEXT(" + ")) + FString(Names[static_cast<int32>(Habit)]);
	}
	Notes.Add(FString::Printf(TEXT("%s, 권한 것은 힘 %d"),
		Shown.IsEmpty() ? TEXT("버릇 없음") : *Shown, Night.Match.Force(Night.Match.ClaimedLock)));
	LogMatch();
}

void ACTTTugRoom::AnswerSwap(bool bSwap)
{
	const int32 OldPosition = Night.Match.Position;
	if (Night.AnswerSwap(bSwap))
	{
		Moved = Night.Match.Position - OldPosition;
		LogMatch();
	}
}

void ACTTTugRoom::Brace()
{
	Night.Match.Brace();
}

void ACTTTugRoom::Continue()
{
	switch (Night.Match.Phase)
	{
	case ECTTTugPhase::RoundOver:
		Night.Match.DealRound();
		break;
	case ECTTTugPhase::Won:
	case ECTTTugPhase::Lost:
		if (Night.IsWon())
		{
			// 1단계에는 다음 날이 없어서 같은 밤을 새로 시작한다.
			StartNight(Night.Match.Day, 0);
			return;
		}
		if (Night.IsLost())
		{
			++NightsLost;
			Notes.Reset();
		}
		Night.NextMatch();
		break;
	default:
		return;
	}
	BeginRound();
}

void ACTTTugRoom::RestartNight()
{
	if (Night.Match.Phase == ECTTTugPhase::Lost)
	{
		Night.Restart();
		Notes.Reset();
		BeginRound();
	}
}

bool ACTTTugRoom::IsWaiting() const
{
	return Night.Match.Phase == ECTTTugPhase::Pick && RoundTime >= WaitSeconds;
}

void ACTTTugRoom::PressConfirm()
{
	// 바꿔치기를 묻는 중이면 그대로 두고, 고르는 중이면 아무것도 하지 않는다.
	if (Night.Match.Phase == ECTTTugPhase::Swap)
	{
		AnswerSwap(false);
	}
	else
	{
		Continue();
	}
}

void ACTTTugRoom::PressTrick()
{
	if (Night.Match.Phase == ECTTTugPhase::Swap)
	{
		AnswerSwap(true);
	}
	else
	{
		Brace();
	}
}

void ACTTTugRoom::LogMatch() const
{
	static const TCHAR* Phases[] = { TEXT("Pick"), TEXT("Swap"), TEXT("RoundOver"), TEXT("Won"), TEXT("Lost") };
	UE_LOG(LogCTTTug, Display, TEXT("%s %d/%d, wins %d, losses %d"), Phases[static_cast<int32>(Night.Match.Phase)],
		Night.Match.Position, Night.Match.ChainLength(), Night.Wins, Night.Losses);
}

int32 ACTTTugRoom::FindLockUnderMouse() const
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	FVector2D Mouse;
	if (Night.Match.Phase != ECTTTugPhase::Pick || !Player || !Player->GetMousePosition(Mouse.X, Mouse.Y))
	{
		return INDEX_NONE;
	}
	for (int32 Lock = 0; Lock < Locks.Num(); ++Lock)
	{
		const FVector Center = Locks[Lock]->GetComponentLocation();
		FVector2D Middle, Edge;
		if (Player->ProjectWorldLocationToScreen(Center, Middle)
			&& Player->ProjectWorldLocationToScreen(Center + Camera->GetRightVector() * 3.f, Edge)
			&& FVector2D::Distance(Middle, Mouse) < FVector2D::Distance(Middle, Edge))
		{
			return Lock;
		}
	}
	return INDEX_NONE;
}

void ACTTTugRoom::ClickLock()
{
	OpenLock(FindLockUnderMouse());
}

void ACTTTugRoom::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	RoundTime += DeltaSeconds;
	ChoosePose();
	PlaceCamera(DeltaSeconds);
	PlaceLocks(DeltaSeconds);
	PlaceChain();
}

void ACTTTugRoom::ChoosePose()
{
	const FCTTTugMatch& Match = Night.Match;
	const bool bDanger = Match.Position <= Match.ChainLength() * 0.3f;
	switch (Match.Phase)
	{
	case ECTTTugPhase::Pick:
		// 버릇이 둘이면 1초씩 번갈아 보인다.
		Ire->Pose = IsWaiting() ? ECTTPose::Wait
			: Match.Habits.Num() > 0 ? ACTTIre::PoseFor(Match.Habits[static_cast<int32>(RoundTime) % Match.Habits.Num()])
			: ECTTPose::Calm;
		break;
	case ECTTTugPhase::Swap:
	case ECTTTugPhase::Lost:
		Ire->Pose = ECTTPose::Near;
		break;
	case ECTTTugPhase::Won:
		Ire->Pose = Match.Day <= 2 ? ECTTPose::Calm : Match.Day <= 5 ? ECTTPose::Tense : ECTTPose::Worry;
		break;
	default:
		Ire->Pose = Moved < 0 ? (bDanger ? ECTTPose::Near : ECTTPose::Worry)
			: Moved > 0 && Match.Position >= Match.ChainLength() * 0.75f ? ECTTPose::Tense
			: ECTTPose::Calm;
		break;
	}
}

void ACTTTugRoom::PlaceCamera(float DeltaSeconds)
{
	const FCTTTugMatch& Match = Night.Match;
	ShownPosition = FMath::FInterpTo(ShownPosition, static_cast<float>(Match.Position) / Match.ChainLength(), DeltaSeconds, 3.f);
	DoorLook = FMath::FInterpTo(DoorLook, Match.Phase == ECTTTugPhase::Won ? 1.f : 0.f, DeltaSeconds, 2.5f);

	const FVector Eye(FMath::Lerp(NearestX, FarthestX, ShownPosition), 0.f, 146.f);
	const FVector IreFocus(0.f, 0.f, FMath::Lerp(148.f, 106.f, ShownPosition));
	const FVector DoorFocus(DoorX, 0.f, 100.f);
	const FRotator ToIre = (IreFocus - Eye).Rotation(), ToDoor = (DoorFocus - Eye).Rotation();
	Camera->SetRelativeLocationAndRotation(Eye,
		FRotator(FMath::Lerp(ToIre.Pitch, ToDoor.Pitch, DoorLook), 180.f * (1.f - DoorLook), 0.f));
	DoorHinge->SetRelativeRotation(FRotator(0.f, -72.f * FMath::Max(0.f, DoorLook * 2.f - 1.f), 0.f));
}

void ACTTTugRoom::PlaceLocks(float DeltaSeconds)
{
	const FCTTTugMatch& Match = Night.Match;
	const int32 Hovered = FindLockUnderMouse();
	for (int32 Lock = 0; Lock < Locks.Num(); ++Lock)
	{
		const bool bPicking = Match.Phase == ECTTTugPhase::Pick;
		// 권한 자물쇠는 이레 쪽에서 살짝 내밀어 준다.
		const float Raise = (bPicking && Lock == Match.ClaimedLock ? 1.6f : 0.f) + (Lock == Hovered ? 1.f : 0.f)
			+ (!bPicking && Lock == Match.MyLock ? 1.6f : 0.f) + 0.25f * FMath::Sin(GetWorld()->GetTimeSeconds() * 1.7f + Lock * 2.f);
		const FVector Target(LockDistance, (Lock - 1) * 11.6f, -5.4f + Raise * 0.7f);
		Locks[Lock]->SetRelativeLocation(FMath::VInterpTo(Locks[Lock]->GetRelativeLocation(), Target, DeltaSeconds, 8.f));
		Locks[Lock]->SetRelativeRotation(FRotator(0.f, 180.f + (Lock == Hovered ? 14.f * FMath::Sin(GetWorld()->GetTimeSeconds() * 5.f) : 0.f), 0.f));
		Locks[Lock]->SetRelativeScale3D(FVector(0.305f));
		Locks[Lock]->SetVisibility(Match.Phase != ECTTTugPhase::Won, true);
	}
}

void ACTTTugRoom::PlaceChain()
{
	const FVector Hers = Ire->GetChainHand();
	const FVector Mine = Camera->GetComponentLocation() + FVector(-34.f, -13.f, -17.f);
	const float Length = FVector::Distance(Hers, Mine);
	const float Sag = Night.Match.Phase == ECTTTugPhase::Pick ? Length * 0.09f : Length * 0.02f;
	const int32 Count = FMath::Max(2, FMath::RoundToInt32(Length * 1.02f / LinkPitch));
	auto PointAt = [&](float Alpha) { return FMath::Lerp(Hers, Mine, Alpha) - FVector(0.f, 0.f, Sag * 4.f * Alpha * (1.f - Alpha)); };

	TArray<FTransform> Links;
	Links.Reserve(Count);
	for (int32 Link = 0; Link < Count; ++Link)
	{
		const FVector From = PointAt(static_cast<float>(Link) / Count), To = PointAt(static_cast<float>(Link + 1) / Count);
		FRotator Turn = (To - From).Rotation();
		Turn.Roll = Link % 2 ? 90.f : 0.f;
		Links.Emplace(Turn, (From + To) * 0.5f);
	}
	Chain->ClearInstances();
	Chain->AddInstances(Links, false, true);
}
