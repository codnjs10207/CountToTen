#include "CTTTugMatch.h"

namespace
{
	constexpr float LieChance = 0.5f;
	constexpr int32 StartPositions[FCTTTugMatch::LastDay] = { 5, 5, 10, 20, 40, 96, 192 };
}

FCTTHabitRoles FCTTHabitRoles::Make(int32 Day, FRandomStream& Random)
{
	const int32 Count = FMath::Min(Day, Num);
	const ECTTHabitRole Order[Num] = { ECTTHabitRole::Lie, ECTTHabitRole::Truth, ECTTHabitRole::Decoy, ECTTHabitRole::Decoy };
	FCTTHabitRoles Roles;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Roles.Of[Index] = Order[Index];
	}
	if (Day >= 4)
	{
		for (int32 Index = Num - 1; Index > 0; --Index)
		{
			Swap(Roles.Of[Index], Roles.Of[Random.RandRange(0, Index)]);
		}
	}
	return Roles;
}

FCTTTugMatch::FCTTTugMatch(int32 InDay, const FCTTHabitRoles& InRoles, bool bFirstClaim, int32 InBraceLeft, int32 Seed)
	: Day(FMath::Clamp(InDay, 1, LastDay))
	, Roles(InRoles)
	, Position(StartPositions[Day - 1])
	, BraceLeft(InBraceLeft)
	, Random(Seed)
{
	DealRound(bFirstClaim);
}

void FCTTTugMatch::DealRound(bool bFirstClaim)
{
	for (int32 Index = NumLocks - 1; Index > 0; --Index)
	{
		Swap(Forces[Index], Forces[Random.RandRange(0, Index)]);
	}

	bLie = bFirstClaim || Random.FRand() < LieChance;
	const int32 ClaimedForce = bLie ? 1 : 3;
	for (int32 Index = 0; Index < NumLocks; ++Index)
	{
		if (Forces[Index] == ClaimedForce)
		{
			ClaimedLock = Index;
		}
	}

	if (bFirstClaim)
	{
		Habits = { ECTTHabit::Horn };
	}
	else
	{
		PickHabits();
	}
	MyLock = HerLock = INDEX_NONE;
	Phase = ECTTTugPhase::Pick;
}

void FCTTTugMatch::PickHabits()
{
	const ECTTHabitRole Wanted = bLie ? ECTTHabitRole::Lie : ECTTHabitRole::Truth;
	TArray<ECTTHabit> Meaningful, Decoys;
	for (int32 Index = 0; Index < FCTTHabitRoles::Num; ++Index)
	{
		if (Roles.Of[Index] == Wanted)
		{
			Meaningful.Add(static_cast<ECTTHabit>(Index));
		}
		else if (Roles.Of[Index] == ECTTHabitRole::Decoy)
		{
			Decoys.Add(static_cast<ECTTHabit>(Index));
		}
	}

	Habits.Reset();
	const float TellChance = Day == 1 ? 0.9f : Day < 6 ? 0.8f : 0.7f;
	const bool bTells = Random.FRand() < TellChance;
	if (bTells && Meaningful.Num() > 0)
	{
		Habits.Add(Meaningful[0]);
	}
	else if (Decoys.Num() > 0)
	{
		Habits.Add(Decoys[Random.RandRange(0, Decoys.Num() - 1)]);
	}

	if (Day == LastDay && Habits.Num() > 0)
	{
		// 사슬 감기는 두 손을 다 쓰므로 시선 피하기하고만 함께 나온다.
		const ECTTHabit Shown = Habits[0];
		Decoys.RemoveAll([Shown](ECTTHabit Decoy)
		{
			const bool bAnyEyes = Decoy == ECTTHabit::Eyes || Shown == ECTTHabit::Eyes;
			const bool bAnyChain = Decoy == ECTTHabit::Chain || Shown == ECTTHabit::Chain;
			return Decoy == Shown || (!bAnyEyes && bAnyChain);
		});
		if (Decoys.Num() > 0)
		{
			Habits.Add(Decoys[Random.RandRange(0, Decoys.Num() - 1)]);
		}
	}
}

int32 FCTTTugMatch::PositionAfter(int32 Mine, int32 Hers) const
{
	return FMath::Clamp(Position + Force(Mine) - Force(Hers) - HerPull(), 0, ChainLength());
}

bool FCTTTugMatch::Open(int32 Lock)
{
	if (Phase != ECTTTugPhase::Pick || Lock < 0 || Lock >= NumLocks)
	{
		return false;
	}

	MyLock = Lock;
	int32 Stronger = (Lock + 1) % NumLocks;
	int32 Weaker = (Lock + 2) % NumLocks;
	if (Forces[Stronger] < Forces[Weaker])
	{
		Swap(Stronger, Weaker);
	}
	const float BestPickChance = FMath::Min(0.45f + Day * 0.06f, 0.85f);
	HerLock = Random.FRand() < BestPickChance ? Stronger : Weaker;

	if (!bSwapUsed && Position <= 2 * Unit() && Forces[HerLock] > Forces[MyLock])
	{
		Phase = ECTTTugPhase::Swap;
		return true;
	}
	Pull();
	return true;
}

bool FCTTTugMatch::AnswerSwap(bool bSwap)
{
	if (Phase != ECTTTugPhase::Swap)
	{
		return false;
	}
	if (bSwap)
	{
		Swap(MyLock, HerLock);
		bSwapUsed = true;
	}
	Pull();
	return true;
}

bool FCTTTugMatch::Brace()
{
	if (Phase != ECTTTugPhase::Pick || BraceLeft < 1 || Position >= ChainLength() - Unit())
	{
		return false;
	}
	--BraceLeft;
	Position += Unit();
	return true;
}

void FCTTTugMatch::Pull()
{
	Position = PositionAfter(MyLock, HerLock);
	Phase = Position == ChainLength() ? ECTTTugPhase::Won
		: Position == 0 ? ECTTTugPhase::Lost
		: ECTTTugPhase::RoundOver;
}

FCTTTugNight::FCTTTugNight(int32 Day, int32 InBraceLevel, int32 Seed)
	: Random(Seed)
	, BraceLevel(FMath::Clamp(InBraceLevel, 0, FCTTTugMatch::MaxBrace))
	, bFirstClaim(Day == 1)
	, Roles(FCTTHabitRoles::Make(Day, Random))
	, Match(Day, Roles, bFirstClaim, BraceLevel, Random.RandHelper(MAX_int32))
{
}

FCTTTugMatch FCTTTugNight::MakeMatch()
{
	return FCTTTugMatch(Match.Day, Roles, bFirstClaim, BraceLevel, Random.RandHelper(MAX_int32));
}

bool FCTTTugNight::Open(int32 Lock)
{
	if (!Match.Open(Lock))
	{
		return false;
	}
	bFirstClaim = false;
	Settle();
	return true;
}

bool FCTTTugNight::AnswerSwap(bool bSwap)
{
	if (!Match.AnswerSwap(bSwap))
	{
		return false;
	}
	Settle();
	return true;
}

void FCTTTugNight::Settle()
{
	Wins += Match.Phase == ECTTTugPhase::Won;
	Losses += Match.Phase == ECTTTugPhase::Lost;
}

void FCTTTugNight::NextMatch()
{
	if (IsLost())
	{
		Restart();
	}
	else
	{
		Match = MakeMatch();
	}
}

void FCTTTugNight::Restart()
{
	Wins = Losses = 0;
	Roles = FCTTHabitRoles::Make(Match.Day, Random);
	Match = MakeMatch();
}
