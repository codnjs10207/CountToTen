#include "CTTTugScreen.h"
#include "CTTTugRoom.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	// 줄다리기 프로토타입의 색
	const FLinearColor Shade(FColor(0x12, 0x0f, 0x18, 0xc8));
	const FLinearColor Ink(FColor(0xf1, 0xe9, 0xef));
	const FLinearColor Dim(FColor(0xb5, 0xa8, 0xb5));
	const FLinearColor Red(FColor(0xe8, 0x28, 0x4a));

	constexpr float ScreenWidth = 1600.f;
	constexpr float ScreenHeight = 900.f;
	constexpr float TrackWidth = 760.f;

	TSharedRef<STextBlock> MakeText(TAttribute<FText> Text, int32 Size, const FLinearColor& Color, ETextJustify::Type Justify = ETextJustify::Center)
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", Size))
			.ColorAndOpacity(Color)
			.ShadowOffset(FVector2D(1.5f, 1.5f))
			.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f))
			.Justification(Justify);
	}

	/** 이레의 대사. 앞에서부터 1~2일차, 3~5일차, 6~7일차 */
	FText ByEra(int32 Day, const FText& Early, const FText& Middle, const FText& Late)
	{
		return Day <= 2 ? Early : Day <= 5 ? Middle : Late;
	}
}

void SCTTTugScreen::Construct(const FArguments& InArgs, ACTTTugRoom* InRoom)
{
	Room = InRoom;

	TSharedRef<SConstraintCanvas> Canvas = SNew(SConstraintCanvas);
	auto Place = [&Canvas](float X, float Y, float Width, float Height, TSharedRef<SWidget> Widget)
	{
		Canvas->AddSlot().Anchors(FAnchors(0.f)).Alignment(FVector2D(0.f, 0.f)).Offset(FMargin(X, Y, Width, Height))[Widget];
	};

	Place(40.f, 28.f, 340.f, 40.f, MakeText(TAttribute<FText>::CreateSP(this, &SCTTTugScreen::GetHeader), 16, Dim, ETextJustify::Left));
	Place(40.f, 70.f, 380.f, 260.f, MakeText(TAttribute<FText>::CreateSP(this, &SCTTTugScreen::GetNotes), 14, Dim, ETextJustify::Left));
	Place((ScreenWidth - TrackWidth) / 2.f, 24.f, TrackWidth, 60.f, MakeTrack());
	for (int32 Lock = 0; Lock < FCTTTugMatch::NumLocks; ++Lock)
	{
		// 자물쇠는 카메라 앞에 고정이라 글자 자리도 고정이다.
		Place(ScreenWidth / 2.f + (Lock - 1) * 358.f - 170.f, 662.f, 340.f, 64.f,
			MakeText(TAttribute<FText>::CreateSP(this, &SCTTTugScreen::GetLockText, Lock), 16, Ink));
	}
	Place(0.f, 738.f, ScreenWidth, 162.f,
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(Shade)
		.Padding(FMargin(24.f, 12.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[MakeText(TAttribute<FText>::CreateSP(this, &SCTTTugScreen::GetSpeech), 24, Ink)]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)[MakeText(TAttribute<FText>::CreateSP(this, &SCTTTugScreen::GetGuide), 15, Dim)]
			+ SVerticalBox::Slot().FillHeight(1.f).HAlign(HAlign_Center).VAlign(VAlign_Bottom)[MakeButtons()]
		]);

	// 빈 곳을 누르면 뒤의 3D 자물쇠가 눌린다.
	SetVisibility(EVisibility::SelfHitTestInvisible);
	Canvas->SetVisibility(EVisibility::SelfHitTestInvisible);
	ChildSlot
	[
		SNew(SScaleBox)
		.Stretch(EStretch::ScaleToFit)
		.Visibility(EVisibility::SelfHitTestInvisible)
		[
			SNew(SBox)
			.WidthOverride(ScreenWidth)
			.HeightOverride(ScreenHeight)
			.Visibility(EVisibility::SelfHitTestInvisible)
			[
				Canvas
			]
		]
	];
}

TSharedRef<SWidget> SCTTTugScreen::MakeTrack()
{
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	return SNew(SVerticalBox)
		.Visibility(EVisibility::HitTestInvisible)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[MakeText(INVTEXT("이레"), 14, Ink)]
			+ SHorizontalBox::Slot().FillWidth(1.f)[MakeText(TAttribute<FText>::CreateLambda([this]
			{
				const FText Steps = FText::Format(INVTEXT("{0} / {1}칸"), GetMatch().Position, GetMatch().ChainLength());
				return GetMatch().HerPull() > 0 ? FText::Format(INVTEXT("{0}   (이레의 팔심 +{1})"), Steps, GetMatch().HerPull()) : Steps;
			}), 14, Dim)]
			+ SHorizontalBox::Slot().AutoWidth()[MakeText(INVTEXT("문"), 14, Ink)]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)
		[
			SNew(SBox)
			.HeightOverride(6.f)
			.WidthOverride(TrackWidth)
			[
				SNew(SBorder)
				.BorderImage(White)
				.BorderBackgroundColor(Shade)
				.HAlign(HAlign_Left)
				.Padding(0.f)
				[
					SNew(SBox)
					.WidthOverride(TAttribute<FOptionalSize>::CreateLambda([this]
					{
						return FOptionalSize(TrackWidth * GetMatch().Position / GetMatch().ChainLength());
					}))
					[
						SNew(SImage).Image(White).ColorAndOpacity(Red)
					]
				]
			]
		];
}

TSharedRef<SWidget> SCTTTugScreen::MakeButtons()
{
	TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox);
	auto Add = [this, &Buttons](TAttribute<FText> Text, TFunction<bool()> IsShown, void (*OnClick)(ACTTTugRoom&))
	{
		Buttons->AddSlot().AutoWidth().Padding(6.f, 0.f)
		[
			SNew(SButton)
			// 누른 뒤에도 숫자 키가 방으로 가게 한다.
			.IsFocusable(false)
			.ContentPadding(FMargin(20.f, 6.f))
			.Visibility(TAttribute<EVisibility>::CreateLambda([IsShown] { return IsShown() ? EVisibility::Visible : EVisibility::Collapsed; }))
			.OnClicked_Lambda([this, OnClick]
			{
				if (Room.IsValid())
				{
					OnClick(*Room);
				}
				return FReply::Handled();
			})
			[
				MakeText(Text, 16, Ink)
			]
		];
	};
	Add(TAttribute<FText>::CreateLambda([this] { return FText::Format(INVTEXT("버티기 (Space, 남은 횟수 {0})"), GetMatch().BraceLeft); }),
		[this] { return GetMatch().Phase == ECTTTugPhase::Pick && GetMatch().BraceLeft > 0; }, [](ACTTTugRoom& R) { R.Brace(); });
	Add(INVTEXT("바꿔치기 (Space)"), [this] { return GetMatch().Phase == ECTTTugPhase::Swap; }, [](ACTTTugRoom& R) { R.AnswerSwap(true); });
	Add(INVTEXT("그대로 (Enter)"), [this] { return GetMatch().Phase == ECTTTugPhase::Swap; }, [](ACTTTugRoom& R) { R.AnswerSwap(false); });
	Add(TAttribute<FText>::CreateSP(this, &SCTTTugScreen::GetContinueText),
		[this] { return GetMatch().Phase > ECTTTugPhase::Swap; }, [](ACTTTugRoom& R) { R.Continue(); });
	Add(INVTEXT("이 밤을 처음부터"),
		[this] { return GetMatch().Phase == ECTTTugPhase::Lost && !GetNight().IsLost(); }, [](ACTTTugRoom& R) { R.RestartNight(); });
	return Buttons;
}

const FCTTTugNight& SCTTTugScreen::GetNight() const
{
	return Room.IsValid() ? Room->GetNight() : Empty;
}

FText SCTTTugScreen::GetHeader() const
{
	return FText::Format(INVTEXT("{0}일차 밤   {1}승 {2}패"), GetMatch().Day, GetNight().Wins, GetNight().Losses);
}

FText SCTTTugScreen::GetContinueText() const
{
	return GetMatch().Phase == ECTTTugPhase::RoundOver ? INVTEXT("다음 자물쇠 (Enter)")
		: GetNight().IsWon() || GetNight().IsLost() ? INVTEXT("밤을 다시 시작 (Enter)")
		: INVTEXT("다음 판 (Enter)");
}

FText SCTTTugScreen::GetSpeech() const
{
	const FCTTTugMatch& Match = GetMatch();
	const int32 Moved = Room.IsValid() ? Room->GetMoved() : 0;
	const int32 Left = Match.ChainLength() - Match.Position;
	switch (Match.Phase)
	{
	case ECTTTugPhase::Pick:
		if (Room.IsValid() && Room->IsWaiting())
		{
			return ByEra(Match.Day, INVTEXT("“셋, 넷. 괜찮아, 열까지는 기다려.”"), INVTEXT("“일곱. 어제보다 오래 보네.”"), INVTEXT("“아홉. …아홉 반.”"));
		}
		return ByEra(Match.Day, INVTEXT("“이게 제일 세. 믿어도 되고.”"), INVTEXT("“이게 제일 세.”"), INVTEXT("“이게 제일 세. …나 보고 골라 줘.”"));
	case ECTTTugPhase::Won:
	{
		static const FText Lines[FCTTTugMatch::LastDay] = {
			INVTEXT("“나한테서 벗어날 수 있을 줄 알았어?”"), INVTEXT("“운이 좋았네. 내일도 그럴까?”"),
			INVTEXT("“…방금, 문 열리는 줄 알고 웃었지?”"), INVTEXT("“그렇게까지 나에게서 벗어나고 싶은 거야?”"),
			INVTEXT("“또 문만 보네. 나는 안 보고.”"), INVTEXT("“이제 그만 포기해.”"), INVTEXT("“…제발, 거기서 멈춰.”") };
		return Lines[Match.Day - 1];
	}
	case ECTTTugPhase::Lost:
		return ByEra(Match.Day, INVTEXT("“하나. 오늘은 내가 먼저네.”"), INVTEXT("“또 왔네. 몇 번째인지 알려 줄까?”"), INVTEXT("“이겼는데… 왜 네 얼굴부터 보게 되지.”"));
	case ECTTTugPhase::RoundOver:
		if (Moved < 0)
		{
			return Match.Position <= Match.ChainLength() * 0.3f
				? ByEra(Match.Day, INVTEXT("“이제 숨소리도 셀 수 있어.”"), INVTEXT("“한 걸음만 더 오면, 그만 세도 되겠다.”"), INVTEXT("“이렇게 가까우면 셀 게 없네.”"))
				: ByEra(Match.Day, INVTEXT("“아팠어? 셋 셀 동안만 쉬어.”"), INVTEXT("“넘어질 뻔했네. 내가 잡고 있어서 다행이지.”"), INVTEXT("“…미안. 너무 세게 당겼어.”"));
		}
		if (Moved > 0 && Match.Position >= Match.ChainLength() * 0.75f)
		{
			return ByEra(Match.Day, FText::Format(INVTEXT("“{0}걸음 남았네. 잘 세고 있지?”"), Left), FText::Format(INVTEXT("“…{0}걸음.”"), Left), INVTEXT("“몇 걸음인지, 오늘은 말 안 할래.”"));
		}
		return INVTEXT("“…”");
	default:
		return INVTEXT(" ");
	}
}

FText SCTTTugScreen::GetGuide() const
{
	const FCTTTugMatch& Match = GetMatch();
	if (Match.Phase == ECTTTugPhase::Pick)
	{
		return INVTEXT("자물쇠의 힘은 1, 2, 3 중 하나씩. 내가 하나를 열면 이레가 남은 것에서 고르고, 센 쪽으로 차이만큼 끌려갑니다. (마우스 또는 1, 2, 3)");
	}
	if (Match.Phase == ECTTTugPhase::Swap)
	{
		return FText::Format(INVTEXT("이대로면 이레에게서 {0}칸. 이레와 자물쇠를 바꿔치기할 수 있습니다. (판마다 한 번)"),
			Match.PositionAfter(Match.MyLock, Match.HerLock));
	}

	const int32 Moved = Room.IsValid() ? Room->GetMoved() : 0;
	const FText Pulled = Moved == 0 ? INVTEXT("제자리.")
		: FText::Format(INVTEXT("{0} 쪽으로 {1}칸."), Moved > 0 ? INVTEXT("문") : INVTEXT("이레"), FMath::Abs(Moved));
	if (Match.Phase == ECTTTugPhase::Won)
	{
		const FText Result = !GetNight().IsWon() ? INVTEXT("한 판 더 이기면 이 밤이 끝납니다.")
			: GetNight().HasClue() ? INVTEXT("밤이 끝났습니다. 한 판도 지지 않아 단서를 얻었습니다.")
			: INVTEXT("밤이 끝났습니다. 한 판을 져서 단서는 없습니다.");
		return FText::Format(INVTEXT("{0} 문에 닿았습니다. {1}"), Pulled, Result);
	}
	if (Match.Phase == ECTTTugPhase::Lost)
	{
		return FText::Format(INVTEXT("{0} 이레에게 끌려갔습니다. {1}"), Pulled,
			GetNight().IsLost() ? INVTEXT("이 밤을 처음부터 다시 합니다.") : INVTEXT("이어 가거나, 단서를 노려 밤을 처음부터 다시 할 수 있습니다."));
	}
	return Pulled;
}

FText SCTTTugScreen::GetNotes() const
{
	if (!Room.IsValid() || Room->GetNotes().IsEmpty())
	{
		return INVTEXT("수첩: 아직 비어 있다. 이레를 잘 보자.");
	}
	const TArray<FString>& Notes = Room->GetNotes();
	const int32 Shown = FMath::Min(Notes.Num(), 6);
	return FText::FromString(TEXT("수첩\n") + FString::Join(MakeArrayView(Notes).Right(Shown), TEXT("\n")));
}

FText SCTTTugScreen::GetLockText(int32 Lock) const
{
	const FCTTTugMatch& Match = GetMatch();
	if (Match.Phase == ECTTTugPhase::Won)
	{
		return FText::GetEmpty();
	}
	if (Match.Phase == ECTTTugPhase::Pick)
	{
		return FText::Format(INVTEXT("{0}번\n{1}"), Lock + 1, Lock == Match.ClaimedLock ? INVTEXT("이레가 권함") : INVTEXT(" "));
	}
	return FText::Format(INVTEXT("{0}번, 힘 {1}\n{2}"), Lock + 1, Match.Force(Lock),
		Lock == Match.MyLock ? INVTEXT("내가 엶") : Lock == Match.HerLock ? INVTEXT("이레가 엶") : INVTEXT(" "));
}
