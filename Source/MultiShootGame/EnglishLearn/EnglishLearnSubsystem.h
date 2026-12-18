#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "EnglishVocabulary.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Widgets/SWidget.h"
#include "EnglishLearnSubsystem.generated.h"

UCLASS()
class MULTISHOOTGAME_API UEnglishLearnSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Deinitialize() override;

	void StartLevel(UWorld* World, int32 LevelId);

	void ToggleExpanded();

	int32 PullPendingLevel();

private:
	bool TickEntry(float DeltaTime);

	void HandleMapLoaded(UWorld* LoadedWorld);

	void ShowEntry(UWorld* World);

	void HideEntry();

	FEnglishVocabularySet Vocabulary;
	TSharedPtr<SWidget> EntryWidget;
	FTSTicker::FDelegateHandle TickerHandle;
	FDelegateHandle MapLoadedHandle;
	int32 PendingLevel = 0;
	bool bExpanded = true;
	bool bTravelPending = false;
	bool bAppliedStartInput = false;
};
