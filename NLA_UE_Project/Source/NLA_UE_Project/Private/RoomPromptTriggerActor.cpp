// Copyright Epic Games, Inc. All Rights Reserved.

#include "RoomPromptTriggerActor.h"
#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "NLA_UE_ProjectCharacter.h"
#include "InteractHUD.h"

ARoomPromptTriggerActor::ARoomPromptTriggerActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetBoxExtent(FVector(160.0f, 160.0f, 160.0f));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	TriggerBox->SetGenerateOverlapEvents(true);
}

void ARoomPromptTriggerActor::BeginPlay()
{
	Super::BeginPlay();
	bHasTriggered = false;

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &ARoomPromptTriggerActor::OnTriggerBoxBeginOverlap);
	}
}

void ARoomPromptTriggerActor::OnTriggerBoxBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	if (!OtherActor || OtherActor == this)
	{
		return;
	}

	if (bTriggerOnce && bHasTriggered)
	{
		return;
	}

	ANLA_UE_ProjectCharacter* PlayerChar = Cast<ANLA_UE_ProjectCharacter>(OtherActor);
	if (!PlayerChar)
	{
		if (const APawn* Pawn = Cast<APawn>(OtherActor))
		{
			PlayerChar = Cast<ANLA_UE_ProjectCharacter>(Pawn->GetController() ? Pawn->GetController()->GetPawn() : nullptr);
		}
	}

	if (!PlayerChar || !PlayerChar->IsLocallyControlled() || PlayerChar->IsEscapeEnded())
	{
		return;
	}

	const APlayerController* PC = Cast<APlayerController>(PlayerChar->GetController());
	if (!PC)
	{
		return;
	}

	if (AInteractHUD* HUD = Cast<AInteractHUD>(PC->GetHUD()))
	{
		bHasTriggered = true;
		HUD->ShowBannerMessage(PromptMessage, MessageDuration);
	}
}
