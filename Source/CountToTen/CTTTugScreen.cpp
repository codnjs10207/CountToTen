#include "CTTTugScreen.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	// 줄다리기 프로토타입의 색
	const FLinearColor Background(FColor(0x12, 0x0f, 0x18));
	const FLinearColor Panel(FColor(0x38, 0x2f, 0x48));
	const FLinearColor Ink(FColor(0xef, 0xe8, 0xf4));
	const FLinearColor Dim(FColor(0x9b, 0x90, 0xa8));
	const FLinearColor Flame(FColor(0xff, 0xb3, 0x47));

	TSharedRef<STextBlock> MakeText(TAttribute<FText> Text, int32 Size, const FLinearColor& Color, bool bWrap = true)
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", Size))
			.ColorAndOpacity(Color)
			.Justification(ETextJustify::Center)
			.AutoWrapText(bWrap);
	}

	TSharedRef<SButton> MakeButton(TAttribute<FText> Text, TFunction<void()> OnClick)
	{
		return SNew(SButton)
			.ContentPadding(FMargin(24.f, 12.f))
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.OnClicked_Lambda([OnClick] { OnClick(); return FReply::Handled(); })
			[
				MakeText(Text, 18, Ink, false)
			];
	}
}

void SCTTTugScreen::Construct(const FArguments& InArgs)
{
	auto ShowIn = [this](TFunction<bool(ECTTTugPhase)> Matches)
	{
		return TAttribute<EVisibility>::CreateLambda([this, Matches] { return Matches(Match.Phase) ? EVisibility::Visible : EVisibility::Collapsed; });
	};
	const TAttribute<EVisibility> InSwap = ShowIn([](ECTTTugPhase Phase) { return Phase == ECTTTugPhase::Swap; });
	const TAttribute<EVisibility> AfterPull = ShowIn([](ECTTTugPhase Phase) { return Phase > ECTTTugPhase::Swap; });

	TSharedRef<SHorizontalBox> Locks = SNew(SHorizontalBox);
	for (int32 Lock = 0; Lock < FCTTTugMatch::NumLocks; ++Lock)
	{
		Locks->AddSlot().Padding(8.f, 0.f)[MakeLock(Lock)];
	}

	TSharedRef<SButton> SwapButton = MakeButton(INVTEXT("바꿔치기"), [this] { AnswerSwap(true); });
	TSharedRef<SButton> KeepButton = MakeButton(INVTEXT("그대로"), [this] { AnswerSwap(false); });
	TSharedRef<SButton> ContinueButton = MakeButton(TAttribute<FText>::CreateLambda([this]
	{
		return Match.Phase == ECTTTugPhase::RoundOver ? INVTEXT("다음 자물쇠") : INVTEXT("다시 하기");
	}), [this] { Continue(); });
	SwapButton->SetVisibility(InSwap);
	KeepButton->SetVisibility(InSwap);
	ContinueButton->SetVisibility(AfterPull);

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(Background)
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SNew(SScaleBox)
			.Stretch(EStretch::ScaleToFit)
			[
				SNew(SBox)
				.WidthOverride(1120.f)
				.HeightOverride(700.f)
				.Padding(24.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[MakeText(INVTEXT("1일차 밤"), 14, Dim)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 20.f, 0.f, 0.f)[MakeText(TAttribute<FText>::CreateSP(this, &SCTTTugScreen::GetSpeech), 24, Ink)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 24.f)[MakeText(TAttribute<FText>::CreateSP(this, &SCTTTugScreen::GetHabit), 18, Dim)]
					+ SVerticalBox::Slot().AutoHeight()[MakeChain()]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 24.f)[SNew(SBox).HeightOverride(140.f)[Locks]]
					+ SVerticalBox::Slot().AutoHeight()[MakeText(TAttribute<FText>::CreateSP(this, &SCTTTugScreen::GetGuide), 18, Ink)]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 12.f)
					[
						SNew(SBox).HeightOverride(56.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)[SwapButton]
							+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)[KeepButton]
							+ SHorizontalBox::Slot().AutoWidth()[ContinueButton]
						]
					]
					+ SVerticalBox::Slot().FillHeight(1.f).VAlign(VAlign_Bottom)[MakeText(TAttribute<FText>::CreateSP(this, &SCTTTugScreen::GetNotes), 14, Dim)]
				]
			]
		]
	];
}

TSharedRef<SWidget> SCTTTugScreen::MakeChain()
{
	TSharedRef<SHorizontalBox> Chain = SNew(SHorizontalBox);
	Chain->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f)[MakeText(INVTEXT("이레"), 18, Ink)];
	for (int32 Cell = 0; Cell <= FCTTTugMatch::ChainLength; ++Cell)
	{
		Chain->AddSlot().Padding(3.f, 0.f)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor_Lambda([this, Cell] { return FSlateColor(Cell == Match.Position ? Flame : Panel); })
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.Padding(0.f, 6.f)
			[
				MakeText(TAttribute<FText>::CreateLambda([this, Cell] { return Cell == Match.Position ? INVTEXT("나") : INVTEXT(" "); }), 18, Background)
			]
		];
	}
	Chain->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f)[MakeText(INVTEXT("문"), 18, Ink)];
	return Chain;
}

TSharedRef<SWidget> SCTTTugScreen::MakeLock(int32 Lock)
{
	TSharedRef<SButton> Button = MakeButton(TAttribute<FText>::CreateSP(this, &SCTTTugScreen::GetLockText, Lock), [this, Lock] { OpenLock(Lock); });
	// 비활성화하면 드러난 힘까지 흐려져서, 누르는 것만 막는다.
	Button->SetVisibility(TAttribute<EVisibility>::CreateLambda([this]
	{
		return Match.Phase == ECTTTugPhase::Pick ? EVisibility::Visible : EVisibility::HitTestInvisible;
	}));
	return Button;
}

void SCTTTugScreen::OpenLock(int32 Lock)
{
	const int32 OldPosition = Match.Position;
	if (!Match.Open(Lock))
	{
		return;
	}
	Moved = Match.Position - OldPosition;
	// 버릇의 뜻은 풀어 쓰지 않는다. 알아채는 것은 플레이어의 몫이다.
	Notes.Add(FString::Printf(TEXT("%s, 권한 것은 힘 %d"),
		Match.bTouchesHorn ? TEXT("뿔 만지기") : TEXT("버릇 없음"), Match.Forces[Match.ClaimedLock]));
}

void SCTTTugScreen::AnswerSwap(bool bSwap)
{
	const int32 OldPosition = Match.Position;
	if (Match.AnswerSwap(bSwap))
	{
		Moved = Match.Position - OldPosition;
	}
}

void SCTTTugScreen::Continue()
{
	if (Match.Phase == ECTTTugPhase::RoundOver)
	{
		Match.DealRound();
	}
	else
	{
		Match = FCTTTugMatch(FMath::Rand32());
	}
}

FText SCTTTugScreen::GetSpeech() const
{
	switch (Match.Phase)
	{
	case ECTTTugPhase::Pick:
		return FText::Format(INVTEXT("“{0}번이 제일 세. 나 못 믿어?”"), Match.ClaimedLock + 1);
	case ECTTTugPhase::Swap:
		return INVTEXT("“…손이 빨라졌네.”");
	case ECTTTugPhase::Won:
		return INVTEXT("“나한테서 벗어날 수 있을 줄 알았어?”");
	case ECTTTugPhase::Lost:
		return INVTEXT("“잡았다. 괜찮아, 밤은 다시 시작하면 되니까.”");
	default:
		return Moved > 0 ? INVTEXT("“가지 마. 그렇게 세게 당기면 손목이 아파.”") : INVTEXT("“조금 더 가까워졌다.”");
	}
}

FText SCTTTugScreen::GetHabit() const
{
	if (Match.Phase != ECTTTugPhase::Pick)
	{
		return INVTEXT(" ");
	}
	return Match.bTouchesHorn ? INVTEXT("이레가 부러진 뿔을 만진다.") : INVTEXT("이레가 나를 가만히 본다.");
}

FText SCTTTugScreen::GetGuide() const
{
	if (Match.Phase == ECTTTugPhase::Pick)
	{
		return INVTEXT("자물쇠에는 힘 1, 2, 3이 하나씩 있습니다. 내가 하나를 열면 이레가 남은 것에서 고르고, 더 센 쪽으로 차이만큼 움직입니다.");
	}
	if (Match.Phase == ECTTTugPhase::Swap)
	{
		return FText::Format(INVTEXT("이대로면 이레에게서 {0}칸. 이레와 자물쇠를 바꿔치기할 수 있습니다. (판마다 한 번)"),
			FMath::Max(Match.Position + Match.Forces[Match.MyLock] - Match.Forces[Match.HerLock], 0));
	}

	const FText Pulled = FText::Format(INVTEXT("{0} 쪽으로 {1}칸."), Moved > 0 ? INVTEXT("문") : INVTEXT("이레"), FMath::Abs(Moved));
	if (Match.Phase == ECTTTugPhase::Won)
	{
		return FText::Format(INVTEXT("{0} 문에 닿았습니다. 승리!"), Pulled);
	}
	if (Match.Phase == ECTTTugPhase::Lost)
	{
		return FText::Format(INVTEXT("{0} 이레에게 끌려갔습니다. 패배."), Pulled);
	}
	return Pulled;
}

FText SCTTTugScreen::GetNotes() const
{
	if (Notes.IsEmpty())
	{
		return INVTEXT("수첩: 아직 비어 있다. 이레를 잘 보자.");
	}
	const int32 Shown = FMath::Min(Notes.Num(), 4);
	return FText::FromString(TEXT("수첩\n") + FString::Join(MakeArrayView(Notes).Right(Shown), TEXT("\n")));
}

FText SCTTTugScreen::GetLockText(int32 Lock) const
{
	if (Match.Phase == ECTTTugPhase::Pick)
	{
		return FText::Format(INVTEXT("{0}번\n?\n{1}"), Lock + 1, Lock == Match.ClaimedLock ? INVTEXT("이레가 권함") : INVTEXT(" "));
	}
	return FText::Format(INVTEXT("{0}번\n힘 {1}\n{2}"), Lock + 1, Match.Forces[Lock],
		Lock == Match.MyLock ? INVTEXT("나") : Lock == Match.HerLock ? INVTEXT("이레") : INVTEXT(" "));
}
