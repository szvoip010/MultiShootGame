// Fill out your copyright notice in the Description page of Project Settings.


#include "MultiShootGameWeapon.h"
#include "MultiShootGameProjectile.h"
#include "MultiShootGame/Character/MultiShootGameCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "MultiShootGame/GameMode/AuthorityFire.h"
#include "MultiShootGame/SaveGame/ChooseWeaponSaveGame.h"
#include "Particles/ParticleSystemComponent.h"
#include "Net/UnrealNetwork.h"

// Sets default values
AMultiShootGameWeapon::AMultiShootGameWeapon()
{
	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	bOnlyRelevantToOwner = true;

	WeaponMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponmeshComponent"));
	WeaponMeshComponent->SetupAttachment(RootComponent);
	WeaponMeshComponent->SetCastHiddenShadow(true);
	WeaponMeshComponent->SetIsReplicated(true);
}

// Called when the game starts or when spawned
void AMultiShootGameWeapon::BeginPlay()
{
	Super::BeginPlay();

	AMultiShootGameCharacter* Character = Cast<AMultiShootGameCharacter>(GetOwner());
	if (Character && Character->IsLocallyControlled())
	{
		const UChooseWeaponSaveGame* SaveGame = Cast<UChooseWeaponSaveGame>(
			UGameplayStatics::LoadGameFromSlot(TEXT("ChooseWeapon"), 0));
		if (SaveGame)
		{
			TArray<FWeaponInfo> WeaponInfoList;
			int32 WeaponIndex = INDEX_NONE;
			switch (CurrentWeaponMode)
			{
			case EWeaponMode::MainWeapon:
				WeaponInfoList = SaveGame->MainWeaponList;
				WeaponIndex = SaveGame->MainWeaponIndex;
				break;
			case EWeaponMode::SecondWeapon:
				WeaponInfoList = SaveGame->SecondWeaponList;
				WeaponIndex = SaveGame->SecondWeaponIndex;
				break;
			case EWeaponMode::ThirdWeapon:
				WeaponInfoList = SaveGame->ThirdWeaponList;
				WeaponIndex = SaveGame->ThirdWeaponIndex;
				break;
			}

			if (WeaponInfoList.IsValidIndex(WeaponIndex))
			{
				WeaponInfo = WeaponInfoList[WeaponIndex];
			}
		}

		bInitializeReady = true;
	}

	// The weapon-select save is what normally fills ProjectileClass. A lesson
	// started before that save exists still has to fire the project's bullet.
	if (!WeaponInfo.ProjectileClass && IsEnglishLesson(GetWorld()))
	{
		WeaponInfo.ProjectileClass = LoadClass<AMultiShootGameProjectileBase>(
			nullptr, TEXT("/Game/Blueprint/Weapon/BP_Projectile.BP_Projectile_C"));
		if (WeaponInfo.BulletNumber <= 0 && WeaponInfo.MaxBulletNumber <= 0)
		{
			WeaponInfo.BulletNumber = 30;
			WeaponInfo.FillUpBulletNumber = 30;
			WeaponInfo.MaxBulletNumber = 120;
			WeaponInfo.FillUpMaxBulletNumber = 120;
			WeaponInfo.BaseDamage = WeaponInfo.BaseDamage > 0.f ? WeaponInfo.BaseDamage : 20.f;
			WeaponInfo.RateOfFire = WeaponInfo.RateOfFire > 1.f ? WeaponInfo.RateOfFire : 600.f;
		}
	}

	TimeBetweenShots = WeaponInfo.RateOfFire > 1.f ? 60.f / WeaponInfo.RateOfFire : 0.5f;
}

void AMultiShootGameWeapon::Fire()
{
	AMultiShootGameCharacter* MyOwner = Cast<AMultiShootGameCharacter>(GetOwner());
	const bool bLesson = IsEnglishLesson(GetWorld());

	if (!bLesson && BulletCheck(MyOwner))
	{
		StopFireCurve();
		
		return;
	}

	if (MyOwner && MyOwner->GetCameraComponent())
	{
		const FVector EyeLocation = MyOwner->GetCameraComponent()->GetComponentLocation();
		const FRotator EyeRotation = MyOwner->GetCameraComponent()->GetComponentRotation();

		if (bLesson)
		{
			TraceEnglishLessonShot(GetWorld(), MyOwner, EyeLocation, EyeLocation + EyeRotation.Vector() * 12000.f);
		}

		FVector ShotDirection = EyeRotation.Vector();

		const float HalfRad = FMath::DegreesToRadians(WeaponInfo.BulletSpread);
		ShotDirection = FMath::VRandCone(ShotDirection, HalfRad, HalfRad);

		const FVector TraceEnd = EyeLocation + (ShotDirection * 3000.f);

		if (WeaponInfo.ProjectileClass && WeaponMeshComponent)
		{
			const FVector MuzzleLocation = WeaponMeshComponent->GetSocketLocation(MuzzleSocketName);
			const FRotator ShotTargetDirection = UKismetMathLibrary::FindLookAtRotation(MuzzleLocation, TraceEnd);

			if (UsesLocalProjectileSpawn(GetWorld()))
			{
				FActorSpawnParameters SpawnParameters;
				SpawnParameters.Owner = GetOwner();
				SpawnParameters.Instigator = GetInstigator();
				SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

				AMultiShootGameProjectileBase* CurrentProjectile = GetWorld()->SpawnActor<
					AMultiShootGameProjectileBase>(WeaponInfo.ProjectileClass, MuzzleLocation, ShotTargetDirection,
					                               SpawnParameters);
				if (!CurrentProjectile)
				{
					return;
				}
				CurrentProjectile->ProjectileInitialize(WeaponInfo.BaseDamage);

				if (WeaponInfo.FireSoundCue)
				{
					UGameplayStatics::PlaySoundAtLocation(GetWorld(), WeaponInfo.FireSoundCue, MuzzleLocation);
				}

				if (WeaponInfo.MuzzleEffect)
				{
					UGameplayStatics::SpawnEmitterAttached(WeaponInfo.MuzzleEffect, WeaponMeshComponent,
					                                       MuzzleSocketName);
				}

				if (BulletShellClass)
				{
					const FVector BulletShellLocation = WeaponMeshComponent->GetSocketLocation(BulletShellName);
					const FRotator BulletShellRotation = WeaponMeshComponent->GetComponentRotation();

					AMultiShootGameBulletShell* BulletShell = GetWorld()->SpawnActor<AMultiShootGameBulletShell>(
						BulletShellClass, BulletShellLocation, BulletShellRotation, SpawnParameters);
					if (BulletShell)
					{
						BulletShell->ThrowBulletShell_Server();
					}
				}
			}
			else
			{
				MyOwner->Fire_Server(WeaponInfo, MuzzleLocation, ShotTargetDirection, MuzzleSocketName);

				if (BulletShellClass)
				{
					const FVector BulletShellLocation = WeaponMeshComponent->GetSocketLocation(BulletShellName);
					const FRotator BulletShellRotation = WeaponMeshComponent->GetComponentRotation();

					MyOwner->ThrowBulletShell_Server(BulletShellClass, BulletShellLocation, BulletShellRotation);
				}
			}
		}

		ShakeCamera();

		BulletFire(MyOwner);

		LastFireTime = GetWorld()->TimeSeconds;
	}
}

void AMultiShootGameWeapon::ShakeCamera()
{
	AMultiShootGameCharacter* MyOwner = Cast<AMultiShootGameCharacter>(GetOwner());
	if (MyOwner)
	{
		APlayerController* PlayerController = Cast<APlayerController>(MyOwner->GetController());
		if (PlayerController)
		{
			PlayerController->ClientStartCameraShake(WeaponInfo.FireCameraShake);
		}
	}
}

void AMultiShootGameWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	//DOREPLIFETIME(AMultiShootGameWeapon, WeaponInfo);
}

void AMultiShootGameWeapon::StartFire()
{
	const float FirstDelay = FMath::Max(LastFireTime + TimeBetweenShots - GetWorld()->TimeSeconds, 0.0f);

	AMultiShootGameCharacter* MyOwner = Cast<AMultiShootGameCharacter>(GetOwner());

	if (BulletCheck(MyOwner))
	{
		StopFireCurve();

		return;
	}
	
	GetWorldTimerManager().SetTimer(TimerHandle, this, &AMultiShootGameWeapon::Fire, TimeBetweenShots, true,
	                                FirstDelay);
	StartFireCurve();
}

void AMultiShootGameWeapon::StopFire()
{
	GetWorldTimerManager().ClearTimer(TimerHandle);

	StopFireCurve();
}

void AMultiShootGameWeapon::FireOfDelay()
{
	if (LastFireTime == 0)
	{
		Fire();

		return;
	}

	const float CurrentFireTime = GetWorld()->GetTimeSeconds();

	if (CurrentFireTime - LastFireTime > WeaponInfo.DelayOfShotgun)
	{
		Fire();
	}
}

void AMultiShootGameWeapon::EnablePhysicsSimulate()
{
	WeaponMeshComponent->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	WeaponMeshComponent->SetCollisionProfileName(FName("Ragdoll"));
	WeaponMeshComponent->SetSimulatePhysics(true);
}

void AMultiShootGameWeapon::ReloadShowMagazineClip(bool Enabled)
{
	if (Enabled)
	{
		WeaponMeshComponent->UnHideBoneByName(ClipBoneName);
	}
	else
	{
		WeaponMeshComponent->HideBoneByName(ClipBoneName, PBO_None);
	}
}

bool AMultiShootGameWeapon::BulletCheck(AMultiShootGameCharacter* MyOwner)
{
	if (WeaponInfo.BulletNumber == 0 && WeaponInfo.MaxBulletNumber == 0)
	{
		return true;
	}

	return false;
}

void AMultiShootGameWeapon::BulletFire(AMultiShootGameCharacter* MyOwner)
{
	if (WeaponInfo.BulletNumber > 0)
	{
		WeaponInfo.BulletNumber--;
	}
	else if (MyOwner)
	{
		MyOwner->BeginReload();
	}
}

void AMultiShootGameWeapon::BulletReload()
{
	if (WeaponInfo.MaxBulletNumber > WeaponInfo.FillUpBulletNumber)
	{
		if (WeaponInfo.BulletNumber < WeaponInfo.FillUpBulletNumber)
		{
			const int TempNumber = WeaponInfo.FillUpBulletNumber - WeaponInfo.BulletNumber;
			WeaponInfo.BulletNumber = WeaponInfo.FillUpBulletNumber;
			WeaponInfo.MaxBulletNumber -= TempNumber;
		}
		else
		{
			WeaponInfo.BulletNumber += WeaponInfo.FillUpBulletNumber;
			WeaponInfo.MaxBulletNumber -= WeaponInfo.FillUpBulletNumber;
		}
	}
	else
	{
		if (WeaponInfo.BulletNumber + WeaponInfo.MaxBulletNumber > WeaponInfo.FillUpBulletNumber)
		{
			const int TempNumber = WeaponInfo.FillUpBulletNumber - WeaponInfo.BulletNumber;
			WeaponInfo.BulletNumber = WeaponInfo.FillUpBulletNumber;
			WeaponInfo.MaxBulletNumber -= TempNumber;;
		}
		else
		{
			WeaponInfo.BulletNumber += WeaponInfo.MaxBulletNumber;
			WeaponInfo.MaxBulletNumber = 0;
		}
	}
}

void AMultiShootGameWeapon::FillUpBullet()
{
	WeaponInfo.BulletNumber = WeaponInfo.FillUpBulletNumber;
	WeaponInfo.MaxBulletNumber = WeaponInfo.FillUpMaxBulletNumber;
}
