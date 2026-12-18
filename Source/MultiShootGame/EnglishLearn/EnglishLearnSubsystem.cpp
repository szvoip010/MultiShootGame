#include "EnglishLearnSubsystem.h"

#include "Containers/Ticker.h"
#include "UObject/UObjectGlobals.h"

#include "EnglishFont.h"
#include "EnglishLearnSaveGame.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

class SEnglishLearnEntry : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEnglishLearnEntry)
		{
		}

	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, TWeakObjectPtr<UEnglishLearnSubsystem> InSubsystem)
	{
		Subsystem = InSubsystem;
		const FSlateFontInfo TitleFont = MakeEnglishUIFont(24);
		const FSlateFontInfo BodyFont = MakeEnglishUIFont(16);
		const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
		SetVisibility(EVisibility::SelfHitTestInvisible);

		ChildSlot
		[
			SNew(SOverlay)
			.Visibility(EVisibility::SelfHitTestInvisible)
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Top)
			.Padding(FMargin(24.f))
			[
				SNew(SBox)
				.WidthOverride(430.f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush)
					.BorderBackgroundColor(FLinearColor(0.05f, 0.07f, 0.1f, 0.94f))
					.Padding(14.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SButton)
							.HAlign(HAlign_Center)
							.OnClicked_Lambda([this]()
							{
								if (UEnglishLearnSubsystem* Owner = Subsystem.Get())
								{
									Owner->ToggleExpanded();
								}
								return FReply::Handled();
							})
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("闯关学英语  (L)")))
								.Font(TitleFont)
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
						[
							SAssignNew(BodyBox, SVerticalBox)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
						[
							SAssignNew(SummaryText, STextBlock)
							.Font(BodyFont)
							.ColorAndOpacity(FLinearColor(0.85f, 0.9f, 0.95f))
							.AutoWrapText(true)
						]
					]
				]
			]
		];
	}

	void SetExpanded(bool bInExpanded)
	{
		bExpanded = bInExpanded;
		if (BodyBox.IsValid())
		{
			BodyBox->SetVisibility(bExpanded ? EVisibility::Visible : EVisibility::Collapsed);
		}
		if (SummaryText.IsValid())
		{
			SummaryText->SetVisibility(bExpanded ? EVisibility::Visible : EVisibility::Collapsed);
		}
	}

	void Refresh(const TArray<FEnglishLevel>& Levels, const UEnglishLearnSaveGame* Save)
	{
		if (!BodyBox.IsValid())
		{
			return;
		}

		BodyBox->ClearChildren();
		const FSlateFontInfo BodyFont = MakeEnglishUIFont(16);
		for (const FEnglishLevel& Level : Levels)
		{
			const bool bUnlocked = !Save || Save->IsLevelUnlocked(Level.Id);
			const int32 BestScore = Save ? Save->GetBestScore(Level.Id) : 0;
			const FString Label = bUnlocked
				                      ? FString::Printf(TEXT("%d  %s    最高 %d"), Level.Id, *Level.Title, BestScore)
				                      : FString::Printf(TEXT("%d  %s    未解锁"), Level.Id, *Level.Title);
			const int32 LevelId = Level.Id;
			BodyBox->AddSlot()
			.AutoHeight()
			.Padding(0.f, 4.f)
			[
				SNew(SButton)
				.IsEnabled(bUnlocked)
				.HAlign(HAlign_Left)
				.OnClicked_Lambda([this, LevelId]()
				{
					if (UEnglishLearnSubsystem* Owner = Subsystem.Get())
					{
						Owner->StartLevel(Owner->GetWorld(), LevelId);
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(Label))
					.Font(BodyFont)
					.AutoWrapText(true)
				]
			];
		}

		if (SummaryText.IsValid())
		{
			const int32 Correct = Save ? Save->TotalCorrect : 0;
			const int32 Answered = Save ? Save->TotalAnswered : 0;
			const int32 Unlocked = Save ? Save->HighestUnlockedLevel : 1;
			SummaryText->SetText(FText::FromString(FString::Printf(
				TEXT("已开放到第 %d 关。累计答对 %d / %d。\n数字键 1-5 也能开始。控制台命令：EnglishLearn 1\n词库：Content/Data/EnglishVocabulary.json"),
				Unlocked, Correct, Answered)));
		}
		SetExpanded(bExpanded);
	}

private:
	TWeakObjectPtr<UEnglishLearnSubsystem> Subsystem;
	TSharedPtr<SVerticalBox> BodyBox;
	TSharedPtr<STextBlock> SummaryText;
	bool bExpanded = true;
};

void UEnglishLearnSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Vocabulary.LoadFromGameContent();
	MapLoadedHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(
		this, &UEnglishLearnSubsystem::HandleMapLoaded);
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &UEnglishLearnSubsystem::TickEntry), 0.05f);
}

void UEnglishLearnSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(MapLoadedHandle);
	HideEntry();
	Super::Deinitialize();
}

void UEnglishLearnSubsystem::StartLevel(UWorld* World, int32 LevelId)
{
	if (!World || bTravelPending || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (LevelId <= 0)
	{
		LevelId = 1;
	}

	if (Vocabulary.Levels.Num() == 0)
	{
		Vocabulary.LoadFromGameContent();
	}

	int32 Unlocked = 1;
	if (const UEnglishLearnSaveGame* Save = UEnglishLearnSaveGame::LoadOrCreate())
	{
		Unlocked = FMath::Max(1, Save->HighestUnlockedLevel);
		if (!Save->IsLevelUnlocked(LevelId))
		{
			return;
		}
	}

	int32 Chosen = FMath::Clamp(LevelId, 1, FMath::Max(1, Unlocked));
	if (!Vocabulary.FindLevel(Chosen))
	{
		if (Vocabulary.Levels.Num() == 0)
		{
			return;
		}
		Chosen = Vocabulary.Levels[0].Id;
	}

	PendingLevel = Chosen;
	bTravelPending = true;
	const FString Options = FString::Printf(
		TEXT("?game=/Script/MultiShootGame.EnglishLearnGameMode?EnglishLevel=%d"), Chosen);
	UGameplayStatics::OpenLevel(World, FName(TEXT("GameMap")), true, Options);
}

void UEnglishLearnSubsystem::ToggleExpanded()
{
	bExpanded = !bExpanded;
	if (TSharedPtr<SEnglishLearnEntry> Entry = StaticCastSharedPtr<SEnglishLearnEntry>(EntryWidget))
	{
		Entry->SetExpanded(bExpanded);
	}
}

int32 UEnglishLearnSubsystem::PullPendingLevel()
{
	const int32 Value = PendingLevel;
	PendingLevel = 0;
	return Value;
}

bool UEnglishLearnSubsystem::TickEntry(float DeltaTime)
{
	(void)DeltaTime;
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return true;
	}

	const bool bStartMap = World->GetMapName().Contains(TEXT("StartMap"));
	if (bStartMap && !EntryWidget.IsValid())
	{
		ShowEntry(World);
	}
	else if (!bStartMap && EntryWidget.IsValid())
	{
		HideEntry();
	}

	if (!bStartMap || !EntryWidget.IsValid())
	{
		return true;
	}

	APlayerController* PlayerController = World->GetFirstPlayerController();
	if (!PlayerController)
	{
		return true;
	}

	if (!bAppliedStartInput)
	{
		bAppliedStartInput = true;
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerController->SetInputMode(InputMode);
		PlayerController->bShowMouseCursor = true;
	}

	if (PlayerController->WasInputKeyJustPressed(EKeys::L))
	{
		ToggleExpanded();
	}

	if (!bExpanded)
	{
		return true;
	}

	const FKey NumberKeys[5] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five};
	for (int32 Index = 0; Index < 5; ++Index)
	{
		if (PlayerController->WasInputKeyJustPressed(NumberKeys[Index]))
		{
			StartLevel(World, Index + 1);
			break;
		}
	}

	return true;
}

void UEnglishLearnSubsystem::HandleMapLoaded(UWorld* LoadedWorld)
{
	bTravelPending = false;
	bAppliedStartInput = false;
	HideEntry();
	if (!LoadedWorld || LoadedWorld->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (LoadedWorld->GetMapName().Contains(TEXT("StartMap")))
	{
		PendingLevel = 0;
		ShowEntry(LoadedWorld);
	}
}

void UEnglishLearnSubsystem::ShowEntry(UWorld* World)
{
	if (!World || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	HideEntry();
	if (Vocabulary.Levels.Num() == 0)
	{
		Vocabulary.LoadFromGameContent();
	}

	TSharedRef<SEnglishLearnEntry> Entry = SNew(SEnglishLearnEntry, this);
	Entry->Refresh(Vocabulary.Levels, UEnglishLearnSaveGame::LoadOrCreate());
	Entry->SetExpanded(bExpanded);
	EntryWidget = Entry;
	GEngine->GameViewport->AddViewportWidgetContent(Entry, 70);
}

void UEnglishLearnSubsystem::HideEntry()
{
	if (EntryWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(EntryWidget.ToSharedRef());
	}
	EntryWidget.Reset();
}
