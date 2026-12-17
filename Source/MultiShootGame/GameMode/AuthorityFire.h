#pragma once

#include "Engine/World.h"
#include "MultiShootGame/EnglishLearn/EnglishLearnGameMode.h"
#include "MultiShootGame/EnglishLearn/EnglishShotTarget.h"
#include "MultiShootGame/GameMode/MultiShootGameGameMode.h"

inline bool UsesLocalProjectileSpawn(const UWorld* World)
{
	const AGameModeBase* GameMode = World ? World->GetAuthGameMode() : nullptr;
	return GameMode && (GameMode->IsA(AMultiShootGameGameMode::StaticClass()) ||
		GameMode->IsA(AEnglishLearnGameMode::StaticClass()));
}

inline bool IsEnglishLesson(const UWorld* World)
{
	const AGameModeBase* GameMode = World ? World->GetAuthGameMode() : nullptr;
	return GameMode && GameMode->IsA(AEnglishLearnGameMode::StaticClass());
}

// Scores the target under the crosshair. The rifle projectile is also spawned,
// but a fast bullet can miss a thin plate, and a weapon with no saved
// projectile class would otherwise score nothing.
inline void TraceEnglishLessonShot(UWorld* World, AActor* Shooter, const FVector& Start, const FVector& End)
{
	if (!World || !Shooter || !IsEnglishLesson(World))
	{
		return;
	}

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnglishLessonShot), false, Shooter);
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		TryNotifyEnglishShotTarget(Hit.GetActor(), Shooter);
	}
}
