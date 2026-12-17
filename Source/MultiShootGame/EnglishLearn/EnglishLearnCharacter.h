#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnglishLearnCharacter.generated.h"

class UCameraComponent;

UCLASS()
class MULTISHOOTGAME_API AEnglishLearnCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEnglishLearnCharacter();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
	UPROPERTY(VisibleAnywhere)
	UCameraComponent* CameraComponent;

	void MoveForward(float Value);
	void MoveRight(float Value);
	void Fire();
};
