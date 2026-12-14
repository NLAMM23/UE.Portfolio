// Copyright Epic Games, Inc. All Rights Reserved.

#include "CircuitPuzzleActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/StaticMesh.h"
#include "PuzzleDoorActor.h"
#include "NLA_UE_ProjectCharacter.h"
#include "InteractHUD.h"

ACircuitPuzzleActor::ACircuitPuzzleActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	PanelMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PanelMeshComp"));
	PanelMeshComp->SetupAttachment(SceneRoot);

	// Default mesh (Details panel မှာ နောက်မှ လဲလို့ရတယ်)
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		PanelMeshComp->SetStaticMesh(CubeMesh.Object);
		PanelMeshComp->SetRelativeScale3D(FVector(0.15f, 0.15f, 1.0f));
	}

	// Line trace (Visibility) မိအောင် Collision သတ်မှတ်
	PanelMeshComp->SetCollisionProfileName(TEXT("BlockAll"));
	PanelMeshComp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	InitializeDefaultTiles();
}

void ACircuitPuzzleActor::InitializeDefaultTiles()
{
	Tiles.SetNum(GridSize * GridSize);

	// Default 3x3 layout (0..8) - ရောထားတဲ့ အနေအထား (စစချင်း မပြီးသေးပါ)
	// Row 0: [0] Corner  [1] Straight [2] Corner
	// Row 1: [3] Straight[4] Corner   [5] Straight
	// Row 2: [6] Corner  [7] Straight [8] Corner
	//
	// အဖြေ (Top path)   : 3(rot0) -> 0(rot1) -> 1(rot1) -> 2(rot2) -> 5(rot0)
	// အဖြေ (Bottom path): 3(rot0) -> 6(rot0) -> 7(rot1) -> 8(rot3) -> 5(rot0)
	Tiles[0].TileType = ECircuitTileType::Corner;   Tiles[0].RotationSteps = 0;
	Tiles[1].TileType = ECircuitTileType::Straight; Tiles[1].RotationSteps = 0;
	Tiles[2].TileType = ECircuitTileType::Corner;   Tiles[2].RotationSteps = 0;

	Tiles[3].TileType = ECircuitTileType::Straight; Tiles[3].RotationSteps = 1; // Start (Left-Mid)
	Tiles[4].TileType = ECircuitTileType::Corner;   Tiles[4].RotationSteps = 0; // Center
	Tiles[5].TileType = ECircuitTileType::Straight; Tiles[5].RotationSteps = 1; // End (Right-Mid)

	Tiles[6].TileType = ECircuitTileType::Corner;   Tiles[6].RotationSteps = 2;
	Tiles[7].TileType = ECircuitTileType::Straight; Tiles[7].RotationSteps = 0;
	Tiles[8].TileType = ECircuitTileType::Corner;   Tiles[8].RotationSteps = 0;
}

void ACircuitPuzzleActor::BeginPlay()
{
	Super::BeginPlay();

	bIsSolved = false;

	// Level ထဲမှာ သိမ်းထားတဲ့ Tiles အဟောင်းကို အမြဲ အစားထိုးမယ်
	if (InitialTiles.Num() == GridSize * GridSize)
	{
		Tiles = InitialTiles;
	}
	else
	{
		InitializeDefaultTiles();
	}

	SelectedRow = FMath::Clamp(SelectedRow, 0, GridSize - 1);
	SelectedCol = FMath::Clamp(SelectedCol, 0, GridSize - 1);
	StartTileIndex = FMath::Clamp(StartTileIndex, 0, GridSize * GridSize - 1);
	EndTileIndex = FMath::Clamp(EndTileIndex, 0, GridSize * GridSize - 1);

	// Power အရောင်ပဲ တွက်မယ်၊ ဂိမ်းစစချင်း Solved မလုပ်ဘူး
	EvaluateCircuitPath(false);
}

bool ACircuitPuzzleActor::CanInteract_Implementation() const
{
	return !bIsSolved;
}

FText ACircuitPuzzleActor::GetInteractText_Implementation() const
{
	return InteractPromptText;
}

void ACircuitPuzzleActor::Interact_Implementation(AActor* Interactor)
{
	if (bIsSolved)
	{
		return;
	}

	ANLA_UE_ProjectCharacter* PlayerChar = Cast<ANLA_UE_ProjectCharacter>(Interactor);
	if (!PlayerChar)
	{
		return;
	}

	CurrentUser = PlayerChar;
	PlayerChar->OpenCircuitPuzzle(this);

	// Puzzle ဖွင့်ရုံနဲ့ မပြီးစေရန် (လှည့်မှသာ ပြီးမယ်)
	EvaluateCircuitPath(false);
}

void ACircuitPuzzleActor::MoveSelection(int32 DeltaRow, int32 DeltaCol)
{
	if (bIsSolved)
	{
		return;
	}

	SelectedRow = (SelectedRow + DeltaRow + GridSize) % GridSize;
	SelectedCol = (SelectedCol + DeltaCol + GridSize) % GridSize;
}

void ACircuitPuzzleActor::RotateSelectedTile()
{
	if (bIsSolved)
	{
		return;
	}

	const int32 Index = GetSelectedIndex();
	if (!Tiles.IsValidIndex(Index) || Tiles[Index].bLocked)
	{
		return;
	}

	Tiles[Index].RotationSteps = (Tiles[Index].RotationSteps + 1) % 4;
	EvaluateCircuitPath(true);
}

void ACircuitPuzzleActor::EvaluateCircuitPath(bool bAllowSolve)
{
	const int32 TotalCount = GridSize * GridSize;
	if (Tiles.Num() != TotalCount)
	{
		return;
	}

	for (FCircuitTile& Tile : Tiles)
	{
		Tile.bPowered = false;
	}

	TArray<bool> Visited;
	Visited.Init(false, TotalCount);

	TArray<int32> Queue;
	Tiles[StartTileIndex].bPowered = true;
	Visited[StartTileIndex] = true;
	Queue.Add(StartTileIndex);

	// Direction deltas: [0]=Up (-Row), [1]=Right (+Col), [2]=Down (+Row), [3]=Left (-Col)
	const int32 DRow[4] = { -1, 0, 1, 0 };
	const int32 DCol[4] = { 0, 1, 0, -1 };
	const int32 OppositeDir[4] = { 2, 3, 0, 1 };

	int32 Head = 0;
	while (Head < Queue.Num())
	{
		const int32 CurrentIdx = Queue[Head++];
		const int32 Row = CurrentIdx / GridSize;
		const int32 Col = CurrentIdx % GridSize;

		bool CurrentOpen[4] = { false, false, false, false };
		Tiles[CurrentIdx].GetOpenDirections(CurrentOpen);

		for (int32 Dir = 0; Dir < 4; ++Dir)
		{
			if (!CurrentOpen[Dir])
			{
				continue;
			}

			const int32 NextRow = Row + DRow[Dir];
			const int32 NextCol = Col + DCol[Dir];
			if (NextRow < 0 || NextRow >= GridSize || NextCol < 0 || NextCol >= GridSize)
			{
				continue;
			}

			const int32 NextIdx = NextRow * GridSize + NextCol;
			if (Visited[NextIdx])
			{
				continue;
			}

			bool NextOpen[4] = { false, false, false, false };
			Tiles[NextIdx].GetOpenDirections(NextOpen);

			// Both sides must be open to connect
			if (NextOpen[OppositeDir[Dir]])
			{
				Visited[NextIdx] = true;
				Tiles[NextIdx].bPowered = true;
				Queue.Add(NextIdx);
			}
		}
	}

	if (bAllowSolve && !bIsSolved && Tiles.IsValidIndex(EndTileIndex) && Tiles[EndTileIndex].bPowered)
	{
		OnPuzzleSolved();
	}
}

void ACircuitPuzzleActor::OnPuzzleSolved()
{
	bIsSolved = true;

	if (TargetDoor)
	{
		TargetDoor->AddSolvedPuzzleCount(1);
		if (bOpenTargetDoorImmediately)
		{
			TargetDoor->OpenDoor();
		}
	}

	NotifyHUD(SolvedBannerMessage, 3.0f);

	if (CurrentUser.IsValid())
	{
		CurrentUser->CloseCircuitPuzzle();
	}
}

void ACircuitPuzzleActor::NotifyHUD(const FString& Message, float Duration) const
{
	const APawn* Pawn = CurrentUser.Get();
	const APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC)
	{
		return;
	}

	if (AInteractHUD* HUD = Cast<AInteractHUD>(PC->GetHUD()))
	{
		HUD->ShowBannerMessage(Message, Duration);
	}
}