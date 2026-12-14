// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VictoryTriggerActor.generated.h"

class USceneComponent;
class UBoxComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UPrimitiveComponent;
class AActor;
struct FHitResult;

UCLASS()
class NLA_UE_PROJECT_API AVictoryTriggerActor : public AActor
{
	GENERATED_BODY()

public:
	AVictoryTriggerActor();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	// Victory ဖြစ်စေမည့် ဧရိယာ Box
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* VictoryBox;

	// Victory Zone ကို မြင်သာစေရန် C++ မှ တိုက်ရိုက်ထည့်သွင်းထားသော Mesh
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* ZoneMarkerMesh;

	// Victory Zone ကို အလင်းပေးပြီး ထင်ရှားစေရန် Point Light
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UPointLightComponent* ZoneBeaconLight;

	// အနိုင်ရချိန် HUD တွင် ပြသမည့် အခြေခံစာသား
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Victory")
	FString VictoryBaseMessage = TEXT("脱出成功！クリア！");

	// ကျန်ရှိချိန်ကိုပါ စာသားထဲ ထည့်ပြမလား
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Victory")
	bool bShowRemainingTimeInMessage = true;

	// Victory Banner ပြသမည့် ကြာချိန် (စက္ကန့်)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Victory", meta = (ClampMin = "0.5"))
	float BannerDuration = 5.0f;

	// Victory ဖြစ်ချိန် Player Input ကို ပိတ်မပိတ်
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Victory")
	bool bDisableInputOnVictory = true;

	// Victory Zone Visual Mesh ကို ဖွင့်/ပိတ်ရန်
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Victory|Visual")
	bool bShowZoneVisual = true;

	// နောက်ထပ် Level သို့ ပြောင်းလိုပါက Level Name ထည့်ပါ (မပြောင်းလိုပါက NAME_None)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Victory")
	FName NextLevelName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Victory", meta = (ClampMin = "0.0"))
	float NextLevelDelay = 2.5f;

	UFUNCTION()
	void OnVictoryBoxBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

private:
	bool bTriggered = false;
	FTimerHandle NextLevelTimerHandle;

	FString BuildVictoryMessage(const class ANLA_UE_ProjectCharacter* PlayerChar) const;
	void OpenNextLevel();
};
