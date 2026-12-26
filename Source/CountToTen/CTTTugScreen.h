#pragma once

#include "CTTTugMatch.h"
#include "Widgets/SCompoundWidget.h"

/** 마우스로 줄다리기 한 판을 하는 임시 화면. */
class SCTTTugScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCTTTugScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	void OpenLock(int32 Lock);
	void AnswerSwap(bool bSwap);
	void Continue();

	FText GetSpeech() const;
	FText GetHabit() const;
	FText GetGuide() const;
	FText GetNotes() const;
	FText GetLockText(int32 Lock) const;

	TSharedRef<SWidget> MakeChain();
	TSharedRef<SWidget> MakeLock(int32 Lock);

	FCTTTugMatch Match{ static_cast<int32>(FMath::Rand32()) };
	TArray<FString> Notes;
	int32 Moved = 0;
};
