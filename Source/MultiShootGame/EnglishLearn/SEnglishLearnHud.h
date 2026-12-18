#pragma once

#include "CoreMinimal.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

class AEnglishLearnGameMode;

struct FEnglishHudView
{
	FString Title;
	FString Description;
	FString Prompt;
	FString Hint;
	FString Feedback;
	FString OptionsLine;
	FString StatusLine;
	int32 Score = 0;
	int32 Lives = 0;
	int32 QuestionIndex = 0;
	int32 QuestionCount = 0;
	int32 SecondsLeft = 0;
	int32 AccuracyPercent = 0;
	bool bShowFeedback = false;
	bool bFeedbackCorrect = false;
	bool bShowEnd = false;
	bool bSuccess = false;
	bool bPaused = false;
	bool bHasNextLevel = false;
};

class SEnglishLearnHud : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEnglishLearnHud)
		{
		}

	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, TWeakObjectPtr<AEnglishLearnGameMode> InGameMode);

	void ApplyView(const FEnglishHudView& View);

private:
	TWeakObjectPtr<AEnglishLearnGameMode> GameMode;
	TSharedPtr<STextBlock> TitleText;
	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<STextBlock> DescriptionText;
	TSharedPtr<STextBlock> PromptText;
	TSharedPtr<STextBlock> HintText;
	TSharedPtr<STextBlock> OptionsText;
	TSharedPtr<STextBlock> FeedbackText;
	TSharedPtr<STextBlock> EndTitleText;
	TSharedPtr<STextBlock> EndBodyText;
	TSharedPtr<SBorder> FeedbackBorder;
	TSharedPtr<SBorder> EndBorder;
	TSharedPtr<SButton> NextButton;
	TSharedPtr<SButton> ResumeButton;
};
