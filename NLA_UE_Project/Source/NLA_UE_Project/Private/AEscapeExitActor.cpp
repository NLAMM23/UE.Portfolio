// Copyright Epic Games, Inc. All Rights Reserved.

#include "AEscapeExitActor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "NLA_UE_ProjectCharacter.h"
#include "InteractHUD.h"

AEscapeExitActor::AEscapeExitActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	ExitMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExitMeshComp"));
	ExitMeshComp->SetupAttachment(SceneRoot);

	EscapeZoneComp = CreateDefaultSubobject<UBoxComponent>(TEXT("EscapeZoneComp"));
	EscapeZoneComp->SetupAttachment(SceneRoot);
	EscapeZoneComp->SetBoxExtent(FVector(120.0f, 120.0f, 120.0f));
	EscapeZoneComp->SetCollisionProfileName(TEXT("Trigger"));
}

void AEscapeExitActor::BeginPlay()
{
	Super::BeginPlay();

	if (EscapeZoneComp)
	{
		EscapeZoneComp->OnComponentBeginOverlap.AddDynamic(this, &AEscapeExitActor::OnEscapeZoneOverlap);
	}
}

void AEscapeExitActor::OnEscapeZoneOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	if (bHasEscaped || !OtherActor || OtherActor == this)
	{
		return;
	}

	ANLA_UE_ProjectCharacter* PlayerChar = Cast<ANLA_UE_ProjectCharacter>(OtherActor);
	if (!PlayerChar)
	{
		return;
	}

	if (!RequiredItemId.IsNone() && !PlayerChar->HasItemInInventory(RequiredItemId))
	{
		if (APlayerController* PC = Cast<APlayerController>(PlayerChar->GetController()))
		{
			if (AInteractHUD* HUD = Cast<AInteractHUD>(PC->GetHUD()))
			{
				HUD->ShowBannerMessage(MissingItemMessage.ToString(), 2.5f);
			}
		}
		return;
	}

	CompleteEscape(PlayerChar);
}

void AEscapeExitActor::CompleteEscape(ANLA_UE_ProjectCharacter* PlayerCharacter)
{
	bHasEscaped = true;

	if (PlayerCharacter)
	{
		if (APlayerController* PC = Cast<APlayerController>(PlayerCharacter->GetController()))
		{
			PlayerCharacter->DisableInput(PC);

			if (AInteractHUD* HUD = Cast<AInteractHUD>(PC->GetHUD()))
			{
				HUD->ShowBannerMessage(EscapeClearMessage.ToString(), RestartDelaySeconds);
			}
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			TransitionTimerHandle,
			this,
			&AEscapeExitActor::HandlePostEscapeTransition,
			RestartDelaySeconds,
			false
		);
	}
}

void AEscapeExitActor::HandlePostEscapeTransition()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!NextLevelName.IsNone())
	{
		UGameplayStatics::OpenLevel(World, NextLevelName);
	}
	else
	{
		const FString CurrentLevelName = UGameplayStatics::GetCurrentLevelName(World, true);
		UGameplayStatics::OpenLevel(World, FName(*CurrentLevelName));
	}
}