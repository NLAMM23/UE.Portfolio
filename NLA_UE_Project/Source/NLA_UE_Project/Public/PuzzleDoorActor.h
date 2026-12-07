// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractInterface.h"
#include "PuzzleDoorActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class NLA_UE_PROJECT_API APuzzleDoorActor : public AActor, public IInteractInterface
{
	GENERATED_BODY()

public:
	APuzzleDoorActor();

	virtual void Tick(float DeltaTime) override;

	// IInteractInterface 実装
	virtual bool CanInteract_Implementation() const override;
	virtual FText GetInteractText_Implementation() const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	// Puzzle 進捗を増やす（Circuit Puzzle 完了時に呼び出す）
	UFUNCTION(BlueprintCallable, Category = "PuzzleDoor")
	void AddSolvedPuzzleCount(int32 Amount = 1);

	// 外部から直接ドアを開ける
	UFUNCTION(BlueprintCallable, Category = "PuzzleDoor")
	void OpenDoor();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* DoorMeshComp;

	// 解く必要がある Puzzle / Switch の数（0 なら数条件なし）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor")
	int32 RequiredPuzzleCount = 1;

	// 現在の解除済み Puzzle / Switch 数
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PuzzleDoor")
	int32 CurrentSolvedPuzzleCount = 0;

	// 合わせて必要な Item ID（不要なら NAME_None）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor")
	FName RequiredItemId = NAME_None;

	// ドアが開いたときの相対移動量（スライド・押し開き用）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor|Motion")
	FVector OpenOffset = FVector(0.0f, 150.0f, 0.0f);

	// ドアが開いたときの相対回転（蝶番回転用）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor|Motion")
	FRotator OpenRotationOffset = FRotator(0.0f, 90.0f, 0.0f);

	// 回転を使うか、移動を使うか
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor|Motion")
	bool bUseRotationToOpen = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PuzzleDoor|Motion")
	float OpenSpeed = 3.0f;

	// HUD 表示用テキスト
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
};