// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RoomPromptTriggerActor.generated.h"

class USceneComponent;
class UBoxComponent;
class UPrimitiveComponent;
class AActor;
struct FHitResult;

UCLASS()
class NLA_UE_PROJECT_API ARoomPromptTriggerActor : public AActor
{
	GENERATED_BODY()

public:
	ARoomPromptTriggerActor();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	// အလယ်ခန်းအဝင်တွင် ထားရှိမည့် Trigger Box
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* TriggerBox;

	// Player ဝင်လာချိန် HUD Banner တွင် ပြသမည့် ဂျပန်စာသား
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RoomPrompt")
	FString PromptMessage = TEXT("この部屋では、扉を開けて脱出するために鍵を見つける必要があります。時間切れになる前に鍵を探そう！");

	// Banner စာသား ပြသမည့် ကြာချိန် (စက္ကန့်)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RoomPrompt", meta = (ClampMin = "0.5"))
	float MessageDuration = 5.0f;

	// တစ်ကြိမ်သာ စာသားပေါ်စေမလား (false ထားပါက အခန်းထဲ ပြန်ဝင်တိုင်း ပြန်ပေါ်ပါမည်)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RoomPrompt")
	bool bTriggerOnce = true;

	UFUNCTION()
	void OnTriggerBoxBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

private:
	bool bHasTriggered = false;
};
