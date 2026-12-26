#pragma once

#include "CoreMinimal.h"

enum class ECTTTugPhase : uint8
{
	Pick,
	/** 바꿔치기할지 묻는 중 */
	Swap,
	RoundOver,
	Won,
	Lost
};

/** 1일차 줄다리기 한 판의 규칙. 화면과 입력은 모른다. */
struct FCTTTugMatch
{
	static constexpr int32 NumLocks = 3;
	static constexpr int32 ChainLength = 8;
	static constexpr int32 StartPosition = 4;
	static constexpr int32 SwapRange = 2;

	explicit FCTTTugMatch(int32 Seed);

	/** 자물쇠를 새로 섞고 이레가 하나를 권한다. */
	void DealRound();

	/** 내가 하나를 열면 이레가 남은 것에서 고른다. 지금 열 수 없으면 false. */
	bool Open(int32 Lock);

	/** 바꿔치기 질문에 답한다. 묻는 중이 아니면 false. */
	bool AnswerSwap(bool bSwap);

	/** 이레에게서 떨어진 칸. 0이면 패배, ChainLength면 승리. */
	int32 Position = StartPosition;
	ECTTTugPhase Phase = ECTTTugPhase::Pick;
	bool bSwapUsed = false;

	int32 Forces[NumLocks] = { 1, 2, 3 };
	int32 ClaimedLock = 0;
	bool bLie = false;
	bool bTouchesHorn = false;
	int32 MyLock = INDEX_NONE;
	int32 HerLock = INDEX_NONE;

private:
	void Pull();

	FRandomStream Random;
};
