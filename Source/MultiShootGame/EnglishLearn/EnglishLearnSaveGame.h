#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "EnglishLearnSaveGame.generated.h"

UCLASS()
class MULTISHOOTGAME_API UEnglishLearnSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static const FString SlotName;

	UPROPERTY()
	int32 HighestUnlockedLevel = 1;

	UPROPERTY()
	TArray<int32> BestScores;

	UPROPERTY()
	int32 TotalCorrect = 0;

	UPROPERTY()
	int32 TotalAnswered = 0;

	static UEnglishLearnSaveGame* LoadOrCreate();

	int32 GetBestScore(int32 LevelId) const;

	bool IsLevelUnlocked(int32 LevelId) const;

	void RecordRun(int32 LevelId, int32 Score, int32 CorrectCount, int32 AnsweredCount, bool bCompleted, int32 MaxLevelId);

	bool WriteToDisk() const;
};
