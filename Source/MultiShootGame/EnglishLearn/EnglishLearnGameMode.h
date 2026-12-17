#pragma once

#include "CoreMinimal.h"
#include "EnglishVocabulary.h"
#include "GameFramework/GameModeBase.h"
#include "EnglishLearnGameMode.generated.h"

class AEnglishWordTarget;

UCLASS()
class MULTISHOOTGAME_API AEnglishLearnGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEnglishLearnGameMode();

	virtual ~AEnglishLearnGameMode() override;

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;

	virtual void StartPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void Tick(float DeltaSeconds) override;

	void HandleTargetShot(bool bCorrect);

	void PauseLesson();

	void ResumeLesson();

	void RetryLevel();

	void NextLevel();

	void ReturnToMainMenu();

	int32 GetLevelId() const { return ActiveLevel.Id; }

protected:
	void BeginLesson();

	void StartQuestion();

	void ClearTargets();

	void SpawnTargets();

	void ShowFeedback(bool bCorrect, int32 ScoreGained);

	void AdvanceAfterFeedback();

	void EnterEnd(bool bSuccess);

	void CommitProgress(bool bCompleted);

	void RefreshHud();

	void ApplyInputMode(bool bMenu) const;

	APawn* GetLessonPawn() const;

	FEnglishVocabularySet Vocabulary;
	FEnglishLevel ActiveLevel;
	FEnglishQuestion CurrentQuestion;
	TSet<int32> UsedWordIndices;
	TArray<TWeakObjectPtr<AEnglishWordTarget>> Targets;

	int32 RequestedLevelId = 1;
	int32 QuestionOrdinal = 0;
	int32 Score = 0;
	int32 Lives = 3;
	int32 CorrectCount = 0;
	int32 AnsweredCount = 0;
	float TimeRemaining = 0.f;
	bool bLessonReady = false;
	bool bPendingFail = false;
	bool bProgressCommitted = false;
	bool bPaused = false;
	bool bUsingFallbackPawn = false;

	enum class ELessonPhase : uint8
	{
		Waiting,
		Playing,
		Feedback,
		Success,
		Failed
	};

	ELessonPhase Phase = ELessonPhase::Waiting;
	FTimerHandle FeedbackTimer;
	TSharedPtr<class SEnglishLearnHud> HudWidget;

	static const FLinearColor OptionColors[4];
};
