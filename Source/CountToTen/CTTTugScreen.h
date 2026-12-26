#pragma once

#include "CTTTugMatch.h"
#include "Widgets/SCompoundWidget.h"

class ACTTTugRoom;

/** 3D 방 위에 겹치는 대사, 사슬 위치, 버튼. */
class SCTTTugScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCTTTugScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, ACTTTugRoom* InRoom);

private:
	const FCTTTugNight& GetNight() const;
	const FCTTTugMatch& GetMatch() const { return GetNight().Match; }

	FText GetHeader() const;
	FText GetSpeech() const;
	FText GetGuide() const;
	FText GetNotes() const;
	FText GetLockText(int32 Lock) const;
	FText GetContinueText() const;

	TSharedRef<SWidget> MakeTrack();
	TSharedRef<SWidget> MakeButtons();

	/** 방이 사라진 뒤(플레이 종료 중)에도 화면이 한 번 더 그려질 수 있다. */
	TWeakObjectPtr<ACTTTugRoom> Room;
	FCTTTugNight Empty{ 1, 0, 0 };
};
