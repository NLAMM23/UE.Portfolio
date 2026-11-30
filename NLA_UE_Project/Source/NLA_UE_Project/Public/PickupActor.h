#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractInterface.h"
#include "PickupActor.generated.h"

class UStaticMeshComponent;
class USceneComponent;

/**
 * Cone / Cube / Cylinder စသည့် Object များကို Q ခလုတ်ဖြင့် ကောက်ယူပြီး
 * Inventory ထဲ သိမ်းဆည်းကာ ဂိမ်းလောကထဲမှ ပျောက်သွားစေမည့် Pick Up Actor
 */
UCLASS()
class NLA_UE_PROJECT_API APickupActor : public AActor, public IInteractInterface
{
	GENERATED_BODY()

public:
	APickupActor();

	// Root Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	// Editor တွင် Cone / Cube / Cylinder စသည် ပြောင်းထည့်နိုင်သော Static Mesh Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* MeshComp;

	// Inventory ထဲ သိမ်းဆည်းမည့် Item ID
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	FName ItemId = TEXT("PickupItem");

	// HUD အပေါ်ဘက်တွင် ပြသမည့် ဂျပန်စာသား ("拾う")
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	FText ActionLabel = FText::FromString(TEXT("拾う"));

	// HUD အောက်ခြေတွင် ပြသမည့် ခလုတ် ("Q")
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickup")
	FName PickupKeyName = TEXT("Q");

	// IInteractInterface Implementation
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractText_Implementation() const override;
	virtual bool CanInteract_Implementation() const override;

private:
	// ကောက်ယူပြီးသား ဟုတ်မဟုတ် မှတ်သားထားသော Flag
	bool bIsPickedUp = false;
};