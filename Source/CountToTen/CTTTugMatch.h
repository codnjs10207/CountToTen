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

enum class ECTTHabit : uint8 { Horn, Eyes, Hair, Chain };

/** 그날 밤 버릇의 뜻. Decoy는 뜻 없는 미끼. */
enum class ECTTHabitRole : uint8 { Locked, Lie, Truth, Decoy };

struct FCTTHabitRoles
{
	static constexpr int32 Num = 4;

	/** 4일차부터는 밤마다 뜻이 섞인다. */
	static FCTTHabitRoles Make(int32 Day, FRandomStream& Random);

	ECTTHabitRole Of[Num] = {};
};

/** 줄다리기 한 판의 규칙. 화면과 입력은 모른다. 수치는 줄다리기 프로토타입과 같다. */
struct FCTTTugMatch
{
	static constexpr int32 NumLocks = 3;
	static constexpr int32 LastDay = 7;
	static constexpr int32 MaxBrace = 2;

	/** bFirstClaim이면 첫 권유가 반드시 뿔을 만지는 거짓이다. */
	FCTTTugMatch(int32 InDay, const FCTTHabitRoles& InRoles, bool bFirstClaim, int32 InBraceLeft, int32 Seed);

	/** 자물쇠를 새로 섞고 이레가 하나를 권한다. */
	void DealRound(bool bFirstClaim = false);

	/** 내가 하나를 열면 이레가 남은 것에서 고른다. 지금 열 수 없으면 false. */
	bool Open(int32 Lock);

	/** 바꿔치기 질문에 답한다. 묻는 중이 아니면 false. */
	bool AnswerSwap(bool bSwap);

	/** 버텨서 한 칸 되찾는다. 이것만으로 문에 닿을 수는 없다. */
	bool Brace();

	/** 거리와 힘은 날마다 2배가 된다. */
	int32 Unit() const { return 1 << (Day - 1); }
	int32 ChainLength() const { return 8 * Unit(); }
	int32 Force(int32 Lock) const { return Forces[Lock] * Unit(); }
	/** 자물쇠와 상관없이 이레 쪽으로 더 당기는 힘 */
	int32 HerPull() const { return Day == 1 ? 0 : Unit() / 2; }
	int32 PositionAfter(int32 Mine, int32 Hers) const;

	int32 Day;
	FCTTHabitRoles Roles;
	/** 이레에게서 떨어진 칸. 0이면 패배, ChainLength()면 승리. */
	int32 Position;
	int32 BraceLeft;
	ECTTTugPhase Phase = ECTTTugPhase::Pick;
	bool bSwapUsed = false;

	/** 그날의 배수를 곱하기 전 힘 */
	int32 Forces[NumLocks] = { 1, 2, 3 };
	int32 ClaimedLock = 0;
	bool bLie = false;
	/** 권하면서 보이는 버릇. 7일차에는 둘일 수 있다. */
	TArray<ECTTHabit> Habits;
	int32 MyLock = INDEX_NONE;
	int32 HerLock = INDEX_NONE;

private:
	void PickHabits();
	void Pull();

	FRandomStream Random;
};

/** 하룻밤. 2승이면 끝나고, 2패면 그 밤을 다시 한다. */
struct FCTTTugNight
{
	static constexpr int32 MatchesToEnd = 2;

	FCTTTugNight(int32 Day, int32 BraceLevel, int32 Seed);

	bool Open(int32 Lock);
	bool AnswerSwap(bool bSwap);

	/** 판이 끝난 뒤 다음 판으로. 2패였으면 밤을 처음부터 다시 한다. */
	void NextMatch();
	void Restart();

	bool IsWon() const { return Wins >= MatchesToEnd; }
	bool IsLost() const { return Losses >= MatchesToEnd; }
	/** 단서는 한 판도 지지 않은 밤에만 얻는다. */
	bool HasClue() const { return IsWon() && Losses == 0; }

	int32 Wins = 0;
	int32 Losses = 0;

private:
	FCTTTugMatch MakeMatch();
	void Settle();

	FRandomStream Random;
	int32 BraceLevel;
	bool bFirstClaim;
	FCTTHabitRoles Roles;

public:
	FCTTTugMatch Match;
};
