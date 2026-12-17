#pragma once

#include "CoreMinimal.h"

struct FEnglishWord
{
	FString Word;
	FString Meaning;
	FString Sentence;
	FString SentenceMeaning;
};

struct FEnglishLevel
{
	int32 Id = 1;
	FString Title;
	FString Description;
	FString Challenge;
	float TimeLimit = 90.f;
	int32 Lives = 3;
	int32 QuestionCount = 5;
	int32 OptionCount = 3;
	TArray<FEnglishWord> Words;
};

struct FEnglishOption
{
	FString Letter;
	FString Text;
	bool bCorrect = false;
};

struct FEnglishQuestion
{
	FString Prompt;
	FString Hint;
	FString AnswerWord;
	FString AnswerMeaning;
	TArray<FEnglishOption> Options;
};

class FEnglishVocabularySet
{
public:
	TArray<FEnglishLevel> Levels;

	bool LoadFromGameContent();

	const FEnglishLevel* FindLevel(int32 LevelId) const;

	static bool MakeQuestion(const FEnglishLevel& Level, TSet<int32>& UsedWordIndices, int32 QuestionOrdinal,
	                         FEnglishQuestion& OutQuestion);
};
