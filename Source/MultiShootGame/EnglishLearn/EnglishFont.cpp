#include "EnglishFont.h"

#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"

FSlateFontInfo MakeEnglishUIFont(int32 Size)
{
	static TSharedPtr<FCompositeFont> CompositeFont;
	if (!CompositeFont.IsValid())
	{
		const TArray<FString> Candidates = {
			FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data/Fonts/DroidSansFallbackFull.ttf")),
			FPaths::Combine(FPaths::ProjectDir(), TEXT("Content/Data/Fonts/DroidSansFallbackFull.ttf")),
			TEXT("C:/Windows/Fonts/msyh.ttc"),
			TEXT("C:/Windows/Fonts/msyh.ttf"),
			TEXT("C:/Windows/Fonts/simhei.ttf"),
			TEXT("C:/Windows/Fonts/simsun.ttc"),
			TEXT("/usr/share/fonts/truetype/droid/DroidSansFallbackFull.ttf"),
			TEXT("/usr/share/fonts/truetype/wqy/wqy-microhei.ttc")
		};

		FString FontFile;
		for (const FString& Candidate : Candidates)
		{
			if (FPaths::FileExists(Candidate))
			{
				FontFile = Candidate;
				break;
			}
		}

		if (!FontFile.IsEmpty())
		{
			CompositeFont = MakeShared<FCompositeFont>();
			FTypefaceEntry& Entry = CompositeFont->DefaultTypeface.Fonts.AddDefaulted_GetRef();
			Entry.Name = TEXT("Regular");
			Entry.Font = FFontData(FontFile, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
		}
	}

	if (CompositeFont.IsValid() && CompositeFont->DefaultTypeface.Fonts.Num() > 0)
	{
		return FSlateFontInfo(StaticCastSharedPtr<const FCompositeFont>(CompositeFont), Size, TEXT("Regular"));
	}

	return FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), Size);
}
