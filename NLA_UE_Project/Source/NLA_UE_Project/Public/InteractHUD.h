// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "InteractHUD.generated.h"

class ANLA_UE_ProjectCharacter;

/**
- Crosshair၊ ခေတ္တပြသမည့် Banner Message နှင့်
- Interact / Pick Up Prompt များကို C++ Canvas ဖြင့် ရေးဆွဲပြသသည့် HUD Class
 */
UCLASS()
class NLA_UE_PROJECT_API AInteractHUD : public AHUD
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "HUD")

	// သတ်မှတ်ထားသော စက္ကန့်အရေအတွက် (Default = 3.0f) ကြာအောင် Banner စာသားပြရန်
	void ShowBannerMessage(const FString& InMessage, float Duration = 3.0f);

	// Frame တိုင်း မျက်နှာပြင်ပေါ်တွင် UI များကို ရေးဆွဲရန် Override လုပ်ထားသော Function
	virtual void DrawHUD() override;

protected:
	void DrawTimerHUD(const ANLA_UE_ProjectCharacter* PlayerChar);
	void DrawCircuitPuzzleHUD(const ANLA_UE_ProjectCharacter* PlayerChar);

private:
	// လက်ရှိ ပြသနေသော Banner စာသား
	FString ActiveBannerMessage;

	// Banner စာသား ပျောက်သွားရန် ကျန်ရှိနေသော အချိန် (စက္ကန့်)
	float BannerRemainingTime = 0.0f;
};