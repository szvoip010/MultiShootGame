// Fill out your copyright notice in the Description page of Project Settings.

#include "MultiShootGameGameInstance.h"

#include "MultiShootGame/EnglishLearn/EnglishLearnSubsystem.h"

void UMultiShootGameGameInstance::EnglishLearn(int32 Level)
{
	if (UEnglishLearnSubsystem* Subsystem = GetSubsystem<UEnglishLearnSubsystem>())
	{
		Subsystem->StartLevel(GetWorld(), Level);
	}
}

