#include "EnglishWordTarget.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "EnglishLearnGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	bool IsAsciiText(const FString& Text)
	{
		for (const TCHAR Character : Text)
		{
			if (Character > 127)
			{
				return false;
			}
		}

		return true;
	}
}

AEnglishWordTarget::AEnglishWordTarget()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	PlateMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlateMesh"));
	PlateMesh->SetupAttachment(SceneRoot);
	PlateMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlateMesh->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		PlateMesh->SetStaticMesh(CubeMesh.Object);
	}

	HitBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HitBox"));
	HitBox->SetupAttachment(SceneRoot);
	HitBox->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	HitBox->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);
	HitBox->SetBoxExtent(FVector(400.f, 110.f, 70.f));

	WordText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("WordText"));
	WordText->SetupAttachment(SceneRoot);
	WordText->SetRelativeLocation(FVector(24.f, 0.f, 0.f));
	WordText->SetHorizontalAlignment(EHTA_Center);
	WordText->SetVerticalAlignment(EVRTA_TextCenter);
	WordText->SetTextRenderColor(FColor::White);
	WordText->SetWorldSize(90.f);
	WordText->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UFont> RobotoFont(TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"));
	if (RobotoFont.Succeeded())
	{
		WordText->SetFont(RobotoFont.Object);
	}
}

void AEnglishWordTarget::SetupTarget(const FString& InLetter, const FString& InText, bool bInCorrect,
                                     const FLinearColor& Color)
{
	bCorrect = bInCorrect;
	bResolved = false;
	DisplayText = IsAsciiText(InText) ? FString::Printf(TEXT("%s  %s"), *InLetter, *InText) : InLetter;

	if (WordText)
	{
		WordText->SetText(FText::FromString(DisplayText));
		WordText->SetWorldSize(DisplayText.Len() > 12 ? 58.f : 84.f);
	}

	const float Width = DisplayText.Len() > 12 ? 340.f : 240.f;
	if (PlateMesh)
	{
		PlateMesh->SetRelativeScale3D(FVector(0.35f, Width / 100.f, 1.35f));
		if (UMaterialInterface* BaseMaterial = PlateMesh->GetMaterial(0))
		{
			if (UMaterialInstanceDynamic* DynamicMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this))
			{
				DynamicMaterial->SetVectorParameterValue(TEXT("Color"), Color);
				DynamicMaterial->SetVectorParameterValue(TEXT("BaseColor"), Color);
				PlateMesh->SetMaterial(0, DynamicMaterial);
			}
		}
	}

	if (HitBox)
	{
		HitBox->SetBoxExtent(FVector(400.f, Width * 0.5f, 68.f));
	}
}

void AEnglishWordTarget::NotifyShot(AActor* Shooter)
{
	if (bResolved)
	{
		return;
	}

	bResolved = true;
	SetResolvedColor(bCorrect);

	if (UWorld* World = GetWorld())
	{
		if (AEnglishLearnGameMode* GameMode = World->GetAuthGameMode<AEnglishLearnGameMode>())
		{
			GameMode->HandleTargetShot(bCorrect);
		}
	}

	if (Shooter)
	{
		UE_LOG(LogTemp, Verbose, TEXT("English target %s shot by %s"), *DisplayText, *Shooter->GetName());
	}
}

void AEnglishWordTarget::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		FVector ToPlayer = Pawn->GetActorLocation() - GetActorLocation();
		ToPlayer.Z = 0.f;
		if (!ToPlayer.IsNearlyZero())
		{
			SetActorRotation(ToPlayer.Rotation());
		}
	}
}

void AEnglishWordTarget::SetResolvedColor(bool bShotCorrect)
{
	const FLinearColor Color = bShotCorrect ? FLinearColor(0.1f, 0.85f, 0.25f) : FLinearColor(0.9f, 0.15f, 0.12f);
	if (PlateMesh)
	{
		if (UMaterialInstanceDynamic* DynamicMaterial = Cast<UMaterialInstanceDynamic>(PlateMesh->GetMaterial(0)))
		{
			DynamicMaterial->SetVectorParameterValue(TEXT("Color"), Color);
			DynamicMaterial->SetVectorParameterValue(TEXT("BaseColor"), Color);
		}
	}
}
