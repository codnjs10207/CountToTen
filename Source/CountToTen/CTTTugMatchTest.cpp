#include "CTTTugMatch.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCTTTugMatchTest, "CountToTen.TugMatch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCTTTugMatchTest::RunTest(const FString& Parameters)
{
	auto MatchAt = [](int32 Position, int32 A, int32 B, int32 C)
	{
		FCTTTugMatch Match(1);
		Match.Position = Position;
		Match.Forces[0] = A;
		Match.Forces[1] = B;
		Match.Forces[2] = C;
		return Match;
	};

	FCTTTugMatch Win = MatchAt(7, 3, 1, 2);
	TestFalse(TEXT("없는 자물쇠"), Win.Open(3) || Win.Open(-1));
	TestTrue(TEXT("열기"), Win.Open(0));
	TestTrue(TEXT("문에 닿으면 승리"), Win.Phase == ECTTTugPhase::Won && Win.Position == 8);
	TestFalse(TEXT("끝난 판"), Win.Open(0) || Win.AnswerSwap(true));

	FCTTTugMatch Lose = MatchAt(1, 1, 2, 3);
	Lose.Open(0);
	TestTrue(TEXT("끌려가기 직전이면 묻기"), Lose.Phase == ECTTTugPhase::Swap && Lose.Position == 1);
	Lose.AnswerSwap(false);
	TestTrue(TEXT("그대로 두면 패배"), Lose.Phase == ECTTTugPhase::Lost && Lose.Position == 0);

	FCTTTugMatch Swapped = MatchAt(2, 1, 2, 3);
	Swapped.Open(0);
	const int32 Gap = Swapped.Forces[Swapped.HerLock] - 1;
	Swapped.AnswerSwap(true);
	TestEqual(TEXT("바꿔치기하면 반대로"), Swapped.Position, 2 + Gap);
	Swapped = [&] { FCTTTugMatch M = MatchAt(2, 1, 2, 3); M.bSwapUsed = Swapped.bSwapUsed; return M; }();
	Swapped.Open(0);
	TestTrue(TEXT("바꿔치기는 판마다 한 번"), Swapped.Phase != ECTTTugPhase::Swap);

	FCTTTugMatch Far = MatchAt(3, 1, 2, 3);
	Far.Open(0);
	TestTrue(TEXT("2칸 밖에서는 바꿔치기 없음"), Far.Phase != ECTTTugPhase::Swap);

	constexpr int32 Rounds = 10000;
	int32 Lies = 0, Horns = 0, BestPicks = 0;
	FCTTTugMatch Odds(1);
	for (int32 Round = 0; Round < Rounds; ++Round)
	{
		Odds.Position = FCTTTugMatch::StartPosition;
		Odds.DealRound();
		if (Odds.Forces[Odds.ClaimedLock] != (Odds.bLie ? 1 : 3) || (Odds.bTouchesHorn && !Odds.bLie))
		{
			AddError(TEXT("권한 자물쇠나 버릇이 거짓/진실과 맞지 않음"));
			break;
		}
		Lies += Odds.bLie;
		Horns += Odds.bTouchesHorn;
		Odds.Open(0);
		BestPicks += Odds.Forces[Odds.HerLock] > Odds.Forces[3 - Odds.HerLock];
	}
	TestNearlyEqual(TEXT("거짓 비율"), static_cast<float>(Lies) / Rounds, 0.5f, 0.03f);
	TestNearlyEqual(TEXT("거짓일 때 뿔 비율"), static_cast<float>(Horns) / Lies, 0.9f, 0.03f);
	TestNearlyEqual(TEXT("더 센 것을 고른 비율"), static_cast<float>(BestPicks) / Rounds, 0.51f, 0.03f);
	return true;
}

#endif
