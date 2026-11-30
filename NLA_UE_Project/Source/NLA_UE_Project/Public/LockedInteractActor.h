#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractInterface.h"
#include "LockedInteractActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;

/**
 * သတ်မှတ်ထားသော ItemId ကို Player Inventory တွင် ရရှိထားမှသာ
 * E ခလုတ်ဖြင့် ဖွင့်/လုပ်ဆောင်နိုင်မည့် Locked Door / Switch Actor
 */
UCLASS()
class NLA_UE_PROJECT_API ALockedInteractActor : public AActor, public IInteractInterface
{
	GENERATED_BODY()

public:
	ALockedInteractActor();

	virtual void Tick(float DeltaTime) override;

	// Root Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	// တံခါး သို့မဟုတ် Switch ၏ Static Mesh Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* MeshComp;

	// ဖွင့်ရန် / လုပ်ဆောင်ရန် လိုအပ်သော Item ID (PickupActor ၏ ItemId နှင့် တူညီရမည်)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockSystem")
	FName RequiredItemId = TEXT("Key_01");

	// ပွင့်သွားပြီးနောက် Item ကို Inventory ထဲမှ ပြန်ဖယ်ထုတ်လိုပါက true ထားရန်
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockSystem")
	bool bConsumeItemOnUnlock = false;

	// တစ်ကြိမ်သာ ဖွင့်နိုင်မည်လား
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockSystem")
	bool bOneTimeUnlock = true;

	// ပွင့်သွားသည့်အခါ Mesh ရွေ့မည့် Relative Location ပြောင်းလဲမှု (ဥပမာ- အောက်သို့ဆင်းရန် Z = -250)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockSystem|Motion")
	FVector UnlockedLocationOffset = FVector(0.0f, 0.0f, -250.0f);

	// ပွင့်သွားသည့်အခါ Mesh လှည့်မည့် Relative Rotation ပြောင်းလဲမှု (ဥပမာ- Yaw = 90)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockSystem|Motion")
	FRotator UnlockedRotationOffset = FRotator(0.0f, 0.0f, 0.0f);

	// ရွေ့လျားမှု / လှည့်မှု Animation အမြန်နှုန်း
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockSystem|Motion")
	float OpenInterpSpeed = 3.0f;

	// HUD တွင် ပြသမည့် Prompt စာသားများ (Single-line "[E] ..." ပုံစံ)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockSystem|UI")
	FText LockedPromptText = FText::FromString(TEXT("鍵が必要"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockSystem|UI")
	FText UnlockedPromptText = FText::FromString(TEXT("開ける"));

	// Item မရှိဘဲ E နှိပ်သည့်အခါ Banner ဖြင့် ပြသမည့် ဂျပန် Message
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockSystem|UI")
	FString MissingItemBannerFormat = TEXT("%s が必要だ！");

	// ဖွင့်လိုက်သည့်အခါ Banner ဖြင့် ပြသမည့် ဂျပန် Message
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockSystem|UI")
	FString UnlockedBannerFormat = TEXT("%s を使って開けた！");

	// Banner ပြသမည့် စက္ကန့်အရေအတွက်
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LockSystem|UI")
	float BannerDuration = 2.5f;

	// IInteractInterface Implementation
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractText_Implementation() const override;
	virtual bool CanInteract_Implementation() const override;

protected:
	virtual void BeginPlay() override;

private:
	// လက်ရှိ ပွင့်သွားပြီ ဟုတ်မဟုတ်
	bool bIsUnlocked = false;

	// Mesh ၏ မူလ Relative Location နှင့် Rotation
	FVector InitialRelativeLocation = FVector::ZeroVector;
	FRotator InitialRelativeRotation = FRotator::ZeroRotator;

	// Target Relative Location နှင့် Rotation
	FVector TargetRelativeLocation = FVector::ZeroVector;
	FRotator TargetRelativeRotation = FRotator::ZeroRotator;

	// Banner Message ကို Local Player HUD တွင် ပြသရန် Helper Function
	void ShowBannerToInteractor(AActor* Interactor, const FString& Message) const;
};