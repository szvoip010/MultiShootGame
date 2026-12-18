#include "EnglishVocabulary.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogEnglishLearn, Log, All);

namespace
{
	bool IsVowel(TCHAR Character)
	{
		switch (FChar::ToLower(Character))
		{
		case TEXT('a'):
		case TEXT('e'):
		case TEXT('i'):
		case TEXT('o'):
		case TEXT('u'):
			return true;
		default:
			return false;
		}
	}

	void ShuffleOptions(TArray<FEnglishOption>& Options)
	{
		for (int32 Index = Options.Num() - 1; Index > 0; --Index)
		{
			const int32 SwapIndex = FMath::RandRange(0, Index);
			Options.Swap(Index, SwapIndex);
		}
	}

	void AssignLetters(TArray<FEnglishOption>& Options)
	{
		for (int32 Index = 0; Index < Options.Num(); ++Index)
		{
			Options[Index].Letter = FString::Chr(static_cast<TCHAR>('A' + Index));
		}
	}

	void AddUniqueOption(TArray<FEnglishOption>& Options, const FString& Text, bool bCorrect, int32 Limit)
	{
		if (Text.IsEmpty() || Options.Num() >= Limit)
		{
			return;
		}

		for (const FEnglishOption& Option : Options)
		{
			if (Option.Text.Equals(Text, ESearchCase::IgnoreCase))
			{
				return;
			}
		}

		FEnglishOption Option;
		Option.Text = Text;
		Option.bCorrect = bCorrect;
		Options.Add(Option);
	}

	TArray<FString> BuildMisspellings(const FString& Word, const TArray<FEnglishWord>& Words)
	{
		TArray<FString> Results;
		TSet<FString> Blocked;
		Blocked.Add(Word.ToLower());
		for (const FEnglishWord& Entry : Words)
		{
			Blocked.Add(Entry.Word.ToLower());
		}

		auto TryAdd = [&Results, &Blocked](FString Candidate)
		{
			Candidate = Candidate.ToLower();
			if (Candidate.Len() < 2 || Blocked.Contains(Candidate))
			{
				return;
			}

			Blocked.Add(Candidate);
			Results.Add(Candidate);
		};

		const FString Lower = Word.ToLower();
		for (int32 Index = 0; Index < Lower.Len(); ++Index)
		{
			TryAdd(Lower.Left(Index) + Lower.Mid(Index + 1));
		}

		for (int32 Index = 0; Index < Lower.Len() - 1; ++Index)
		{
			FString Swapped = Lower;
			Swap(Swapped[Index], Swapped[Index + 1]);
			TryAdd(Swapped);
		}

		for (int32 Index = 0; Index < Lower.Len(); ++Index)
		{
			TryAdd(Lower.Left(Index) + Lower.Mid(Index, 1) + Lower.Mid(Index));
		}

		const TCHAR Vowels[] = {TEXT('a'), TEXT('e'), TEXT('i'), TEXT('o'), TEXT('u')};
		for (int32 Index = 0; Index < Lower.Len(); ++Index)
		{
			if (!IsVowel(Lower[Index]))
			{
				continue;
			}

			for (const TCHAR Vowel : Vowels)
			{
				if (Vowel == Lower[Index])
				{
					continue;
				}

				FString Replaced = Lower;
				Replaced[Index] = Vowel;
				TryAdd(Replaced);
			}
		}

		for (int32 Index = Results.Num() - 1; Index > 0; --Index)
		{
			Results.Swap(Index, FMath::RandRange(0, Index));
		}

		return Results;
	}

	FString ChallengeForQuestion(const FEnglishLevel& Level, const FEnglishWord& Word, int32 QuestionOrdinal)
	{
		if (Level.Challenge.Equals(TEXT("Mixed"), ESearchCase::IgnoreCase))
		{
			if (!Word.Sentence.IsEmpty() && QuestionOrdinal % 4 == 3)
			{
				return TEXT("Sentence");
			}

			switch (QuestionOrdinal % 3)
			{
			case 0:
				return TEXT("MeaningToWord");
			case 1:
				return TEXT("WordToMeaning");
			default:
				return TEXT("Spelling");
			}
		}

		if (Level.Challenge.Equals(TEXT("Sentence"), ESearchCase::IgnoreCase) && Word.Sentence.IsEmpty())
		{
			return TEXT("MeaningToWord");
		}

		return Level.Challenge;
	}

	bool LoadLevelsFromString(const FString& JsonText, TArray<FEnglishLevel>& OutLevels)
	{
		TSharedPtr<FJsonObject> Root;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
		if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
		{
			return false;
		}

		const TArray<TSharedPtr<FJsonValue>>* LevelValues = nullptr;
		if (!Root->TryGetArrayField(TEXT("levels"), LevelValues))
		{
			return false;
		}

		for (const TSharedPtr<FJsonValue>& LevelValue : *LevelValues)
		{
			const TSharedPtr<FJsonObject> LevelObject = LevelValue.IsValid() ? LevelValue->AsObject() : nullptr;
			if (!LevelObject.IsValid())
			{
				continue;
			}

			auto ReadString = [](const TSharedPtr<FJsonObject>& Object, const TCHAR* Field)
			{
				FString Value;
				if (Object.IsValid())
				{
					Object->TryGetStringField(Field, Value);
				}
				return Value;
			};

			FEnglishLevel Level;
			Level.Id = LevelObject->HasField(TEXT("id")) ? LevelObject->GetIntegerField(TEXT("id")) : 0;
			Level.Title = ReadString(LevelObject, TEXT("title"));
			Level.Description = ReadString(LevelObject, TEXT("description"));
			Level.Challenge = ReadString(LevelObject, TEXT("challenge"));
			Level.TimeLimit = LevelObject->HasField(TEXT("timeLimit"))
				                  ? static_cast<float>(LevelObject->GetNumberField(TEXT("timeLimit")))
				                  : 90.f;
			Level.Lives = LevelObject->HasField(TEXT("lives")) ? LevelObject->GetIntegerField(TEXT("lives")) : 3;
			Level.QuestionCount = LevelObject->HasField(TEXT("questionCount"))
				                      ? LevelObject->GetIntegerField(TEXT("questionCount"))
				                      : 5;
			Level.OptionCount = LevelObject->HasField(TEXT("optionCount"))
				                    ? LevelObject->GetIntegerField(TEXT("optionCount"))
				                    : 3;

			const TArray<TSharedPtr<FJsonValue>>* WordValues = nullptr;
			if (LevelObject->TryGetArrayField(TEXT("words"), WordValues))
			{
				for (const TSharedPtr<FJsonValue>& WordValue : *WordValues)
				{
					const TSharedPtr<FJsonObject> WordObject = WordValue.IsValid() ? WordValue->AsObject() : nullptr;
					if (!WordObject.IsValid())
					{
						continue;
					}

					auto ReadWordString = [](const TSharedPtr<FJsonObject>& Object, const TCHAR* Field)
					{
						FString Value;
						if (Object.IsValid())
						{
							Object->TryGetStringField(Field, Value);
						}
						return Value;
					};

					FEnglishWord Word;
					Word.Word = ReadWordString(WordObject, TEXT("word")).TrimStartAndEnd();
					Word.Meaning = ReadWordString(WordObject, TEXT("meaning")).TrimStartAndEnd();
					Word.Sentence = ReadWordString(WordObject, TEXT("sentence")).TrimStartAndEnd();
					Word.SentenceMeaning = ReadWordString(WordObject, TEXT("sentenceMeaning")).TrimStartAndEnd();
					if (!Word.Word.IsEmpty() && !Word.Meaning.IsEmpty())
					{
						Level.Words.Add(Word);
					}
				}
			}

			Level.QuestionCount = FMath::Clamp(Level.QuestionCount, 1, FMath::Max(1, Level.Words.Num()));
			Level.OptionCount = FMath::Clamp(Level.OptionCount, 2, 4);
			Level.Lives = FMath::Max(1, Level.Lives);
			Level.TimeLimit = FMath::Max(15.f, Level.TimeLimit);
			if (Level.Id > 0 && Level.Words.Num() > 0)
			{
				OutLevels.Add(Level);
			}
		}

		OutLevels.Sort([](const FEnglishLevel& A, const FEnglishLevel& B)
		{
			return A.Id < B.Id;
		});
		return OutLevels.Num() > 0;
	}
}

bool FEnglishVocabularySet::LoadFromGameContent()
{
	Levels.Reset();

	const TArray<FString> Candidates = {
		FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/EnglishVocabulary.json")),
		FPaths::Combine(FPaths::ProjectDir(), TEXT("Content/Data/EnglishVocabulary.json")),
		FPaths::Combine(FPaths::LaunchDir(), TEXT("Content/Data/EnglishVocabulary.json")),
		FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("EnglishVocabulary.json"))
	};

	for (const FString& Path : Candidates)
	{
		FString JsonText;
		if (!FPaths::FileExists(Path) || !FFileHelper::LoadFileToString(JsonText, *Path))
		{
			continue;
		}

		if (LoadLevelsFromString(JsonText, Levels))
		{
			UE_LOG(LogEnglishLearn, Log, TEXT("Loaded %d English levels from %s"), Levels.Num(), *Path);
			return true;
		}

		UE_LOG(LogEnglishLearn, Warning, TEXT("English vocabulary file could not be parsed: %s"), *Path);
	}

	UE_LOG(LogEnglishLearn, Warning, TEXT("English vocabulary file was not found. Using the built-in word list."));
	FEnglishLevel Level;
	Level.Id = 1;
	Level.Title = TEXT("第1关 · 看中文选英文");
	Level.Description = TEXT("词库文件缺失，当前使用内置单词。把单词写进 Content/Data/EnglishVocabulary.json 即可扩展。");
	Level.Challenge = TEXT("MeaningToWord");
	Level.TimeLimit = 90.f;
	Level.Lives = 3;
	Level.QuestionCount = 4;
	Level.OptionCount = 3;
	Level.Words = {
		{TEXT("apple"), TEXT("苹果"), TEXT(""), TEXT("")},
		{TEXT("book"), TEXT("书"), TEXT(""), TEXT("")},
		{TEXT("water"), TEXT("水"), TEXT(""), TEXT("")},
		{TEXT("school"), TEXT("学校"), TEXT(""), TEXT("")}
	};
	Levels.Add(Level);
	return true;
}

const FEnglishLevel* FEnglishVocabularySet::FindLevel(int32 LevelId) const
{
	for (const FEnglishLevel& Level : Levels)
	{
		if (Level.Id == LevelId)
		{
			return &Level;
		}
	}

	return nullptr;
}

bool FEnglishVocabularySet::MakeQuestion(const FEnglishLevel& Level, TSet<int32>& UsedWordIndices,
                                         int32 QuestionOrdinal, FEnglishQuestion& OutQuestion)
{
	if (Level.Words.Num() == 0)
	{
		return false;
	}

	TArray<int32> Available;
	for (int32 Index = 0; Index < Level.Words.Num(); ++Index)
	{
		if (!UsedWordIndices.Contains(Index))
		{
			Available.Add(Index);
		}
	}

	if (Available.Num() == 0)
	{
		UsedWordIndices.Reset();
		for (int32 Index = 0; Index < Level.Words.Num(); ++Index)
		{
			Available.Add(Index);
		}
	}

	const int32 WordIndex = Available[FMath::RandRange(0, Available.Num() - 1)];
	UsedWordIndices.Add(WordIndex);
	const FEnglishWord& Word = Level.Words[WordIndex];
	const FString Challenge = ChallengeForQuestion(Level, Word, QuestionOrdinal);
	const int32 OptionLimit = FMath::Clamp(Level.OptionCount, 2, 4);

	OutQuestion = FEnglishQuestion();
	OutQuestion.AnswerWord = Word.Word;
	OutQuestion.AnswerMeaning = Word.Meaning;

	if (Challenge.Equals(TEXT("WordToMeaning"), ESearchCase::IgnoreCase))
	{
		OutQuestion.Prompt = FString::Printf(TEXT("单词  %s  的中文意思是？"), *Word.Word);
		OutQuestion.Hint = TEXT("靶子上是 A / B / C / D，对着下面列出的正确中文所对应的字母射击。");
		AddUniqueOption(OutQuestion.Options, Word.Meaning, true, OptionLimit);
		for (int32 Index = 0; Index < Level.Words.Num() && OutQuestion.Options.Num() < OptionLimit; ++Index)
		{
			AddUniqueOption(OutQuestion.Options, Level.Words[Index].Meaning, false, OptionLimit);
		}
	}
	else if (Challenge.Equals(TEXT("Spelling"), ESearchCase::IgnoreCase))
	{
		OutQuestion.Prompt = FString::Printf(TEXT("请拼写：%s"), *Word.Meaning);
		OutQuestion.Hint = TEXT("只有一个拼写是正确的，射击那个单词。");
		AddUniqueOption(OutQuestion.Options, Word.Word.ToLower(), true, OptionLimit);
		for (const FString& Misspelling : BuildMisspellings(Word.Word, Level.Words))
		{
			AddUniqueOption(OutQuestion.Options, Misspelling, false, OptionLimit);
			if (OutQuestion.Options.Num() >= OptionLimit)
			{
				break;
			}
		}
	}
	else if (Challenge.Equals(TEXT("Sentence"), ESearchCase::IgnoreCase))
	{
		OutQuestion.Prompt = Word.Sentence;
		OutQuestion.Hint = Word.SentenceMeaning.IsEmpty()
			                   ? TEXT("选择能填入空格的单词。")
			                   : Word.SentenceMeaning;
		AddUniqueOption(OutQuestion.Options, Word.Word, true, OptionLimit);
		for (int32 Index = 0; Index < Level.Words.Num() && OutQuestion.Options.Num() < OptionLimit; ++Index)
		{
			AddUniqueOption(OutQuestion.Options, Level.Words[Index].Word, false, OptionLimit);
		}
	}
	else
	{
		OutQuestion.Prompt = FString::Printf(TEXT("射击表示「%s」的英文单词"), *Word.Meaning);
		OutQuestion.Hint = TEXT("瞄准写着正确英文的靶子，按下开火键。");
		AddUniqueOption(OutQuestion.Options, Word.Word, true, OptionLimit);
		for (int32 Index = 0; Index < Level.Words.Num() && OutQuestion.Options.Num() < OptionLimit; ++Index)
		{
			AddUniqueOption(OutQuestion.Options, Level.Words[Index].Word, false, OptionLimit);
		}
	}

	if (OutQuestion.Options.Num() < 2)
	{
		AddUniqueOption(OutQuestion.Options, TEXT("none"), false, 2);
	}

	ShuffleOptions(OutQuestion.Options);
	AssignLetters(OutQuestion.Options);
	return true;
}
