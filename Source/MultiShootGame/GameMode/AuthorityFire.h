#pragma once

#include "MultiShootGame/EnglishLearn/EnglishLearnGameMode.h"
#include "MultiShootGame/GameMode/MultiShootGameGameMode.h"

inline bool UsesLocalProjectileSpawn(const UWorld* World)
{
	const AGameModeBase* GameMode = World ? World->GetAuthGameMode() : nullptr;
	return GameMode && (GameMode->IsA(AMultiShootGameGameMode::StaticClass()) ||
		GameMode->IsA(AEnglishLearnGameMode::StaticClass()));
}
