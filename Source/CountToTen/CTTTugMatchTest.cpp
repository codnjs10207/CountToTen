#include "CTTTugMatch.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCTTTugMatchTest, "CountToTen.TugMatch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCTTTugMatchTest::RunTest(const FString& Parameters)
{
	auto MatchAt = [](int32 Day, int32 Position, int32 A, int32 B, int32 C, int32 Brace = 0)
	{
		FRandomStream Random(1);
		FCTTTugMatch Match(Day, FCTTHabitRoles::Make(Day, Random), false, Brace, 1);
		Match.Position = Position;
		Match.Forces[0] = A;
		Match.Forces[1] = B;
		Match.Forces[2] = C;
		return Match;
	};

	FCTTTugMatch Win = MatchAt(1, 7, 3, 1, 2);
	TestFalse(TEXT("없는 자물쇠"), Win.Open(3) || Win.Open(-1));
	TestTrue(TEXT("열기"), Win.Open(0));
	TestTrue(TEXT("문에 닿으면 승리"), Win.Phase == ECTTTugPhase::Won && Win.Position == 8);
	TestFalse(TEXT("끝난 판"), Win.Open(0) || Win.AnswerSwap(true) || Win.Brace());

	FCTTTugMatch Lose = MatchAt(1, 1, 1, 2, 3);
	Lose.Open(0);
	TestTrue(TEXT("끌려가기 직전이면 묻기"), Lose.Phase == ECTTTugPhase::Swap && Lose.Position == 1);
	Lose.AnswerSwap(false);
	TestTrue(TEXT("그대로 두면 패배"), Lose.Phase == ECTTTugPhase::Lost && Lose.Position == 0);

	FCTTTugMatch Swapped = MatchAt(1, 2, 1, 2, 3);
	Swapped.Open(0);
	const int32 Gap = Swapped.Forces[Swapped.HerLock] - 1;
	Swapped.AnswerSwap(true);
	TestEqual(TEXT("바꿔치기하면 반대로"), Swapped.Position, 2 + Gap);
	FCTTTugMatch Used = MatchAt(1, 2, 1, 2, 3);
	Used.bSwapUsed = Swapped.bSwapUsed;
	Used.Open(0);
	TestTrue(TEXT("바꿔치기는 판마다 한 번"), Used.Phase != ECTTTugPhase::Swap);

	FCTTTugMatch Far = MatchAt(1, 3, 1, 2, 3);
	Far.Open(0);
	TestTrue(TEXT("2칸 밖에서는 바꿔치기 없음"), Far.Phase != ECTTTugPhase::Swap);

	FCTTTugMatch Braced = MatchAt(1, 6, 1, 2, 3, 2);
	TestTrue(TEXT("버티면 한 칸"), Braced.Brace() && Braced.Position == 7);
	TestFalse(TEXT("버티기로는 문에 닿지 않음"), Braced.Brace());
	Braced.Position = 3;
	TestTrue(TEXT("버티기 두 번째"), Braced.Brace());
	TestFalse(TEXT("버티기는 두 번까지"), Braced.Brace());

	const int32 Starts[] = { 5, 5, 10, 20, 40, 96, 192 };
	for (int32 Day = 1; Day <= FCTTTugMatch::LastDay; ++Day)
	{
		FRandomStream Random(Day);
		const FCTTTugMatch Match(Day, FCTTHabitRoles::Make(Day, Random), false, 0, 1);
		TestEqual(TEXT("시작 위치"), Match.Position, Starts[Day - 1]);
		TestEqual(TEXT("사슬 길이"), Match.ChainLength(), 8 << (Day - 1));
	}
	TestEqual(TEXT("2일차부터 이레의 팔심"), MatchAt(3, 20, 3, 1, 2).PositionAfter(0, 1), 20 + 12 - 4 - 2);

	FCTTTugNight Night(1, 0, 1);
	TestTrue(TEXT("첫 권유는 뿔을 만지는 거짓"), Night.Match.bLie && Night.Match.Habits == TArray<ECTTHabit>{ ECTTHabit::Horn });
	auto Finish = [&Night](bool bWin)
	{
		// 문 앞에서 제일 센 것을 열거나, 이레 앞에서 제일 약한 것을 연다.
		Night.Match.Position = bWin ? Night.Match.ChainLength() - 1 : 1;
		Night.Open(MakeArrayView(Night.Match.Forces).Find(bWin ? 3 : 1));
		Night.AnswerSwap(false);
	};
	Finish(true);
	TestTrue(TEXT("1승으로는 안 끝남"), Night.Wins == 1 && !Night.IsWon());
	Night.NextMatch();
	Finish(true);
	TestTrue(TEXT("2승 0패면 단서"), Night.IsWon() && Night.HasClue());
	Night.Restart();
	Finish(false);
	Night.NextMatch();
	Finish(true);
	Night.NextMatch();
	Finish(true);
	TestTrue(TEXT("한 판이라도 지면 단서 없음"), Night.IsWon() && !Night.HasClue());
	Night.Restart();
	Finish(false);
	Night.NextMatch();
	Finish(false);
	TestTrue(TEXT("2패"), Night.IsLost());
	Night.NextMatch();
	TestTrue(TEXT("2패면 밤을 처음부터"), Night.Wins == 0 && Night.Losses == 0 && Night.Match.Phase == ECTTTugPhase::Pick);

	constexpr int32 Rounds = 10000;
	const float TellChances[] = { 0.9f, 0.8f, 0.8f, 0.8f, 0.8f, 0.7f, 0.7f };
	for (int32 Day = 1; Day <= FCTTTugMatch::LastDay; ++Day)
	{
		FCTTTugMatch Odds = MatchAt(Day, 0, 1, 2, 3);
		int32 Lies = 0, Tells = 0, Wrong = 0, BestPicks = 0, MostHabits = 0;
		for (int32 Round = 0; Round < Rounds; ++Round)
		{
			Odds.Position = Odds.ChainLength() / 2;
			Odds.DealRound();
			Wrong += Odds.Forces[Odds.ClaimedLock] != (Odds.bLie ? 1 : 3);
			for (ECTTHabit Habit : Odds.Habits)
			{
				const ECTTHabitRole Role = Odds.Roles.Of[static_cast<int32>(Habit)];
				Tells += Odds.bLie && Role == ECTTHabitRole::Lie;
				Wrong += Role == ECTTHabitRole::Locked || Role == (Odds.bLie ? ECTTHabitRole::Truth : ECTTHabitRole::Lie);
			}
			Lies += Odds.bLie;
			MostHabits = FMath::Max(MostHabits, Odds.Habits.Num());
			Odds.Open(0);
			BestPicks += Odds.Forces[Odds.HerLock] > Odds.Forces[3 - Odds.HerLock];
		}
		TestEqual(TEXT("권한 자물쇠나 버릇이 거짓/진실과 어긋난 횟수"), Wrong, 0);
		TestEqual(TEXT("한 번에 보이는 버릇 수"), MostHabits, Day == 7 ? 2 : 1);
		TestNearlyEqual(TEXT("거짓 비율"), static_cast<float>(Lies) / Rounds, 0.5f, 0.03f);
		TestNearlyEqual(TEXT("거짓일 때 버릇 비율"), static_cast<float>(Tells) / Lies, TellChances[Day - 1], 0.03f);
		TestNearlyEqual(TEXT("더 센 것을 고른 비율"), static_cast<float>(BestPicks) / Rounds, FMath::Min(0.45f + Day * 0.06f, 0.85f), 0.03f);
	}
	return true;
}

#endif
