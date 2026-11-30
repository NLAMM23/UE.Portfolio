#include "PickupActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "NLA_UE_ProjectCharacter.h"
#include "InteractHUD.h"
#include "GameFramework/PlayerController.h"

APickupActor::APickupActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	MeshComp->SetupAttachment(SceneRoot);

	// Camera Line Trace (ECC_Visibility) နှင့် Physics/Collision များ ထိမိစေရန် သတ်မှတ်ခြင်း
	MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	MeshComp->SetCollisionResponseToAllChannels(ECR_Block);
	MeshComp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

bool APickupActor::CanInteract_Implementation() const
{
	// မကောက်ယူရသေးမှသာ Interact / Pick Up လုပ်နိုင်မည်
	return !bIsPickedUp;
}

FText APickupActor::GetInteractText_Implementation() const
{
	// HUD တွင် အပေါ် "拾う" နှင့် အောက် "[Q]" ခွဲပြနိုင်ရန် "|" ဖြင့် ပေါင်းပို့သည်
	return FText::FromString(FString::Printf(TEXT("%s|%s"), *ActionLabel.ToString(), *PickupKeyName.ToString()));
}

void APickupActor::Interact_Implementation(AActor* Interactor)
{
	if (!CanInteract_Implementation() || !Interactor)
	{
		return;
	}

	bIsPickedUp = true;

	// Player ၏ Inventory ထဲ Item ID ထည့်ပြီး ဂျပန် Banner Message ပြသသည်
	if (ANLA_UE_ProjectCharacter* PlayerChar = Cast<ANLA_UE_ProjectCharacter>(Interactor))
	{
		PlayerChar->AddToInventory(ItemId);

		if (APlayerController* PC = Cast<APlayerController>(PlayerChar->GetController()))
		{
			if (AInteractHUD* HUD = Cast<AInteractHUD>(PC->GetHUD()))
			{
				const FString Msg = FString::Printf(TEXT("%s を入手した！"), *ItemId.ToString());
				HUD->ShowBannerMessage(Msg, 2.0f);
			}
		}
	}

	// ဂိမ်းလောကထဲမှ ချက်ချင်း ပျောက်သွားစေရန် Mesh နှင့် Collision ပိတ်သည်
	if (MeshComp)
	{
		MeshComp->SetSimulatePhysics(false);
		MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
}