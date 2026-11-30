#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ObjectiveZoneActor.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
struct FHitResult;

/**
 * အခန်းသစ် သို့မဟုတ် ဧရိယာသစ်ထဲ Player ဝင်လိုက်သည့်အခါ
 * ဂျပန် Objective / Hint Message ကို HUD တွင် ပြသပေးမည့် Trigger Zone Actor
 */
UCLASS()
class NLA_UE_PROJECT_API AObjectiveZoneActor : public AActor
{
	GENERATED_BODY()

public:
	AObjectiveZoneActor();

	// ဧရိယာ အကျယ်အဝန်း သတ်မှတ်ရန် Box Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* TriggerBox;

	// ဧရိယာထဲ ဝင်လိုက်သည့်အခါ ပြသမည့် ဂျပန် Message
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective")
	FString ObjectiveMessage = TEXT("別の部屋へ行くには、この部屋にある2つのスイッチを操作しよう。");

	// Message ကို ပြသမည့် စက္ကန့်အရေအတွက်
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective")
	float DisplayDuration = 5.0f;

	// တစ်ကြိမ်သာ ပြသလိုပါက true ထားရန်
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Objective")
	bool bTriggerOnce = true;

protected:
	virtual void BeginPlay() override;

	// Box Trigger ထဲ Actor ဝင်လာသည့်အခါ ခေါ်ဆိုမည့် Overlap Callback
	UFUNCTION()
	void OnTriggerBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

private:
	// Message ပြပြီးသား ဟုတ်မဟုတ် မှတ်သားထားသော Flag
	bool bHasTriggered = false;
};