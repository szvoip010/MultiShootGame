#include "EnglishLearnGameMode.h"

#include "EnglishLearnCharacter.h"
#include "EnglishLearnSaveGame.h"
#include "EnglishLearnSubsystem.h"
#include "EnglishWordTarget.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "MultiShootGame/Character/MultiShootGameEnemyCharacter.h"
#include "Math/RotationMatrix.h"
#include "SEnglishLearnHud.h"
#include "TimerManager.h"

const FLinearColor AEnglishLearnGameMode::OptionColors[4] = {
	FLinearColor(0.12f, 0.35f, 0.75f),
	FLinearColor(0.10f, 0.48f, 0.32f),
	FLinearColor(0.72f, 0.42f, 0.08f),
	FLinearColor(0.42f, 0.22f, 0.62f)
};

AEnglishLearnGameMode::AEnglishLearnGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = AEnglishLearnCharacter::StaticClass();
	bUsingFallbackPawn = true;
}

AEnglishLearnGameMode::~AEnglishLearnGameMode() = default;

void AEnglishLearnGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	Vocabulary.LoadFromGameContent();
	RequestedLevelId = FCString::Atoi(*UGameplayStatics::ParseOption(Options, TEXT("EnglishLevel")));

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UEnglishLearnSubsystem* Subsystem = GameInstance->GetSubsystem<UEnglishLearnSubsystem>())
		{
			const int32 PendingLevel = Subsystem->PullPendingLevel();
			if (RequestedLevelId <= 0)
			{
				RequestedLevelId = PendingLevel;
			}
		}
	}

	if (UEnglishLearnSaveGame* Save = UEnglishLearnSaveGame::LoadOrCreate())
	{
		RequestedLevelId = FMath::Clamp(RequestedLevelId, 1, FMath::Max(1, Save->HighestUnlockedLevel));
	}
	else if (RequestedLevelId <= 0)
	{
		RequestedLevelId = 1;
	}

	if (!Vocabulary.FindLevel(RequestedLevelId) && Vocabulary.Levels.Num() > 0)
	{
		RequestedLevelId = Vocabulary.Levels[0].Id;
	}

	// BP_PlayGameCharacter is the lobby preview actor (no movement, no weapons).
	// The pawn BP_GameMode actually possesses is BP_Character.
	if (UClass* PlayCharacter = LoadClass<APawn>(
		nullptr, TEXT("/Game/Character/Character/BP_Character.BP_Character_C")))
	{
		DefaultPawnClass = PlayCharacter;
		bUsingFallbackPawn = false;
	}
}

void AEnglishLearnGameMode::StartPlay()
{
	Super::StartPlay();

	FTimerHandle StartTimer;
	GetWorldTimerManager().SetTimer(StartTimer, this, &AEnglishLearnGameMode::BeginLesson, 0.3f, false);
}

void AEnglishLearnGameMode::BeginLesson()
{
	const FEnglishLevel* FoundLevel = Vocabulary.FindLevel(RequestedLevelId);
	if (!FoundLevel && Vocabulary.Levels.Num() > 0)
	{
		FoundLevel = &Vocabulary.Levels[0];
	}
	if (!FoundLevel)
	{
		return;
	}

	ActiveLevel = *FoundLevel;
	Lives = ActiveLevel.Lives;
	TimeRemaining = ActiveLevel.TimeLimit;
	Score = 0;
	QuestionOrdinal = 0;
	CorrectCount = 0;
	AnsweredCount = 0;
	UsedWordIndices.Reset();
	bPendingFail = false;
	bProgressCommitted = false;
	bPaused = false;
	bLessonReady = true;

	if (!GetLessonPawn())
	{
		if (APlayerController* PlayerController = GetWorld()->GetFirstPlayerController())
		{
			RestartPlayer(PlayerController);
		}
	}

	if (APawn* Pawn = GetLessonPawn())
	{
		Pawn->SetCanBeDamaged(false);
	}

	TArray<AMultiShootGameEnemyCharacter*> Enemies;
	for (TActorIterator<AMultiShootGameEnemyCharacter> It(GetWorld()); It; ++It)
	{
		Enemies.Add(*It);
	}
	for (AMultiShootGameEnemyCharacter* Enemy : Enemies)
	{
		if (Enemy)
		{
			Enemy->Destroy();
		}
	}

	if (GEngine && GEngine->GameViewport && !HudWidget.IsValid())
	{
		SAssignNew(HudWidget, SEnglishLearnHud, this);
		GEngine->GameViewport->AddViewportWidgetContent(HudWidget.ToSharedRef(), 90);
	}

	ApplyInputMode(false);
	StartQuestion();
}

void AEnglishLearnGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bLessonReady)
	{
		return;
	}

	APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (PlayerController && Phase != ELessonPhase::Success && Phase != ELessonPhase::Failed)
	{
		const bool bPausePressed = PlayerController->WasInputKeyJustPressed(EKeys::P) ||
			PlayerController->WasInputKeyJustPressed(EKeys::Escape);
		if (bPausePressed)
		{
			if (bPaused)
			{
				ResumeLesson();
			}
			else if (Phase == ELessonPhase::Playing)
			{
				PauseLesson();
			}
		}
	}

	if (bPaused || Phase != ELessonPhase::Playing)
	{
		return;
	}

	TimeRemaining = FMath::Max(0.f, TimeRemaining - DeltaSeconds);
	if (TimeRemaining <= 0.f)
	{
		EnterEnd(false);
		return;
	}

	RefreshHud();
}

void AEnglishLearnGameMode::StartQuestion()
{
	ClearTargets();
	if (QuestionOrdinal >= ActiveLevel.QuestionCount)
	{
		EnterEnd(true);
		return;
	}

	if (!FEnglishVocabularySet::MakeQuestion(ActiveLevel, UsedWordIndices, QuestionOrdinal, CurrentQuestion))
	{
		EnterEnd(false);
		return;
	}

	++QuestionOrdinal;
	Phase = ELessonPhase::Playing;
	SpawnTargets();
	RefreshHud();
}

void AEnglishLearnGameMode::SpawnTargets()
{
	APawn* Pawn = GetLessonPawn();
	UWorld* World = GetWorld();
	if (!Pawn || !World)
	{
		return;
	}

	const FRotator YawOnly(0.f, Pawn->GetControlRotation().Yaw, 0.f);
	const FVector Forward = YawOnly.Vector();
	const FVector Right = FRotationMatrix(YawOnly).GetUnitAxis(EAxis::Y);
	const FVector Eye = Pawn->GetPawnViewLocation();
	float Distance = 1050.f;

	FHitResult WallHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnglishTargetPlace), false, Pawn);
	if (World->LineTraceSingleByChannel(WallHit, Eye, Eye + Forward * Distance, ECC_Visibility, Params))
	{
		Distance = FMath::Clamp(WallHit.Distance - 180.f, 420.f, Distance);
	}

	const int32 Count = CurrentQuestion.Options.Num();
	const float Spacing = 300.f;
	const float Origin = Count > 1 ? -0.5f * Spacing * (Count - 1) : 0.f;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Location = Eye + Forward * Distance + Right * (Origin + Spacing * Index);
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AEnglishWordTarget* Target = World->SpawnActor<AEnglishWordTarget>(
			AEnglishWordTarget::StaticClass(), Location, FRotator::ZeroRotator, SpawnParams);
		if (!Target)
		{
			continue;
		}

		const FEnglishOption& Option = CurrentQuestion.Options[Index];
		Target->SetupTarget(Option.Letter, Option.Text, Option.bCorrect, OptionColors[Index % 4]);
		Targets.Add(Target);
	}
}

void AEnglishLearnGameMode::ClearTargets()
{
	for (const TWeakObjectPtr<AEnglishWordTarget>& Target : Targets)
	{
		if (Target.IsValid())
		{
			Target->Destroy();
		}
	}
	Targets.Reset();
}

void AEnglishLearnGameMode::HandleTargetShot(bool bCorrect)
{
	if (bPaused || Phase != ELessonPhase::Playing)
	{
		return;
	}

	++AnsweredCount;
	int32 Gained = 0;
	if (bCorrect)
	{
		++CorrectCount;
		Gained = 100 + FMath::Clamp(FMath::FloorToInt(TimeRemaining), 0, 30);
		Score += Gained;
	}
	else
	{
		Lives = FMath::Max(0, Lives - 1);
		bPendingFail = Lives <= 0;
	}

	Phase = ELessonPhase::Feedback;
	for (const TWeakObjectPtr<AEnglishWordTarget>& Target : Targets)
	{
		if (Target.IsValid())
		{
			Target->SetResolvedColor(Target->IsCorrect());
		}
	}

	ShowFeedback(bCorrect, Gained);
	GetWorldTimerManager().SetTimer(FeedbackTimer, this, &AEnglishLearnGameMode::AdvanceAfterFeedback, 1.35f, false);
}

void AEnglishLearnGameMode::ShowFeedback(bool bCorrect, int32 ScoreGained)
{
	FEnglishHudView View;
	View.Title = ActiveLevel.Title;
	View.Description = ActiveLevel.Description;
	View.Prompt = CurrentQuestion.Prompt;
	View.Hint = CurrentQuestion.Hint;
	View.bShowFeedback = true;
	View.bFeedbackCorrect = bCorrect;
	if (bCorrect)
	{
		View.Feedback = FString::Printf(TEXT("正确！%s = %s    +%d"), *CurrentQuestion.AnswerWord,
		                                *CurrentQuestion.AnswerMeaning, ScoreGained);
	}
	else if (bPendingFail)
	{
		View.Feedback = FString::Printf(TEXT("错误。正确答案是 %s（%s）。生命耗尽。"), *CurrentQuestion.AnswerWord,
		                                *CurrentQuestion.AnswerMeaning);
	}
	else
	{
		View.Feedback = FString::Printf(TEXT("错误。正确答案是 %s（%s）。"), *CurrentQuestion.AnswerWord,
		                                *CurrentQuestion.AnswerMeaning);
	}

	TArray<FString> Parts;
	for (const FEnglishOption& Option : CurrentQuestion.Options)
	{
		Parts.Add(FString::Printf(TEXT("%s  %s"), *Option.Letter, *Option.Text));
	}
	View.OptionsLine = FString::Join(Parts, TEXT("        "));
	const int32 TotalSeconds = FMath::CeilToInt(TimeRemaining);
	View.StatusLine = FString::Printf(TEXT("得分 %d    生命 %d/%d    时间 %02d:%02d    进度 %d/%d"), Score, Lives,
	                                  ActiveLevel.Lives, TotalSeconds / 60, TotalSeconds % 60, QuestionOrdinal,
	                                  ActiveLevel.QuestionCount);
	View.Score = Score;
	View.Lives = Lives;
	View.QuestionIndex = QuestionOrdinal;
	View.QuestionCount = ActiveLevel.QuestionCount;
	View.SecondsLeft = TotalSeconds;
	if (HudWidget.IsValid())
	{
		HudWidget->ApplyView(View);
	}
}

void AEnglishLearnGameMode::AdvanceAfterFeedback()
{
	if (bPendingFail)
	{
		EnterEnd(false);
		return;
	}

	StartQuestion();
}

void AEnglishLearnGameMode::EnterEnd(bool bSuccess)
{
	if (Phase == ELessonPhase::Success || Phase == ELessonPhase::Failed)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(FeedbackTimer);
	Phase = bSuccess ? ELessonPhase::Success : ELessonPhase::Failed;
	bPaused = false;
	TimeRemaining = FMath::Max(0.f, TimeRemaining);
	ClearTargets();
	CommitProgress(bSuccess);
	ApplyInputMode(true);
	RefreshHud();
}

void AEnglishLearnGameMode::CommitProgress(bool bCompleted)
{
	if (bProgressCommitted)
	{
		return;
	}

	bProgressCommitted = true;
	if (UEnglishLearnSaveGame* Save = UEnglishLearnSaveGame::LoadOrCreate())
	{
		const int32 MaxLevelId = Vocabulary.Levels.Num() > 0 ? Vocabulary.Levels.Last().Id : ActiveLevel.Id;
		Save->RecordRun(ActiveLevel.Id, Score, CorrectCount, AnsweredCount, bCompleted, MaxLevelId);
		Save->WriteToDisk();
	}
}

void AEnglishLearnGameMode::RefreshHud()
{
	if (!HudWidget.IsValid())
	{
		return;
	}

	FEnglishHudView View;
	View.Title = ActiveLevel.Title;
	View.Description = ActiveLevel.Description;
	View.Prompt = CurrentQuestion.Prompt;
	View.Hint = CurrentQuestion.Hint.IsEmpty()
		            ? TEXT("用主武器瞄准靶子并开火。P 或 Esc 暂停。")
		            : CurrentQuestion.Hint;
	if (bUsingFallbackPawn)
	{
		View.Hint += TEXT("  未加载到原角色蓝图，当前是练习瞄准。");
	}
	View.Score = Score;
	View.Lives = Lives;
	View.QuestionIndex = QuestionOrdinal;
	View.QuestionCount = ActiveLevel.QuestionCount;
	View.SecondsLeft = FMath::CeilToInt(TimeRemaining);
	View.AccuracyPercent = AnsweredCount > 0 ? FMath::RoundToInt(100.f * CorrectCount / AnsweredCount) : 0;
	View.bPaused = bPaused;
	View.bShowEnd = Phase == ELessonPhase::Success || Phase == ELessonPhase::Failed;
	View.bSuccess = Phase == ELessonPhase::Success;
	View.bHasNextLevel = View.bSuccess && Vocabulary.FindLevel(ActiveLevel.Id + 1) != nullptr;
	View.bShowFeedback = Phase == ELessonPhase::Feedback;
	View.bFeedbackCorrect = false;

	TArray<FString> Parts;
	for (const FEnglishOption& Option : CurrentQuestion.Options)
	{
		Parts.Add(FString::Printf(TEXT("%s  %s"), *Option.Letter, *Option.Text));
	}
	View.OptionsLine = FString::Join(Parts, TEXT("        "));
	View.StatusLine = FString::Printf(TEXT("得分 %d    生命 %d/%d    时间 %02d:%02d    进度 %d/%d"), Score, Lives,
	                                  ActiveLevel.Lives, View.SecondsLeft / 60, View.SecondsLeft % 60, QuestionOrdinal,
	                                  ActiveLevel.QuestionCount);
	if (Phase == ELessonPhase::Success)
	{
		View.Feedback = FString::Printf(TEXT("闯关成功。得分 %d，正确率 %d%%。"), Score, View.AccuracyPercent);
	}
	else if (Phase == ELessonPhase::Failed)
	{
		View.Feedback = FString::Printf(TEXT("闯关失败。得分 %d，正确率 %d%%。"), Score, View.AccuracyPercent);
	}
	else if (bPaused)
	{
		View.Feedback = TEXT("已暂停");
	}

	HudWidget->ApplyView(View);
}

void AEnglishLearnGameMode::ApplyInputMode(bool bMenu) const
{
	APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PlayerController)
	{
		return;
	}

	if (bMenu)
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PlayerController->SetInputMode(InputMode);
		PlayerController->bShowMouseCursor = true;
	}
	else
	{
		FInputModeGameOnly InputMode;
		PlayerController->SetInputMode(InputMode);
		PlayerController->bShowMouseCursor = false;
	}
}

APawn* AEnglishLearnGameMode::GetLessonPawn() const
{
	return UGameplayStatics::GetPlayerPawn(this, 0);
}

void AEnglishLearnGameMode::PauseLesson()
{
	if (Phase != ELessonPhase::Playing || bPaused)
	{
		return;
	}

	bPaused = true;
	ApplyInputMode(true);
	RefreshHud();
}

void AEnglishLearnGameMode::ResumeLesson()
{
	if (!bPaused)
	{
		return;
	}

	bPaused = false;
	ApplyInputMode(false);
	RefreshHud();
}

void AEnglishLearnGameMode::RetryLevel()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UEnglishLearnSubsystem* Subsystem = GameInstance->GetSubsystem<UEnglishLearnSubsystem>())
		{
			Subsystem->StartLevel(GetWorld(), ActiveLevel.Id);
		}
	}
}

void AEnglishLearnGameMode::NextLevel()
{
	const int32 NextId = ActiveLevel.Id + 1;
	if (!Vocabulary.FindLevel(NextId))
	{
		ReturnToMainMenu();
		return;
	}

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UEnglishLearnSubsystem* Subsystem = GameInstance->GetSubsystem<UEnglishLearnSubsystem>())
		{
			Subsystem->StartLevel(GetWorld(), NextId);
		}
	}
}

void AEnglishLearnGameMode::ReturnToMainMenu()
{
	UGameplayStatics::OpenLevel(this, FName(TEXT("StartMap")));
}

void AEnglishLearnGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HudWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(HudWidget.ToSharedRef());
	}
	HudWidget.Reset();
	Super::EndPlay(EndPlayReason);
}
