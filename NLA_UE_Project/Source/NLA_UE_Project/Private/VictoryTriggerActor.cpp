// Copyright Epic Games, Inc. All Rights Reserved.

#include "VictoryTriggerActor.h"
#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "NLA_UE_ProjectCharacter.h"

AVictoryTriggerActor::AVictoryTriggerActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	VictoryBox = CreateDefaultSubobject<UBoxComponent>(TEXT("VictoryBox"));
	VictoryBox->SetupAttachment(SceneRoot);
	VictoryBox->SetBoxExtent(FVector(160.0f, 160.0f, 160.0f));
	VictoryBox->SetCollisionProfileName(TEXT("Trigger"));
	VictoryBox->SetGenerateOverlapEvents(true);

	// ကြမ်းပြင်ပေါ်တွင် ထွက်ပေါက်ဧရိယာကို ရှင်းလင်းစွာ မြင်ရစေရန် Cylinder Marker
	ZoneMarkerMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ZoneMarkerMesh"));
	ZoneMarkerMesh->SetupAttachment(SceneRoot);
	ZoneMarkerMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 5.0f));
	ZoneMarkerMesh->SetRelativeScale3D(FVector(2.5f, 2.5f, 0.1f));
	ZoneMarkerMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMeshAsset.Succeeded())
	{
		ZoneMarkerMesh->SetStaticMesh(CylinderMeshAsset.Object);
	}

	// ထွက်ပေါက်နေရာကို အလင်းဖြင့် ညွှန်ပြရန် Point Light
	ZoneBeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ZoneBeaconLight"));
	ZoneBeaconLight->SetupAttachment(SceneRoot);
	ZoneBeaconLight->SetRelativeLocation(FVector(0.0f, 0.0f, 220.0f));
	ZoneBeaconLight->SetIntensity(8000.0f);
	ZoneBeaconLight->SetAttenuationRadius(900.0f);
	ZoneBeaconLight->SetLightColor(FLinearColor(0.1f, 1.0f, 0.4f));
}

void AVictoryTriggerActor::BeginPlay()
{
	Super::BeginPlay();

	bTriggered = false;

	if (ZoneMarkerMesh)
	{
		ZoneMarkerMesh->SetVisibility(bShowZoneVisual, true);
	}

	if (ZoneBeaconLight)
	{
		ZoneBeaconLight->SetVisibility(bShowZoneVisual, true);
	}

	if (VictoryBox)
	{
		VictoryBox->OnComponentBeginOverlap.AddDynamic(this, &AVictoryTriggerActor::OnVictoryBoxBeginOverlap);
	}
}

void AVictoryTriggerActor::OnVictoryBoxBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	if (bTriggered || !OtherActor || OtherActor == this)
	{
		return;
	}

	ANLA_UE_ProjectCharacter* PlayerChar = Cast<ANLA_UE_ProjectCharacter>(OtherActor);
	if (!PlayerChar)
	{
		if (const APawn* Pawn = Cast<APawn>(OtherActor))
		{
			PlayerChar = Cast<ANLA_UE_ProjectCharacter>(Pawn->GetController() ? Pawn->GetController()->GetPawn() : nullptr);
		}
	}

	if (!PlayerChar)
	{
		return;
	}

	// အချိန်ကုန်သွားပြီးသား (သို့မဟုတ် Escape ပြီးသွားပြီးသား) ဖြစ်ပါက Victory မဖြစ်စေပါ
	if (PlayerChar->IsEscapeEnded() || (PlayerChar->IsEscapeTimerEnabled() && PlayerChar->GetRemainingEscapeTime() <= 0.0f))
	{
		return;
	}

	bTriggered = true;

	const FString FinalMessage = BuildVictoryMessage(PlayerChar);
	PlayerChar->TriggerEscapeVictory(FinalMessage, BannerDuration, bDisableInputOnVictory);

	if (!NextLevelName.IsNone())
	{
		if (NextLevelDelay <= 0.0f)
		{
			OpenNextLevel();
		}
		else if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				NextLevelTimerHandle,
				this,
				&AVictoryTriggerActor::OpenNextLevel,
				NextLevelDelay,
				false
			);
		}
	}
}

FString AVictoryTriggerActor::BuildVictoryMessage(const ANLA_UE_ProjectCharacter* PlayerChar) const
{
	if (!bShowRemainingTimeInMessage || !PlayerChar || !PlayerChar->IsEscapeTimerEnabled())
	{
		return VictoryBaseMessage;
	}

	const int32 TotalSeconds = FMath::Max(0, FMath::CeilToInt(PlayerChar->GetRemainingEscapeTime()));
	const int32 Minutes = TotalSeconds / 60;
	const int32 Seconds = TotalSeconds % 60;

	return FString::Printf(TEXT("%s (残り %02d:%02d)"), *VictoryBaseMessage, Minutes, Seconds);
}

void AVictoryTriggerActor::OpenNextLevel()
{
	if (!NextLevelName.IsNone())
	{
		UGameplayStatics::OpenLevel(this, NextLevelName);
	}
}
