#include "InteractHUD.h"
#include "NLA_UE_ProjectCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

void AInteractHUD::ShowBannerMessage(const FString& InMessage, float Duration)
{
	// ပြသမည့် စာသားနှင့် ကြာချိန်ကို သိမ်းဆည်းသည်
	ActiveBannerMessage = InMessage;
	BannerRemainingTime = Duration;
}

void AInteractHUD::DrawHUD()
{
	Super::DrawHUD();

	// Canvas မရှိသေးပါက ဘာမှမရေးဆွဲဘဲ ပြန်ထွက်သည်
	if (!Canvas)
	{
		return;
	}

	// Banner Message ကျန်ရှိချိန်ကို လျှော့ချပြီး 0.0f ရောက်လျှင် အလိုအလျောက် ဖျက်ပစ်သည်
	const float DeltaSeconds = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.0f;
	if (BannerRemainingTime > 0.0f)
	{
		BannerRemainingTime -= DeltaSeconds;
		if (BannerRemainingTime <= 0.0f)
		{
			BannerRemainingTime = 0.0f;
			ActiveBannerMessage.Empty();
		}
	}

	// မျက်နှာပြင် အလယ်ဗဟို ကိုဩဒိနိတ်များ
	const float CenterX = Canvas->SizeX * 0.5f;
	const float CenterY = Canvas->SizeY * 0.5f;

	// မျက်နှာပြင် အလယ်တွင် Crosshair အသေးလေး ရေးဆွဲသည်
	DrawRect(FLinearColor::White, CenterX - 2.f, CenterY - 2.f, 4.f, 4.f);

	// Banner Message ရှိနေလျှင် မျက်နှာပြင် အလယ်အပေါ်ပိုင်းတွင် ရေးဆွဲပြသည်
	if (!ActiveBannerMessage.IsEmpty() && BannerRemainingTime > 0.0f)
	{
		UFont* Font = GEngine->GetMediumFont();
		const float BannerScale = 2.0f;

		float BannerW = 0.f;
		float BannerH = 0.f;
		GetTextSize(ActiveBannerMessage, BannerW, BannerH, Font, BannerScale);

		const float PadX = 28.f;
		const float PadY = 14.f;
		const float BoxW = BannerW + PadX * 2.f;
		const float BoxH = BannerH + PadY * 2.f;
		const float BoxX = CenterX - BoxW * 0.5f;
		const float BoxY = CenterY - 140.f;

		// နောက်ခံ Box နှင့် Banner စာသား ရေးဆွဲခြင်း
		DrawRect(FLinearColor(0.05f, 0.05f, 0.05f, 0.75f), BoxX, BoxY, BoxW, BoxH);
		DrawText(ActiveBannerMessage, FLinearColor::Yellow, BoxX + PadX, BoxY + PadY, Font, BannerScale);
	}

	// Player Character က Interact လုပ်နိုင်သော Object ကို ကြည့်နေခြင်း ရှိမရှိ စစ်ဆေးသည်
	const ANLA_UE_ProjectCharacter* PlayerChar = Cast<ANLA_UE_ProjectCharacter>(GetOwningPawn());
	if (!PlayerChar || !PlayerChar->HasFocusedInteractable())
	{
		return;
	}

	// "Action|Key" ပုံစံ ဖြစ်ပါက အပေါ်တွင် Action ("Pick Up") နှင့် အောက်ခြေတွင် Key ("[Q]") နှစ်ထပ် ခွဲပြမည်
	const FString RawText = PlayerChar->GetFocusedInteractText().ToString();
	FString TopText;
	FString BottomText;
	const bool bHasTwoLines = RawText.Split(TEXT("|"), &TopText, &BottomText);

	UFont* Font = GEngine->GetMediumFont();
	const float PadX = 24.f;
	const float PadY = 12.f;
	const float LineSpacing = 6.f;

	if (bHasTwoLines)
	{
		const FString KeyDisplay = FString::Printf(TEXT("[%s]"), *BottomText);
		const float TopScale = 1.6f;
		const float BottomScale = 1.3f;

		float TopW = 0.f, TopH = 0.f;
		float BotW = 0.f, BotH = 0.f;
		GetTextSize(TopText, TopW, TopH, Font, TopScale);
		GetTextSize(KeyDisplay, BotW, BotH, Font, BottomScale);

		const float MaxTextW = FMath::Max(TopW, BotW);
		const float TotalTextH = TopH + LineSpacing + BotH;

		const float BoxW = MaxTextW + PadX * 2.f;
		const float BoxH = TotalTextH + PadY * 2.f;
		const float BoxX = CenterX - BoxW * 0.5f;
		const float BoxY = CenterY + 80.f;

		// နောက်ခံ Box ရေးဆွဲခြင်း
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.65f), BoxX, BoxY, BoxW, BoxH);

		// အပေါ်စာကြောင်း ("Pick Up") ကို အလယ်ဗဟိုညှိ၍ ရေးဆွဲခြင်း
		const float TopX = BoxX + (BoxW - TopW) * 0.5f;
		const float TopY = BoxY + PadY;
		DrawText(TopText, FLinearColor::White, TopX, TopY, Font, TopScale);

		// အောက်ခြေစာကြောင်း ("[Q]") ကို အလယ်ဗဟိုညှိ၍ ရေးဆွဲခြင်း
		const float BotX = BoxX + (BoxW - BotW) * 0.5f;
		const float BotY = TopY + TopH + LineSpacing;
		DrawText(KeyDisplay, FLinearColor::Yellow, BotX, BotY, Font, BottomScale);
	}
	else
	{
		// သာမန် Single-line Interact Prompt ("[E] Activate" စသည်)
		const FString PromptText = FString::Printf(TEXT("[E]  %s"), *RawText);
		const float TextScale = 1.5f;

		float TextW = 0.f, TextH = 0.f;
		GetTextSize(PromptText, TextW, TextH, Font, TextScale);

		const float BoxW = TextW + PadX * 2.f;
		const float BoxH = TextH + PadY * 2.f;
		const float BoxX = CenterX - BoxW * 0.5f;
		const float BoxY = CenterY + 80.f;

		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), BoxX, BoxY, BoxW, BoxH);
		DrawText(PromptText, FLinearColor::White, BoxX + PadX, BoxY + PadY, Font, TextScale);
	}
}