#include "ObjectiveZoneActor.h"
#include "Components/BoxComponent.h"
#include "NLA_UE_ProjectCharacter.h"
#include "GameFramework/PlayerController.h"
#include "InteractHUD.h"

AObjectiveZoneActor::AObjectiveZoneActor()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	RootComponent = TriggerBox;

	// Trigger Box အရွယ်အစားနှင့် Overlap Event ကို စတင်သတ်မှတ်ခြင်း
	TriggerBox->SetBoxExtent(FVector(250.0f, 250.0f, 150.0f));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	TriggerBox->SetGenerateOverlapEvents(true);
}

void AObjectiveZoneActor::BeginPlay()
{
	Super::BeginPlay();

	// Overlap Event ကို C++ ဖြင့် ချိတ်ဆက်ခြင်း
	TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AObjectiveZoneActor::OnTriggerBeginOverlap);
}

void AObjectiveZoneActor::OnTriggerBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (bTriggerOnce && bHasTriggered)
	{
		return;
	}

	// Player Character ကိုယ်တိုင် ဝင်လာခြင်း ဟုတ်မဟုတ် စစ်ဆေးခြင်း
	ANLA_UE_ProjectCharacter* PlayerChar = Cast<ANLA_UE_ProjectCharacter>(OtherActor);
	if (!PlayerChar || !PlayerChar->IsLocallyControlled())
	{
		return;
	}

	// Player ၏ HUD မှတစ်ဆင့် Objective Message ကို ပြသခြင်း
	if (APlayerController* PC = Cast<APlayerController>(PlayerChar->GetController()))
	{
		if (AInteractHUD* HUD = Cast<AInteractHUD>(PC->GetHUD()))
		{
			HUD->ShowBannerMessage(ObjectiveMessage, DisplayDuration);
			bHasTriggered = true;
		}
	}
}