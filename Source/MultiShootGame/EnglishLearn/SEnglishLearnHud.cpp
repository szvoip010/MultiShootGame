#include "SEnglishLearnHud.h"

#include "EnglishFont.h"
#include "EnglishLearnGameMode.h"
#include "Framework/Text/TextLayout.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SOverlay.h"
#include "Widgets/SBoxPanel.h"

void SEnglishLearnHud::Construct(const FArguments& InArgs, TWeakObjectPtr<AEnglishLearnGameMode> InGameMode)
{
	GameMode = InGameMode;
	const FSlateFontInfo TitleFont = MakeEnglishUIFont(30);
	const FSlateFontInfo PromptFont = MakeEnglishUIFont(40);
	const FSlateFontInfo BodyFont = MakeEnglishUIFont(20);
	const FSlateFontInfo SmallFont = MakeEnglishUIFont(16);
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));

	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("+")))
			.Font(MakeEnglishUIFont(28))
			.ColorAndOpacity(FLinearColor(1.f, 0.92f, 0.35f, 0.9f))
			.Visibility(EVisibility::HitTestInvisible)
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		.Padding(28.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(FLinearColor(0.04f, 0.06f, 0.09f, 0.82f))
				.Padding(FMargin(16.f, 10.f))
				.Visibility(EVisibility::HitTestInvisible)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SAssignNew(TitleText, STextBlock)
						.Font(TitleFont)
						.ColorAndOpacity(FLinearColor::White)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
					[
						SAssignNew(StatusText, STextBlock)
						.Font(BodyFont)
						.ColorAndOpacity(FLinearColor(0.95f, 0.86f, 0.45f))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
					[
						SAssignNew(DescriptionText, STextBlock)
						.Font(SmallFont)
						.ColorAndOpacity(FLinearColor(0.82f, 0.88f, 0.92f))
						.AutoWrapText(true)
					]
				]
			]
			+ SVerticalBox::Slot()
			.FillHeight(1.f)
			.VAlign(VAlign_Center)
			.HAlign(HAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SAssignNew(PromptText, STextBlock)
					.Font(PromptFont)
					.ColorAndOpacity(FLinearColor::White)
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
					.Visibility(EVisibility::HitTestInvisible)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 12.f, 0.f, 0.f)
				[
					SAssignNew(HintText, STextBlock)
					.Font(SmallFont)
					.ColorAndOpacity(FLinearColor(0.9f, 0.9f, 0.9f))
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
					.Visibility(EVisibility::HitTestInvisible)
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(FLinearColor(0.04f, 0.06f, 0.09f, 0.82f))
				.Padding(FMargin(16.f, 12.f))
				.Visibility(EVisibility::HitTestInvisible)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SAssignNew(OptionsText, STextBlock)
						.Font(BodyFont)
						.ColorAndOpacity(FLinearColor::White)
						.AutoWrapText(true)
						.Justification(ETextJustify::Center)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
					[
						SAssignNew(FeedbackBorder, SBorder)
						.BorderImage(WhiteBrush)
						.Padding(FMargin(10.f, 6.f))
						.Visibility(EVisibility::Collapsed)
						[
							SAssignNew(FeedbackText, STextBlock)
							.Font(BodyFont)
							.AutoWrapText(true)
							.Justification(ETextJustify::Center)
						]
					]
				]
			]
		]
		+ SOverlay::Slot()
		[
			SAssignNew(EndBorder, SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.62f))
			.Visibility(EVisibility::Collapsed)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SBox)
				.WidthOverride(560.f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush)
					.BorderBackgroundColor(FLinearColor(0.08f, 0.1f, 0.14f, 0.96f))
					.Padding(24.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SAssignNew(EndTitleText, STextBlock)
							.Font(TitleFont)
							.ColorAndOpacity(FLinearColor::White)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 12.f).HAlign(HAlign_Center)
						[
							SAssignNew(EndBodyText, STextBlock)
							.Font(BodyFont)
							.ColorAndOpacity(FLinearColor(0.9f, 0.9f, 0.9f))
							.AutoWrapText(true)
							.Justification(ETextJustify::Center)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 18.f, 0.f, 0.f)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(4.f, 0.f)
							[
								SAssignNew(ResumeButton, SButton)
								.HAlign(HAlign_Center)
								.OnClicked_Lambda([this]()
								{
									if (AEnglishLearnGameMode* Mode = GameMode.Get())
									{
										Mode->ResumeLesson();
									}
									return FReply::Handled();
								})
								[
									SNew(STextBlock).Text(FText::FromString(TEXT("继续"))).Font(BodyFont)
								]
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(4.f, 0.f)
							[
								SAssignNew(NextButton, SButton)
								.HAlign(HAlign_Center)
								.OnClicked_Lambda([this]()
								{
									if (AEnglishLearnGameMode* Mode = GameMode.Get())
									{
										Mode->NextLevel();
									}
									return FReply::Handled();
								})
								[
									SNew(STextBlock).Text(FText::FromString(TEXT("下一关"))).Font(BodyFont)
								]
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(4.f, 0.f)
							[
								SNew(SButton)
								.HAlign(HAlign_Center)
								.OnClicked_Lambda([this]()
								{
									if (AEnglishLearnGameMode* Mode = GameMode.Get())
									{
										Mode->RetryLevel();
									}
									return FReply::Handled();
								})
								[
									SNew(STextBlock).Text(FText::FromString(TEXT("再试一次"))).Font(BodyFont)
								]
							]
							+ SHorizontalBox::Slot().FillWidth(1.f).Padding(4.f, 0.f)
							[
								SNew(SButton)
								.HAlign(HAlign_Center)
								.OnClicked_Lambda([this]()
								{
									if (AEnglishLearnGameMode* Mode = GameMode.Get())
									{
										Mode->ReturnToMainMenu();
									}
									return FReply::Handled();
								})
								[
									SNew(STextBlock).Text(FText::FromString(TEXT("返回主菜单"))).Font(BodyFont)
								]
							]
						]
					]
				]
			]
		]
	];
}

void SEnglishLearnHud::ApplyView(const FEnglishHudView& View)
{
	if (TitleText.IsValid())
	{
		TitleText->SetText(FText::FromString(View.Title));
	}
	if (StatusText.IsValid())
	{
		const FString Status = View.bShowEnd || View.bPaused
			                       ? View.StatusLine
			                       : View.StatusLine + TEXT("    P / Esc 暂停");
		StatusText->SetText(FText::FromString(Status));
	}
	if (DescriptionText.IsValid())
	{
		DescriptionText->SetText(FText::FromString(View.Description));
	}
	if (PromptText.IsValid())
	{
		PromptText->SetText(FText::FromString(View.Prompt));
		PromptText->SetVisibility(View.bShowEnd ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
	}
	if (HintText.IsValid())
	{
		HintText->SetText(FText::FromString(View.Hint));
		HintText->SetVisibility(View.bShowEnd ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
	}
	if (OptionsText.IsValid())
	{
		OptionsText->SetText(FText::FromString(View.OptionsLine.IsEmpty() ? FString() : TEXT("选项    ") + View.OptionsLine));
	}
	if (FeedbackBorder.IsValid())
	{
		FeedbackBorder->SetVisibility(View.bShowFeedback && !View.bShowEnd ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
		FeedbackBorder->SetBorderBackgroundColor(View.bFeedbackCorrect
			                                         ? FLinearColor(0.08f, 0.45f, 0.18f, 0.95f)
			                                         : FLinearColor(0.55f, 0.12f, 0.1f, 0.95f));
	}
	if (FeedbackText.IsValid())
	{
		FeedbackText->SetText(FText::FromString(View.Feedback));
		FeedbackText->SetColorAndOpacity(FLinearColor::White);
	}
	if (EndBorder.IsValid())
	{
		EndBorder->SetVisibility(View.bShowEnd || View.bPaused ? EVisibility::Visible : EVisibility::Collapsed);
	}
	if (EndTitleText.IsValid())
	{
		EndTitleText->SetText(FText::FromString(View.bPaused ? TEXT("暂停") : (View.bSuccess ? TEXT("闯关成功") : TEXT("闯关失败"))));
	}
	if (EndBodyText.IsValid())
	{
		const FString Body = View.bPaused
			                     ? TEXT("按 P 或 Esc 也可以继续。")
			                     : View.Feedback + FString::Printf(TEXT("\n正确率 %d%%"), View.AccuracyPercent);
		EndBodyText->SetText(FText::FromString(Body));
	}
	if (ResumeButton.IsValid())
	{
		ResumeButton->SetVisibility(View.bPaused ? EVisibility::Visible : EVisibility::Collapsed);
	}
	if (NextButton.IsValid())
	{
		NextButton->SetVisibility(View.bShowEnd && View.bHasNextLevel ? EVisibility::Visible : EVisibility::Collapsed);
	}
}
