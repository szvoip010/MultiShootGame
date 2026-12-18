#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnglishShotTarget.h"
#include "EnglishWordTarget.generated.h"

class UBoxComponent;
class UTextRenderComponent;

UCLASS()
class MULTISHOOTGAME_API AEnglishWordTarget : public AActor, public IEnglishShotTarget
{
	GENERATED_BODY()

public:
	AEnglishWordTarget();

	void SetupTarget(const FString& InLetter, const FString& InText, bool bInCorrect, const FLinearColor& Color);

	virtual void NotifyShot(AActor* Shooter) override;

	virtual void Tick(float DeltaSeconds) override;

	void SetResolvedColor(bool bShotCorrect);

	bool IsCorrect() const { return bCorrect; }

protected:
	UPROPERTY(VisibleAnywhere)
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* PlateMesh;

	UPROPERTY(VisibleAnywhere)
	UBoxComponent* HitBox;

	UPROPERTY(VisibleAnywhere)
	UTextRenderComponent* WordText;

	bool bCorrect = false;
	bool bResolved = false;
	FString DisplayText;
};
