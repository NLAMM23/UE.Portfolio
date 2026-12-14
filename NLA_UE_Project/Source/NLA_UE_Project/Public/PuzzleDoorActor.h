// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractInterface.h"
#include "PuzzleDoorActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class AActor;

UCLASS()
class NLA_UE_PROJECT_API APuzzleDoorActor : public AActor, public IInteractInterface
{
	GENERATED_BODY()

public:
	APuzzleDoorActor();

	virtual void Tick(float DeltaTime) override;

	// IInteractInterface ကို အကောင်အထည်ဖော်ခြင်း
	virtual bool CanInteract_Implementation() const override;
	virtual FText GetInteractText_Implementation() const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	// Puzzle ပြီးမြောက်မှု အရေအတွက်ကို တိုးမြှင့်ရန် (Circuit Puzzle ပြီးသွားချိန် ခေါ်ယူရန်)
	UFUNCTION(BlueprintCallable, Category = "PuzzleDoor")
	void AddSolvedPuzzleCount(int32 Amount = 1);

	// ပြင်ပမှ တံခါးကို တိုက်ရိုက်ဖွင့်ရန်
	UFUNCTION(BlueprintCallable, Category = "PuzzleDoor")
	void OpenDoor();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* DoorMeshComp;

	// ဖြေရှင်းရန် လိုအပ်သော Puzzle / Switch အရေအတွက် (၀ ဖြစ်ပါက အရေအတွက် သတ်မှတ်ချက် မရှိပါ)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor")
	int32 RequiredPuzzleCount = 1;

	// လက်ရှိ ဖြေရှင်းပြီးသော Puzzle / Switch အရေအတွက်
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PuzzleDoor")
	int32 CurrentSolvedPuzzleCount = 0;

	// ပူးတွဲလိုအပ်သော Item ID (မလိုအပ်ပါက NAME_None ထားပါ)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor")
	FName RequiredItemId = NAME_None;

	// တံခါးပွင့်ချိန် ပြသမည့် Camera Actor
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door Settings")
	AActor* TargetCamera = nullptr;

	// Camera ကို ဆက်လက်ပြသထားမည့် ကြာချိန် (စက္ကန့်)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door Settings")
	float CameraHoldTime = 3.0f;

	// တံခါးပွင့်သွားချိန် ရွေ့လျားမည့် Relative Location (ဆွဲဖွင့်/တွန်းဖွင့်ရန်)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor|Motion")
	FVector OpenOffset = FVector(0.0f, 150.0f, 0.0f);

	// တံခါးပွင့်သွားချိန် လှည့်မည့် Relative Rotation (ပတ္တာလှည့်ဖွင့်ရန်)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor|Motion")
	FRotator OpenRotationOffset = FRotator(0.0f, 90.0f, 0.0f);

	// လှည့်ဖွင့်ခြင်းကို သုံးမလား၊ ရွေ့ဖွင့်ခြင်းကို သုံးမလား
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor|Motion")
	bool bUseRotationToOpen = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor|Motion")
	float OpenSpeed = 3.0f;

	// HUD တွင် ပြသမည့် စာသားများ
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor|UI")
	FText InteractPromptText = FText::FromString(TEXT("扉を開ける"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor|UI")
	FString LockedMessage = TEXT("まだ謎が解けていない！条件を満たそう");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor|UI")
	FString OpenedMessage = TEXT("扉が開いた！先へ進もう");

private:
	bool bIsUnlocked = false;
	bool bIsOpened = false;

	FVector ClosedLocation = FVector::ZeroVector;
	FVector TargetLocation = FVector::ZeroVector;

	FRotator ClosedRotation = FRotator::ZeroRotator;
	FRotator TargetRotation = FRotator::ZeroRotator;

	bool ArePuzzleConditionsMet(const class ANLA_UE_ProjectCharacter* PlayerChar) const;
	void ShowHUDMessage(AActor* Interactor, const FString& Message, float Duration = 2.5f) const;
	void ShowCamera();
};
