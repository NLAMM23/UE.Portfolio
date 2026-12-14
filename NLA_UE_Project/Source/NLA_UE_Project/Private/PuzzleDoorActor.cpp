// Copyright Epic Games, Inc. All Rights Reserved.

#include "PuzzleDoorActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "NLA_UE_ProjectCharacter.h"
#include "InteractHUD.h"

APuzzleDoorActor::APuzzleDoorActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	DoorMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMeshComp"));
	DoorMeshComp->SetupAttachment(SceneRoot);
}

void APuzzleDoorActor::BeginPlay()
{
	Super::BeginPlay();

	if (DoorMeshComp)
	{
		ClosedLocation = DoorMeshComp->GetRelativeLocation();
		ClosedRotation = DoorMeshComp->GetRelativeRotation();
		TargetLocation = ClosedLocation;
		TargetRotation = ClosedRotation;
	}
}

void APuzzleDoorActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsOpened || !DoorMeshComp)
	{
		return;
	}

	if (bUseRotationToOpen)
	{
		const FRotator NextRot = FMath::RInterpTo(DoorMeshComp->GetRelativeRotation(), TargetRotation, DeltaTime, OpenSpeed);
		DoorMeshComp->SetRelativeRotation(NextRot);
	}
	else
	{
		const FVector NextLoc = FMath::VInterpTo(DoorMeshComp->GetRelativeLocation(), TargetLocation, DeltaTime, OpenSpeed);
		DoorMeshComp->SetRelativeLocation(NextLoc);
	}
}

bool APuzzleDoorActor::CanInteract_Implementation() const
{
	return !bIsOpened;
}

FText APuzzleDoorActor::GetInteractText_Implementation() const
{
	return InteractPromptText;
}

void APuzzleDoorActor::Interact_Implementation(AActor* Interactor)
{
	if (bIsOpened)
	{
		return;
	}

	const ANLA_UE_ProjectCharacter* PlayerChar = Cast<ANLA_UE_ProjectCharacter>(Interactor);
	if (!ArePuzzleConditionsMet(PlayerChar))
	{
		ShowHUDMessage(Interactor, LockedMessage, 2.5f);
		return;
	}

	OpenDoor();
	ShowHUDMessage(Interactor, OpenedMessage, 2.5f);
}

void APuzzleDoorActor::AddSolvedPuzzleCount(int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}

	CurrentSolvedPuzzleCount += Amount;
}

void APuzzleDoorActor::OpenDoor()
{
	if (bIsOpened)
	{
		return;
	}

	bIsUnlocked = true;
	bIsOpened = true;

	if (DoorMeshComp)
	{
		TargetLocation = ClosedLocation + OpenOffset;
		TargetRotation = ClosedRotation + OpenRotationOffset;
	}

	ShowCamera();
}

bool APuzzleDoorActor::ArePuzzleConditionsMet(const ANLA_UE_ProjectCharacter* PlayerChar) const
{
	if (bIsUnlocked)
	{
		return true;
	}

	if (RequiredPuzzleCount > 0 && CurrentSolvedPuzzleCount < RequiredPuzzleCount)
	{
		return false;
	}

	if (!RequiredItemId.IsNone())
	{
		if (!PlayerChar || !PlayerChar->HasItemInInventory(RequiredItemId))
		{
			return false;
		}
	}

	return true;
}

void APuzzleDoorActor::ShowHUDMessage(AActor* Interactor, const FString& Message, float Duration) const
{
	const APawn* Pawn = Cast<APawn>(Interactor);
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC)
	{
		return;
	}

	if (AInteractHUD* HUD = Cast<AInteractHUD>(PC->GetHUD()))
	{
		HUD->ShowBannerMessage(Message, Duration);
	}
}

void APuzzleDoorActor::ShowCamera()
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !TargetCamera)
	{
		return;
	}

	// Player ၏ Input ကို ခေတ္တပိတ်ခြင်း
	if (APawn* Pawn = PC->GetPawn())
	{
		Pawn->DisableInput(PC);
	}

	PC->SetViewTargetWithBlend(TargetCamera, 1.5f);

	TWeakObjectPtr<APlayerController> WeakPC(PC);
	FTimerHandle CameraTimerHandle;
	GetWorldTimerManager().SetTimer(CameraTimerHandle, [WeakPC]()
		{
			if (WeakPC.IsValid())
			{
				APlayerController* ValidPC = WeakPC.Get();

				if (APawn* Pawn = ValidPC->GetPawn())
				{
					ValidPC->SetViewTargetWithBlend(Pawn, 1.0f);
					// Input ကို ပြန်ဖွင့်ပေးခြင်း
					Pawn->EnableInput(ValidPC);
				}
			}
		}, CameraHoldTime, false);
}
