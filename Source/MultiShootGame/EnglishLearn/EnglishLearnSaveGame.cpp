#include "EnglishLearnSaveGame.h"

#include "Kismet/GameplayStatics.h"

const FString UEnglishLearnSaveGame::SlotName = TEXT("EnglishLearnProgress");

UEnglishLearnSaveGame* UEnglishLearnSaveGame::LoadOrCreate()
{
	if (USaveGame* Loaded = UGameplayStatics::LoadGameFromSlot(SlotName, 0))
	{
		if (UEnglishLearnSaveGame* Save = Cast<UEnglishLearnSaveGame>(Loaded))
		{
			Save->HighestUnlockedLevel = FMath::Max(1, Save->HighestUnlockedLevel);
			return Save;
		}
	}

	return Cast<UEnglishLearnSaveGame>(UGameplayStatics::CreateSaveGameObject(StaticClass()));
}

int32 UEnglishLearnSaveGame::GetBestScore(int32 LevelId) const
{
	const int32 Index = LevelId - 1;
	return BestScores.IsValidIndex(Index) ? BestScores[Index] : 0;
}

bool UEnglishLearnSaveGame::IsLevelUnlocked(int32 LevelId) const
{
	return LevelId > 0 && LevelId <= FMath::Max(1, HighestUnlockedLevel);
}

void UEnglishLearnSaveGame::RecordRun(int32 LevelId, int32 Score, int32 CorrectCount, int32 AnsweredCount,
                                      bool bCompleted, int32 MaxLevelId)
{
	const int32 Index = LevelId - 1;
	if (Index < 0)
	{
		return;
	}

	while (BestScores.Num() <= Index)
	{
		BestScores.Add(0);
	}

	BestScores[Index] = FMath::Max(BestScores[Index], Score);
	TotalCorrect += FMath::Max(0, CorrectCount);
	TotalAnswered += FMath::Max(0, AnsweredCount);
	if (bCompleted)
	{
		const int32 UnlockedCap = FMath::Max(MaxLevelId, LevelId) + 1;
		HighestUnlockedLevel = FMath::Min(FMath::Max(HighestUnlockedLevel, LevelId + 1), UnlockedCap);
	}
}

bool UEnglishLearnSaveGame::WriteToDisk() const
{
	return UGameplayStatics::SaveGameToSlot(const_cast<UEnglishLearnSaveGame*>(this), SlotName, 0);
}
