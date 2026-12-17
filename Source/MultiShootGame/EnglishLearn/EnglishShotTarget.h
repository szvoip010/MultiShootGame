#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EnglishShotTarget.generated.h"

UINTERFACE(MinimalAPI)
class UEnglishShotTarget : public UInterface
{
	GENERATED_BODY()
};

class MULTISHOOTGAME_API IEnglishShotTarget
{
	GENERATED_BODY()

public:
	virtual void NotifyShot(AActor* Shooter) = 0;
};

inline bool TryNotifyEnglishShotTarget(AActor* OtherActor, AActor* Shooter)
{
	if (IEnglishShotTarget* Target = Cast<IEnglishShotTarget>(OtherActor))
	{
		Target->NotifyShot(Shooter);
		return true;
	}

	return false;
}
