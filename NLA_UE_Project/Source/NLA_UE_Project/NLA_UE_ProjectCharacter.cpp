// Copyright Epic Games, Inc. All Rights Reserved.

#include "NLA_UE_ProjectCharacter.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "NLA_UE_Project.h"
#include "InteractInterface.h"
#include "InteractHUD.h"
#include "PickupActor.h"
#include "CircuitPuzzleActor.h"
#include "GameFramework/PlayerController.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "Engine/World.h"

ANLA_UE_ProjectCharacter::ANLA_UE_ProjectCharacter()
{
	// Capsule Collision အရွယ်အစား သတ်မှတ်ခြင်း
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);

	// First-person Mesh ဖန်တီးခြင်း
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));
	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));

	// First-person Camera Component ဖန်တီးခြင်း
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	// World-space Mesh နှင့် Capsule ညှိခြင်း
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;
	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// လေထဲကျနေစဉ် နှေးကွေးမှုနှင့် လေထဲ ထိန်းချုပ်မှု သတ်မှတ်ခြင်း
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;

	// Physics Handle Component ဖန်တီးခြင်း
	PhysicsHandleComp = CreateDefaultSubobject<UPhysicsHandleComponent>(TEXT("PhysicsHandleComp"));

	// Knife Mesh Component (လောလောဆယ် မမြင်ရအောင် ဝှက်ထားသည်)
	KnifeMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KnifeMeshComp"));
	KnifeMeshComp->SetupAttachment(FirstPersonMesh);
	KnifeMeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	KnifeMeshComp->SetVisibility(false);
}

void ANLA_UE_ProjectCharacter::BeginPlay()
{
	Super::BeginPlay();

	// ဂိမ်းစတင်ချိန်တွင် Timer state ကို ရှင်းလင်းပြီး Countdown စတင်သည်
	bEscapeEnded = false;
	ActiveCircuitPuzzle = nullptr;
	if (RemainingEscapeTime < 0.0f)
	{
		RemainingEscapeTime = 0.0f;
	}

	if (KnifeMeshComp)
	{
		KnifeMeshComp->SetVisibility(false);
	}

	// Local Player Controller တွင် InteractHUD သတ်မှတ်ပြီး ဂိမ်းစချိန် Banner ပြသခြင်း
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->IsLocalController())
		{
			PC->ClientSetHUD(AInteractHUD::StaticClass());

			if (AInteractHUD* HUD = Cast<AInteractHUD>(PC->GetHUD()))
			{
				HUD->ShowBannerMessage(TEXT("部屋から脱出せよ！"), 3.0f);
			}
		}
	}
}

void ANLA_UE_ProjectCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// ခုန်ရန် Action Binding
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ANLA_UE_ProjectCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ANLA_UE_ProjectCharacter::DoJumpEnd);

		// ရွေ့လျားရန် Action Binding
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ANLA_UE_ProjectCharacter::MoveInput);

		// ကြည့်ရှုရန် Action Binding
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ANLA_UE_ProjectCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ANLA_UE_ProjectCharacter::LookInput);

		// Physics Object ကိုင်ဆောင်ရန် / လွှတ်ချရန် Action Binding
		EnhancedInputComponent->BindAction(GrabAction, ETriggerEvent::Started, this, &ANLA_UE_ProjectCharacter::GrabObject);

		// E ခလုတ်ဖြင့် Interact လုပ်ရန် Key Binding
		PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &ANLA_UE_ProjectCharacter::Interact);

		// Q ခလုတ်ဖြင့် Pick Up လုပ်ရန် Key Binding
		PlayerInputComponent->BindKey(EKeys::Q, IE_Pressed, this, &ANLA_UE_ProjectCharacter::OnPickupKeyPressed);
	}
	else
	{
		UE_LOG(LogNLA_UE_Project, Error, TEXT("'%s' Failed to find an Enhanced Input Component!"), *GetNameSafe(this));
	}

	// Circuit Puzzle ထိန်းချုပ်ရန် Key Binding များ
	PlayerInputComponent->BindKey(EKeys::W, IE_Pressed, this, &ANLA_UE_ProjectCharacter::HandlePuzzleMoveUp);
	PlayerInputComponent->BindKey(EKeys::Up, IE_Pressed, this, &ANLA_UE_ProjectCharacter::HandlePuzzleMoveUp);

	PlayerInputComponent->BindKey(EKeys::S, IE_Pressed, this, &ANLA_UE_ProjectCharacter::HandlePuzzleMoveDown);
	PlayerInputComponent->BindKey(EKeys::Down, IE_Pressed, this, &ANLA_UE_ProjectCharacter::HandlePuzzleMoveDown);

	PlayerInputComponent->BindKey(EKeys::A, IE_Pressed, this, &ANLA_UE_ProjectCharacter::HandlePuzzleMoveLeft);
	PlayerInputComponent->BindKey(EKeys::Left, IE_Pressed, this, &ANLA_UE_ProjectCharacter::HandlePuzzleMoveLeft);

	PlayerInputComponent->BindKey(EKeys::D, IE_Pressed, this, &ANLA_UE_ProjectCharacter::HandlePuzzleMoveRight);
	PlayerInputComponent->BindKey(EKeys::Right, IE_Pressed, this, &ANLA_UE_ProjectCharacter::HandlePuzzleMoveRight);

	PlayerInputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ANLA_UE_ProjectCharacter::HandlePuzzleRotate);
	PlayerInputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ANLA_UE_ProjectCharacter::HandlePuzzleRotate);

	PlayerInputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ANLA_UE_ProjectCharacter::HandlePuzzleClose);
	PlayerInputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ANLA_UE_ProjectCharacter::HandlePuzzleClose);
}

void ANLA_UE_ProjectCharacter::MoveInput(const FInputActionValue& Value)
{
	if (IsInCircuitPuzzle())
	{
		return;
	}

	const FVector2D MovementVector = Value.Get<FVector2D>();
	DoMove(MovementVector.X, MovementVector.Y);
}

void ANLA_UE_ProjectCharacter::LookInput(const FInputActionValue& Value)
{
	if (IsInCircuitPuzzle())
	{
		return;
	}

	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	DoAim(LookAxisVector.X, LookAxisVector.Y);
}

void ANLA_UE_ProjectCharacter::DoAim(float Yaw, float Pitch)
{
	if (GetController())
	{
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void ANLA_UE_ProjectCharacter::DoMove(float Right, float Forward)
{
	if (GetController())
	{
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void ANLA_UE_ProjectCharacter::DoJumpStart()
{
	if (IsInCircuitPuzzle())
	{
		return;
	}

	Jump();
}

void ANLA_UE_ProjectCharacter::DoJumpEnd()
{
	StopJumping();
}

void ANLA_UE_ProjectCharacter::GrabObject()
{
	if (IsInCircuitPuzzle() || !PhysicsHandleComp)
	{
		return;
	}

	// ကိုင်ထားပြီးသား Object ရှိနေလျှင် လွှတ်ချသည်
	if (PhysicsHandleComp->GetGrabbedComponent())
	{
		ReleaseObject();
		return;
	}

	const FVector Start = GetFirstPersonCameraComponent()->GetComponentLocation();
	const FVector ForwardVector = GetFirstPersonCameraComponent()->GetForwardVector();
	const FVector End = Start + (ForwardVector * 300.0f);

	FHitResult HitResult;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	if (GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_PhysicsBody, Params))
	{
		UPrimitiveComponent* HitComponent = HitResult.GetComponent();
		if (HitComponent && HitComponent->IsSimulatingPhysics())
		{
			PhysicsHandleComp->GrabComponentAtLocationWithRotation(
				HitComponent,
				NAME_None,
				HitResult.ImpactPoint,
				HitComponent->GetComponentRotation()
			);
		}
	}
}

void ANLA_UE_ProjectCharacter::OnPickupKeyPressed()
{
	if (IsInCircuitPuzzle())
	{
		return;
	}

	// Focus မိနေသော Object သည် APickupActor ဖြစ်ပြီး IInteractInterface ရှိလျှင် Pick Up လုပ်သည်
	if (FocusedActor.IsValid())
	{
		AActor* Target = FocusedActor.Get();
		if (Cast<APickupActor>(Target) && Target->GetClass()->ImplementsInterface(UInteractInterface::StaticClass()))
		{
			IInteractInterface::Execute_Interact(Target, this);
		}
	}
}

void ANLA_UE_ProjectCharacter::ReleaseObject()
{
	if (PhysicsHandleComp && PhysicsHandleComp->GetGrabbedComponent())
	{
		PhysicsHandleComp->ReleaseComponent();
	}
}

void ANLA_UE_ProjectCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// ဂိမ်းစချိန်မှစတင်သော Escape Timer Countdown ကို Update လုပ်သည်
	UpdateEscapeTimer(DeltaTime);

	// Frame တိုင်း Focus / Grab Prompt ကို Update လုပ်သည်
	UpdateInteractFocus();

	// ကိုင်ထားသော Physics Object ရှိနေလျှင် Camera ရှေ့သို့ လိုက်ရွေ့ပေးသည်
	if (PhysicsHandleComp && PhysicsHandleComp->GetGrabbedComponent())
	{
		const FVector Start = GetFirstPersonCameraComponent()->GetComponentLocation();
		const FVector ForwardVector = GetFirstPersonCameraComponent()->GetForwardVector();
		const FVector TargetLocation = Start + (ForwardVector * 200.0f);

		PhysicsHandleComp->SetTargetLocationAndRotation(TargetLocation, GetFirstPersonCameraComponent()->GetComponentRotation());
	}
}

void ANLA_UE_ProjectCharacter::UpdateEscapeTimer(float DeltaTime)
{
	if (!bUseEscapeTimer || bEscapeEnded)
	{
		return;
	}

	RemainingEscapeTime -= DeltaTime;
	if (RemainingEscapeTime <= 0.0f)
	{
		RemainingEscapeTime = 0.0f;
		TriggerEscapeFail();
	}
}

void ANLA_UE_ProjectCharacter::TriggerEscapeFail()
{
	if (bEscapeEnded)
	{
		return;
	}
	bEscapeEnded = true;
	ActiveCircuitPuzzle = nullptr;

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		DisableInput(PC);
		if (AInteractHUD* HUD = Cast<AInteractHUD>(PC->GetHUD()))
		{
			HUD->ShowBannerMessage(EscapeFailMessage.ToString(), 3.0f);
		}
	}
}

void ANLA_UE_ProjectCharacter::UpdateInteractFocus()
{
	FocusedActor = nullptr;
	FocusedText = FText::GetEmpty();

	if (IsInCircuitPuzzle() || !IsLocallyControlled() || !GetFirstPersonCameraComponent())
	{
		return;
	}

	// လက်ရှိ Physics Object ကိုင်ထားဆဲ ဖြစ်ပါက အပေါ်တွင် "離す" နှင့် အောက်ခြေတွင် "[LeftMouseKey]" ပြသည်
	if (PhysicsHandleComp && PhysicsHandleComp->GetGrabbedComponent())
	{
		FocusedActor = PhysicsHandleComp->GetGrabbedComponent()->GetOwner();
		FocusedText = FText::FromString(TEXT("離す|LeftMouseKey"));
		return;
	}

	const FVector Start = GetFirstPersonCameraComponent()->GetComponentLocation();
	const FVector End = Start + GetFirstPersonCameraComponent()->GetForwardVector() * InteractDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(InteractTrace), false, this);

	// ၁။ Interact / Pick Up Object များကို ဦးစွာ စစ်ဆေးခြင်း
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		AActor* HitActor = Hit.GetActor();
		if (HitActor && HitActor->GetClass()->ImplementsInterface(UInteractInterface::StaticClass())
			&& IInteractInterface::Execute_CanInteract(HitActor))
		{
			FocusedActor = HitActor;
			FocusedText = IInteractInterface::Execute_GetInteractText(HitActor);
			return;
		}
	}

	// ၂။ Interactable မဟုတ်ပါက Grab လုပ်နိုင်သော Physics Object ရှိမရှိ စစ်ဆေးခြင်း
	FHitResult PhysicsHit;
	if (GetWorld()->LineTraceSingleByChannel(PhysicsHit, Start, End, ECC_PhysicsBody, Params))
	{
		if (UPrimitiveComponent* HitComp = PhysicsHit.GetComponent())
		{
			if (HitComp->IsSimulatingPhysics() && PhysicsHit.GetActor())
			{
				FocusedActor = PhysicsHit.GetActor();
				// အပေါ်တွင် "掴む" နှင့် အောက်ခြေတွင် "[LeftMouseKey]" ပြရန်
				FocusedText = FText::FromString(TEXT("掴む|LeftMouseKey"));
			}
		}
	}
}

void ANLA_UE_ProjectCharacter::Interact()
{
	// Circuit Puzzle ဖွင့်ထားချိန် E ခလုတ်နှိပ်လျှင် လက်ရှိ Tile ကို လှည့်သည်
	if (IsInCircuitPuzzle())
	{
		HandlePuzzleRotate();
		return;
	}

	// Physics Object ကိုင်ထားချိန် E ခလုတ် နှိပ်မိပါက Interact မလုပ်စေရန် ထိန်းချုပ်သည်
	if (PhysicsHandleComp && PhysicsHandleComp->GetGrabbedComponent())
	{
		return;
	}

	// E ခလုတ်သည် Pick Up Actor (Q ခလုတ်သီးသန့်) အတွက် မဟုတ်ဘဲ အခြား Interactable Object များအတွက်သာ ဖြစ်သည်
	if (AActor* Target = FocusedActor.Get())
	{
		if (Cast<APickupActor>(Target))
		{
			return;
		}

		if (Target->GetClass()->ImplementsInterface(UInteractInterface::StaticClass()))
		{
			IInteractInterface::Execute_Interact(Target, this);
		}
	}
}

void ANLA_UE_ProjectCharacter::AddToInventory(FName ItemId)
{
	if (!ItemId.IsNone())
	{
		InventoryItems.Add(ItemId);
	}
}

bool ANLA_UE_ProjectCharacter::HasItemInInventory(FName ItemId) const
{
	return InventoryItems.Contains(ItemId);
}

void ANLA_UE_ProjectCharacter::OpenCircuitPuzzle(ACircuitPuzzleActor* InPuzzle)
{
	if (!InPuzzle)
	{
		return;
	}

	ReleaseObject();
	ActiveCircuitPuzzle = InPuzzle;
}

void ANLA_UE_ProjectCharacter::CloseCircuitPuzzle()
{
	ActiveCircuitPuzzle = nullptr;
}

void ANLA_UE_ProjectCharacter::HandlePuzzleMoveUp()
{
	if (ACircuitPuzzleActor* Puzzle = ActiveCircuitPuzzle.Get())
	{
		Puzzle->MoveSelection(-1, 0);
	}
}

void ANLA_UE_ProjectCharacter::HandlePuzzleMoveDown()
{
	if (ACircuitPuzzleActor* Puzzle = ActiveCircuitPuzzle.Get())
	{
		Puzzle->MoveSelection(1, 0);
	}
}

void ANLA_UE_ProjectCharacter::HandlePuzzleMoveLeft()
{
	if (ACircuitPuzzleActor* Puzzle = ActiveCircuitPuzzle.Get())
	{
		Puzzle->MoveSelection(0, -1);
	}
}

void ANLA_UE_ProjectCharacter::HandlePuzzleMoveRight()
{
	if (ACircuitPuzzleActor* Puzzle = ActiveCircuitPuzzle.Get())
	{
		Puzzle->MoveSelection(0, 1);
	}
}

void ANLA_UE_ProjectCharacter::HandlePuzzleRotate()
{
	if (ACircuitPuzzleActor* Puzzle = ActiveCircuitPuzzle.Get())
	{
		Puzzle->RotateSelectedTile();
	}
}

void ANLA_UE_ProjectCharacter::HandlePuzzleClose()
{
	if (IsInCircuitPuzzle())
	{
		CloseCircuitPuzzle();
	}
}

void ANLA_UE_ProjectCharacter::TriggerEscapeVictory(const FString& InVictoryMessage, float BannerDuration, bool bDisablePlayerInput)
{
	if (bEscapeEnded)
	{
		return;
	}

	// အချိန်ကုန်သွားပြီးသားဆိုရင် Victory မဖြစ်စေပါ
	if (bUseEscapeTimer && RemainingEscapeTime <= 0.0f)
	{
		return;
	}

	bEscapeEnded = true;
	bUseEscapeTimer = false;
	ActiveCircuitPuzzle = nullptr;
	ReleaseObject();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (bDisablePlayerInput)
		{
			DisableInput(PC);
		}

		if (AInteractHUD* HUD = Cast<AInteractHUD>(PC->GetHUD()))
		{
			HUD->ShowBannerMessage(InVictoryMessage, BannerDuration);
		}
	}
}
