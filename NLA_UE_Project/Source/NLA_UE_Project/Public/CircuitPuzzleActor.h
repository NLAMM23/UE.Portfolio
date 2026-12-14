// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractInterface.h"
#include "PuzzleDoorActor.h"
#include "CircuitPuzzleActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ECircuitTileType : uint8
{
	Straight UMETA(DisplayName = "Straight (2-Way Opposite)"),
	Corner   UMETA(DisplayName = "Corner (2-Way Adjacent)")
};

USTRUCT(BlueprintType)
struct FCircuitTile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	ECircuitTileType TileType = ECircuitTileType::Straight;

	// 0 = 0 deg, 1 = 90 deg, 2 = 180 deg, 3 = 270 deg
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit", meta = (ClampMin = "0", ClampMax = "3"))
	int32 RotationSteps = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit")
	bool bLocked = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Circuit")
	bool bPowered = false;

	// Open directions after RotationSteps: [0]=Up, [1]=Right, [2]=Down, [3]=Left
	void GetOpenDirections(bool bOutDirs[4]) const
	{
		bool BaseDirs[4] = { false, false, false, false };

		if (TileType == ECircuitTileType::Straight)
		{
			// 0 step: Up & Down open
			BaseDirs[0] = true;
			BaseDirs[2] = true;
		}
		else // Corner
		{
			// 0 step: Up & Right open
			BaseDirs[0] = true;
			BaseDirs[1] = true;
		}

		const int32 Shift = ((RotationSteps % 4) + 4) % 4;
		for (int32 Dir = 0; Dir < 4; ++Dir)
		{
			const int32 RotatedDir = (Dir + Shift) % 4;
			bOutDirs[RotatedDir] = BaseDirs[Dir];
		}
	}
};

UCLASS()
class NLA_UE_PROJECT_API ACircuitPuzzleActor : public AActor, public IInteractInterface
{
	GENERATED_BODY()

public:
	ACircuitPuzzleActor();

	// IInteractInterface
	virtual bool CanInteract_Implementation() const override;
	virtual FText GetInteractText_Implementation() const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	// Puzzle controls called by Character
	void MoveSelection(int32 DeltaRow, int32 DeltaCol);
	void RotateSelectedTile();

	UFUNCTION(BlueprintPure, Category = "Circuit")
	bool IsSolved() const { return bIsSolved; }

	UFUNCTION(BlueprintPure, Category = "Circuit")
	int32 GetGridSize() const { return GridSize; }

	UFUNCTION(BlueprintPure, Category = "Circuit")
	int32 GetSelectedIndex() const { return SelectedRow * GridSize + SelectedCol; }

	UFUNCTION(BlueprintPure, Category = "Circuit")
	int32 GetStartTileIndex() const { return StartTileIndex; }

	UFUNCTION(BlueprintPure, Category = "Circuit")
	int32 GetEndTileIndex() const { return EndTileIndex; }

	const TArray<FCircuitTile>& GetTiles() const { return Tiles; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* PanelMeshComp;

	// Fixed 3x3 grid (9 tiles). 9 ခု ထည့်ထားရင် ဒီ layout ကို သုံးမယ်၊ မထည့်ရင် Default (ရောထားတဲ့) layout ကို သုံးမယ်
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit|Setup")
	TArray<FCircuitTile> InitialTiles;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit|Setup")
	int32 StartTileIndex = 3; // Left-middle of 3x3

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit|Setup")
	int32 EndTileIndex = 5;   // Right-middle of 3x3

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit|Target")
	APuzzleDoorActor* TargetDoor = nullptr;

	// When true, solving also calls TargetDoor->OpenDoor() directly
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit|Target")
	bool bOpenTargetDoorImmediately = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit|UI")
	FText InteractPromptText = FText::FromString(TEXT("回路パネルを操作"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Circuit|UI")
	FString SolvedBannerMessage = TEXT("回路が繋がった！扉のロックが解除された");

private:
	static constexpr int32 GridSize = 3;

	UPROPERTY(VisibleAnywhere, Category = "Circuit|Runtime")
	TArray<FCircuitTile> Tiles;

	int32 SelectedRow = 1;
	int32 SelectedCol = 1;
	bool bIsSolved = false;
	TWeakObjectPtr<class ANLA_UE_ProjectCharacter> CurrentUser;

	void InitializeDefaultTiles();

	// bAllowSolve = false ဆိုရင် Power အရောင်ပဲ တွက်မယ်၊ Solved မလုပ်ဘူး
	void EvaluateCircuitPath(bool bAllowSolve = true);

	void OnPuzzleSolved();
	void NotifyHUD(const FString& Message, float Duration = 2.5f) const;
};