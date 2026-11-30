#include "LockedInteractActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NLA_UE_ProjectCharacter.h"
#include "InteractHUD.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

ALockedInteractActor::ALockedInteractActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	MeshComp->SetupAttachment(SceneRoot);

	// Line Trace (ECC_Visibility) နှင့် Collision ထိမိစေရန် သတ်မှတ်ခြင်း
	MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	MeshComp->SetCollisionResponseToAllChannels(ECR_Block);
	MeshComp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void ALockedInteractActor::BeginPlay()
{
	Super::BeginPlay();

	if (MeshComp)
	{
		InitialRelativeLocation = MeshComp->GetRelativeLocation();
		InitialRelativeRotation = MeshComp->GetRelativeRotation();
		TargetRelativeLocation = InitialRelativeLocation;
		TargetRelativeRotation = InitialRelativeRotation;
	}
}

void ALockedInteractActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!MeshComp)
	{
		return;
	}

	// ပွင့်သွားသည့်အခါ Mesh ကို ချောမွေ့စွာ ရွေ့/လှည့်ပေးခြင်း
	const FVector CurrentLoc = MeshComp->GetRelativeLocation();
	if (!CurrentLoc.Equals(TargetRelativeLocation, 0.1f))
	{
		const FVector NextLoc = FMath::VInterpTo(CurrentLoc, TargetRelativeLocation, DeltaTime, OpenInterpSpeed);
		MeshComp->SetRelativeLocation(NextLoc);
	}

	const FRotator CurrentRot = MeshComp->GetRelativeRotation();
	if (!CurrentRot.Equals(TargetRelativeRotation, 0.1f))
	{
		const FRotator NextRot = FMath::RInterpTo(CurrentRot, TargetRelativeRotation, DeltaTime, OpenInterpSpeed);
		MeshComp->SetRelativeRotation(NextRot);
	}
}

bool ALockedInteractActor::CanInteract_Implementation() const
{
	// တစ်ကြိမ်သာ ဖွင့်နိုင်ရန် သတ်မှတ်ထားပြီး ပွင့်ပြီးသွားပါက ထပ်မပြတော့ပါ
	if (bOneTimeUnlock && bIsUnlocked)
	{
		return false;
	}

	return true;
}

FText ALockedInteractActor::GetInteractText_Implementation() const
{
	// Player တွင် လိုအပ်သော Item ရှိနေလျှင် "開ける" (သို့မဟုတ် UnlockedPromptText) ပြမည်
	if (const UWorld* World = GetWorld())
	{
		if (const APlayerController* PC = World->GetFirstPlayerController())
		{
			if (const ANLA_UE_ProjectCharacter* PlayerChar = Cast<ANLA_UE_ProjectCharacter>(PC->GetPawn()))
			{
				if (!RequiredItemId.IsNone() && PlayerChar->HasItemInInventory(RequiredItemId))
				{
					return UnlockedPromptText;
				}
			}
		}
	}

	return LockedPromptText;
}

void ALockedInteractActor::Interact_Implementation(AActor* Interactor)
{
	if (!CanInteract_Implementation() || !Interactor)
	{
		return;
	}

	ANLA_UE_ProjectCharacter* PlayerChar = Cast<ANLA_UE_ProjectCharacter>(Interactor);
	if (!PlayerChar)
	{
		return;
	}

	// RequiredItemId သတ်မှတ်ထားလျှင် Player Inventory ထဲတွင် ရှိမရှိ စစ်ဆေးခြင်း
	if (!RequiredItemId.IsNone() && !PlayerChar->HasItemInInventory(RequiredItemId))
	{
		const FString MissingMsg = MissingItemBannerFormat.Replace(TEXT("%s"), *RequiredItemId.ToString());
		ShowBannerToInteractor(Interactor, MissingMsg);
		return;
	}

	// Item ရှိနေသဖြင့် ဖွင့်လှစ်ခြင်း
	bIsUnlocked = true;
	TargetRelativeLocation = InitialRelativeLocation + UnlockedLocationOffset;
	TargetRelativeRotation = InitialRelativeRotation + UnlockedRotationOffset;

	const FString UnlockedMsg = UnlockedBannerFormat.Replace(TEXT("%s"), *RequiredItemId.ToString());
	ShowBannerToInteractor(Interactor, UnlockedMsg);
}

void ALockedInteractActor::ShowBannerToInteractor(AActor* Interactor, const FString& Message) const
{
	const APawn* InteractorPawn = Cast<APawn>(Interactor);
	if (!InteractorPawn)
	{
		return;
	}

	if (APlayerController* PC = Cast<APlayerController>(InteractorPawn->GetController()))
	{
		if (PC->IsLocalController())
		{
			if (AInteractHUD* HUD = Cast<AInteractHUD>(PC->GetHUD()))
			{
				HUD->ShowBannerMessage(Message, BannerDuration);
			}
		}
	}
}