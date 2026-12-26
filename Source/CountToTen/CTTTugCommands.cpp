#include "CTTTugMatch.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Optional.h"

DEFINE_LOG_CATEGORY_STATIC(LogCTTTug, Log, All);

namespace
{
	// shortcut: 콘솔 확인용이라 판이 전역에 하나뿐이다. UI를 붙일 때 GameMode로 옮긴다.
	TOptional<FCTTTugMatch> Match;

	void LogRound()
	{
		UE_LOG(LogCTTTug, Display, TEXT("── 이레에게서 %d / %d칸 ──"), Match->Position, FCTTTugMatch::ChainLength);
		UE_LOG(LogCTTTug, Display, TEXT("이레: \"%d번이 제일 세. 나 못 믿어?\""), Match->ClaimedLock + 1);
		UE_LOG(LogCTTTug, Display, TEXT("%s"), Match->bTouchesHorn ? TEXT("(부러진 뿔을 만진다)") : TEXT("(아무 버릇 없이 나를 본다)"));
		UE_LOG(LogCTTTug, Display, TEXT("CTT.Open 1, 2, 3 중에서 고르세요."));
	}

	void LogLocks()
	{
		UE_LOG(LogCTTTug, Display, TEXT("힘: 1번=%d 2번=%d 3번=%d / 나 %d번, 이레 %d번"),
			Match->Forces[0], Match->Forces[1], Match->Forces[2], Match->MyLock + 1, Match->HerLock + 1);
	}

	void LogResult(int32 OldPosition)
	{
		LogLocks();
		const int32 Moved = Match->Position - OldPosition;
		UE_LOG(LogCTTTug, Display, TEXT("%s 쪽으로 %d칸 / 수첩: %s → %s"),
			Moved > 0 ? TEXT("문") : TEXT("이레"), FMath::Abs(Moved),
			Match->bTouchesHorn ? TEXT("뿔 만지기") : TEXT("버릇 없음"),
			Match->bLie ? TEXT("거짓(힘 1)") : TEXT("진실(힘 3)"));

		if (Match->Phase == ECTTTugPhase::Won)
		{
			UE_LOG(LogCTTTug, Display, TEXT("승리. 문에 닿았습니다. 이레: \"나한테서 벗어날 수 있을 줄 알았어?\""));
		}
		else if (Match->Phase == ECTTTugPhase::Lost)
		{
			UE_LOG(LogCTTTug, Display, TEXT("패배. 이레에게 끌려갔습니다. 이레: \"잡았다. 괜찮아, 밤은 다시 시작하면 되니까.\""));
		}
		else
		{
			Match->DealRound();
			LogRound();
		}
	}

	void StartMatch()
	{
		Match.Emplace(FMath::Rand32());
		LogRound();
	}

	void OpenLock(const TArray<FString>& Args)
	{
		const int32 OldPosition = Match ? Match->Position : 0;
		if (!Match || Args.Num() != 1 || !Match->Open(FCString::Atoi(*Args[0]) - 1))
		{
			UE_LOG(LogCTTTug, Warning, TEXT("지금은 열 수 없습니다. CTT.Start로 시작한 뒤 CTT.Open 1, 2, 3 중에서 고르세요."));
			return;
		}
		if (Match->Phase == ECTTTugPhase::Swap)
		{
			LogLocks();
			UE_LOG(LogCTTTug, Display, TEXT("이레: \"…손이 빨라졌네.\" 끌려가기 직전입니다. CTT.Swap(바꿔치기, 판마다 1번) 또는 CTT.Keep(그대로)"));
			return;
		}
		LogResult(OldPosition);
	}

	void AnswerSwap(bool bSwap)
	{
		const int32 OldPosition = Match ? Match->Position : 0;
		if (!Match || !Match->AnswerSwap(bSwap))
		{
			UE_LOG(LogCTTTug, Warning, TEXT("지금은 바꿔치기할 때가 아닙니다."));
			return;
		}
		LogResult(OldPosition);
	}

	FAutoConsoleCommand StartCommand(TEXT("CTT.Start"), TEXT("줄다리기 한 판을 새로 시작합니다."),
		FConsoleCommandDelegate::CreateStatic(&StartMatch));
	FAutoConsoleCommand OpenCommand(TEXT("CTT.Open"), TEXT("자물쇠를 엽니다. 예: CTT.Open 2"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&OpenLock));
	FAutoConsoleCommand SwapCommand(TEXT("CTT.Swap"), TEXT("이레와 자물쇠를 바꿔치기합니다."),
		FConsoleCommandDelegate::CreateLambda([] { AnswerSwap(true); }));
	FAutoConsoleCommand KeepCommand(TEXT("CTT.Keep"), TEXT("바꿔치기하지 않습니다."),
		FConsoleCommandDelegate::CreateLambda([] { AnswerSwap(false); }));
}
