// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AEscapeExitActor.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class NLA_UE_PROJECT_API AEscapeExitActor : public AActor
{
	GENERATED_BODY()

public:
	AEscapeExitActor();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* ExitMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* EscapeZoneComp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape")
	FName RequiredItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape")
	FText EscapeClearMessage = FText::FromString(TEXT("脱出成功！"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape")
	FText MissingItemMessage = FText::FromString(TEXT("鍵となるアイテムが足りない！"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape")
	float RestartDelaySeconds = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Escape")
	FName NextLevelName = NAME_None;

	UFUNCTION()
	void OnEscapeZoneOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

private:
	bool bHasEscaped = false;
	FTimerHandle TransitionTimerHandle;

	void CompleteEscape(class ANLA_UE_ProjectCharacter* PlayerCharacter);
	void HandlePostEscapeTransition();
};