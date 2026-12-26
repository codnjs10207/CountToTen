#include "CTTTugMatch.h"

namespace
{
	// 줄다리기 프로토타입의 1일차 수치
	constexpr float LieChance = 0.5f;
	constexpr float TellChance = 0.9f;
	constexpr float BestPickChance = 0.51f;
}

FCTTTugMatch::FCTTTugMatch(int32 Seed)
	: Random(Seed)
{
	DealRound();
}

void FCTTTugMatch::DealRound()
{
	for (int32 Index = NumLocks - 1; Index > 0; --Index)
	{
		Swap(Forces[Index], Forces[Random.RandRange(0, Index)]);
	}

	bLie = Random.FRand() < LieChance;
	const int32 ClaimedForce = bLie ? 1 : 3;
	for (int32 Index = 0; Index < NumLocks; ++Index)
	{
		if (Forces[Index] == ClaimedForce)
		{
			ClaimedLock = Index;
		}
	}

	// 1일차의 버릇은 뿔 = 거짓뿐이라, 진실일 때는 아무 버릇도 없다.
	bTouchesHorn = bLie && Random.FRand() < TellChance;
	MyLock = HerLock = INDEX_NONE;
	Phase = ECTTTugPhase::Pick;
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
	HerLock = Random.FRand() < BestPickChance ? Stronger : Weaker;

	if (!bSwapUsed && Position <= SwapRange && Forces[HerLock] > Forces[MyLock])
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

void FCTTTugMatch::Pull()
{
	Position = FMath::Clamp(Position + Forces[MyLock] - Forces[HerLock], 0, ChainLength);
	Phase = Position == ChainLength ? ECTTTugPhase::Won
		: Position == 0 ? ECTTTugPhase::Lost
		: ECTTTugPhase::RoundOver;
}
