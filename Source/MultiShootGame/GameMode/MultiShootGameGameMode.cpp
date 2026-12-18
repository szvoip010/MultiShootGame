// Copyright Epic Games, Inc. All Rights Reserved.

#include "MultiShootGameGameMode.h"
#include "MultiShootGameGameState.h"
#include "MultiShootGamePlayerState.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "MultiShootGame/Character/MultiShootGameCharacter.h"
#include "MultiShootGame/Character/MultiShootGameEnemyCharacter.h"
#include "MultiShootGame/Component/HealthComponent.h"

AMultiShootGameGameMode::AMultiShootGameGameMode()
	: Super()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 1.0f;

	GameStateClass = AMultiShootGameGameState::StaticClass();
	PlayerStateClass = AMultiShootGamePlayerState::StaticClass();
}

void AMultiShootGameGameMode::BeginPlay()
{
	Super::BeginPlay();
}

void AMultiShootGameGameMode::StartPlay()
{
	Super::StartPlay();

	PrepareForNextWave();
}

void AMultiShootGameGameMode::StartWave()
{
	WaveCount++;

	NumberOfBotsToSpawn = 2 * WaveCount;

	GetWorldTimerManager().SetTimer(TimerHandle_BotSpawner, this, &AMultiShootGameGameMode::SpawnBotTimerElapsed, 1.0f,
	                                true,
	                                0.0f);

	SetWaveState(EWaveState::WaveInProgress);
}

void AMultiShootGameGameMode::EndWave()
{
	GetWorldTimerManager().ClearTimer(TimerHandle_BotSpawner);

	SetWaveState(EWaveState::WaitingToComplete);
}

void AMultiShootGameGameMode::PrepareForNextWave()
{
	GetWorldTimerManager().SetTimer(TimerHandle_NextWaveStart, this, &AMultiShootGameGameMode::StartWave,
	                                TimeBetweenWaves, false);

	SetWaveState(EWaveState::WaitingToStart);

	RespawnDeadPlayers();
}

void AMultiShootGameGameMode::SpawnBotTimerElapsed()
{
	SpawnNewBot();

	NumberOfBotsToSpawn--;

	if (NumberOfBotsToSpawn <= 0)
	{
		EndWave();
	}
}

void AMultiShootGameGameMode::GameOver()
{
	EndWave();

	SetWaveState(EWaveState::GameOver);
}

void AMultiShootGameGameMode::GatherBotStatus(bool& bAnyLivingNonPlayer, int32& LivingEnemyCount) const
{
	bAnyLivingNonPlayer = false;
	LivingEnemyCount = 0;
	if (!GetWorld())
	{
		return;
	}

	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		APawn* Pawn = *It;
		if (!Pawn || Pawn->IsPlayerControlled())
		{
			continue;
		}

		const UHealthComponent* HealthComponent = Pawn->FindComponentByClass<UHealthComponent>();
		if (!HealthComponent)
		{
			continue;
		}

		if (HealthComponent->GetHealth() > 0.f)
		{
			bAnyLivingNonPlayer = true;
		}

		if (!HealthComponent->bDied && Pawn->IsA(AMultiShootGameEnemyCharacter::StaticClass()))
		{
			++LivingEnemyCount;
		}
	}
}

void AMultiShootGameGameMode::CheckWaveState()
{
	bool bAnyLivingNonPlayer = false;
	int32 LivingEnemyCount = 0;
	GatherBotStatus(bAnyLivingNonPlayer, LivingEnemyCount);
	NumberOfBots = LivingEnemyCount;

	if (NumberOfBotsToSpawn > 0 || GetWorldTimerManager().IsTimerActive(TimerHandle_NextWaveStart))
	{
		return;
	}

	if (!bAnyLivingNonPlayer)
	{
		SetWaveState(EWaveState::WaveComplete);

		PrepareForNextWave();
	}
}

void AMultiShootGameGameMode::CheckAnyPlayerAlive()
{
	const AMultiShootGameCharacter* Character = Cast<AMultiShootGameCharacter>(
		UGameplayStatics::GetPlayerPawn(GetWorld(), 0));
	if (Character)
	{
		const UHealthComponent* PlayerHealth = Character->GetHealthComponent();
		if (PlayerHealth && PlayerHealth->bDied)
		{
			GameOver();
			return;
		}
	}

	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		APlayerController* PlayerController = Iterator->Get();
		if (PlayerController && PlayerController->GetPawn())
		{
			APawn* PlayerPawn = PlayerController->GetPawn();
			UHealthComponent* HealthComponent = Cast<UHealthComponent>(
				PlayerPawn->GetComponentByClass(UHealthComponent::StaticClass()));
			if (ensure(HealthComponent) && HealthComponent->GetHealth() > 0.0f)
			{
				return;
			}
		}
	}

	GameOver();
}

void AMultiShootGameGameMode::CheckNumberOfBots()
{
	bool bAnyLivingNonPlayer = false;
	int32 LivingEnemyCount = 0;
	GatherBotStatus(bAnyLivingNonPlayer, LivingEnemyCount);
	NumberOfBots = LivingEnemyCount;
}

void AMultiShootGameGameMode::SetWaveState(EWaveState NewState) const
{
	AMultiShootGameGameState* MyGameState = GetGameState<AMultiShootGameGameState>();
	if (ensureAlways(MyGameState))
	{
		MyGameState->SetWaveState(NewState);
	}
}

EWaveState AMultiShootGameGameMode::GetWaveState() const
{
	const AMultiShootGameGameState* MyGameState = GetGameState<AMultiShootGameGameState>();
	if (!MyGameState)
	{
		return EWaveState::WaitingToStart;
	}

	return MyGameState->GetWaveState();
}

void AMultiShootGameGameMode::RespawnDeadPlayers()
{
	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		APlayerController* PlayerController = Iterator->Get();
		if (PlayerController && PlayerController->GetPawn() == nullptr)
		{
			RestartPlayer(PlayerController);
		}
	}
}

void AMultiShootGameGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (GetWaveState() == EWaveState::GameOver)
	{
		return;
	}

	CheckWaveState();

	CheckAnyPlayerAlive();
}
