// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "NLA_UE_ProjectCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/** First-person Character Class (Pure C++ Portfolio) */
UCLASS(abstract)
class NLA_UE_PROJECT_API ANLA_UE_ProjectCharacter : public ACharacter
{
	GENERATED_BODY()

	// ကစားသူကိုယ်တိုင် မြင်ရသော First-person Mesh
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	// First-person Camera Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

protected:

	// ခုန်ရန် Input Action
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* JumpAction;

	// ရွေ့လျားရန် Input Action
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MoveAction;

	// ကြည့်ရန် Input Action
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* LookAction;

	// Mouse ဖြင့် ကြည့်ရန် Input Action
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MouseLookAction;

	// Physics ပစ္စည်းကိုင်ဆောင်ရန် Input Action
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* GrabAction;

	// Physics ပစ္စည်းများ ကိုင်ဆောင်ရန် Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Physics")
	UPhysicsHandleComponent* PhysicsHandleComp;

public:
	ANLA_UE_ProjectCharacter();

	// Frame တိုင်း Focus Trace နှင့် ကိုင်ထားသော Physics Object နေရာကို Update လုပ်ရန်
	virtual void Tick(float DeltaTime) override;

	// လက်ရှိ Focus မိနေသော Interactable Object ရှိမရှိ စစ်ဆေးရန်
	bool HasFocusedInteractable() const { return FocusedActor.IsValid(); }

	// HUD တွင် ပြသမည့် Focus စာသားကို ပြန်ပေးရန်
	FText GetFocusedInteractText() const { return FocusedText; }

	// Inventory ထဲသို့ Item ID ထည့်သွင်းရန်
	void AddToInventory(FName ItemId);

	// Inventory ထဲတွင် သတ်မှတ် Item ရှိမရှိ စစ်ဆေးရန်
	bool HasItemInInventory(FName ItemId) const;

protected:

	// ရွေ့လျားမှု Input Handler
	void MoveInput(const FInputActionValue& Value);

	// ကြည့်ရှုမှု Input Handler
	void LookInput(const FInputActionValue& Value);

	// Physics Object ကိုင်ရန် / လွှတ်ရန်
	void GrabObject();
	void ReleaseObject();

	// E ခလုတ် နှိပ်သည့်အခါ Interact လုပ်ရန်
	void Interact();

	// Q ခလုတ် နှိပ်သည့်အခါ Pick Up လုပ်ရန်
	void OnPickupKeyPressed();

	// ဂိမ်းစတင်ချိန် Initial Setup နှင့် Banner ပြသရန်
	virtual void BeginPlay() override;

	// Camera ရှေ့သို့ Line Trace ပစ်၍ Interact လုပ်နိုင်သော Object ရှာဖွေရန်
	void UpdateInteractFocus();

	// Interact Line Trace အကွာအဝေး
	UPROPERTY(EditAnywhere, Category = "Interact")
	float InteractDistance = 250.0f;

	// Camera Yaw / Pitch ထည့်သွင်းရန်
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoAim(float Yaw, float Pitch);

	// Character ရှေ့/နောက်/ဘယ်/ညာ ရွေ့လျားရန်
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoMove(float Right, float Forward);

	// ခုန်ခြင်း စတင်ရန် / ရပ်ရန်
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpStart();

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpEnd();

	// Input Action နှင့် Key များကို Bind လုပ်ရန်
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

public:

	// First-person Mesh ရယူရန်
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }

	// First-person Camera ရယူရန်
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

	// Physics Handle Component ရယူရန်
	UPhysicsHandleComponent* GetPhysicsHandleComp() const { return PhysicsHandleComp; }

private:
	// လက်ရှိ Line Trace ဖြင့် Focus မိနေသော Actor
	TWeakObjectPtr<AActor> FocusedActor;

	// Focus မိနေသော Actor ၏ Prompt စာသား
	FText FocusedText;

	// ကောက်ယူထားသော ပစ္စည်းများ၏ Item ID စာရင်း
	UPROPERTY(VisibleAnywhere, Category = "Inventory")
	TArray<FName> InventoryItems;
};