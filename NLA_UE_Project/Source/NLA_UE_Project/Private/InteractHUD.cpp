// Copyright Epic Games, Inc. All Rights Reserved.

#include "InteractHUD.h"
#include "CircuitPuzzleActor.h"
#include "NLA_UE_ProjectCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"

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

	// Player Character ရယူပြီး ကျန်ရှိနေသော Escape Timer နှင့် Circuit Puzzle HUD ကို ဆွဲပြသည်
	const APlayerController* PC = GetOwningPlayerController();
	const ANLA_UE_ProjectCharacter* PlayerChar = PC
		? Cast<ANLA_UE_ProjectCharacter>(PC->GetPawn())
		: Cast<ANLA_UE_ProjectCharacter>(GetOwningPawn());

	DrawTimerHUD(PlayerChar);
	DrawCircuitPuzzleHUD(PlayerChar);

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

void AInteractHUD::DrawTimerHUD(const ANLA_UE_ProjectCharacter* PlayerChar)
{
	if (!Canvas || !PlayerChar || !PlayerChar->IsEscapeTimerEnabled())
	{
		return;
	}

	const float TimeLeft = FMath::Max(0.0f, PlayerChar->GetRemainingEscapeTime());
	const int32 TotalSeconds = FMath::CeilToInt(TimeLeft);
	const int32 Minutes = TotalSeconds / 60;
	const int32 Seconds = TotalSeconds % 60;

	const FString TimerString = FString::Printf(TEXT("残り時間: %02d:%02d"), Minutes, Seconds);

	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	if (!Font)
	{
		return;
	}

	const float Scale = 1.6f;
	float TextW = 0.f, TextH = 0.f;
	GetTextSize(TimerString, TextW, TextH, Font, Scale);

	const float PadX = 18.f;
	const float PadY = 10.f;
	const float BoxW = TextW + PadX * 2.f;
	const float BoxH = TextH + PadY * 2.f;
	const float BoxX = Canvas->SizeX * 0.5f - BoxW * 0.5f;
	const float BoxY = 24.f;

	// အချိန် ၁၀ စက္ကန့်အောက် ကျန်လျှင် နီရဲသော အရောင်ပြောင်းသည်
	const FLinearColor TimerColor = (TimeLeft <= 10.0f)
		? FLinearColor(1.0f, 0.25f, 0.25f, 1.0f)
		: FLinearColor::White;

	DrawRect(FLinearColor(0.05f, 0.05f, 0.05f, 0.65f), BoxX, BoxY, BoxW, BoxH);
	DrawText(TimerString, TimerColor, BoxX + PadX, BoxY + PadY, Font, Scale);
}

void AInteractHUD::DrawCircuitPuzzleHUD(const ANLA_UE_ProjectCharacter* PlayerChar)
{
	if (!Canvas || !PlayerChar || !PlayerChar->IsInCircuitPuzzle())
	{
		return;
	}

	const ACircuitPuzzleActor* Puzzle = PlayerChar->GetActiveCircuitPuzzle();
	if (!Puzzle)
	{
		return;
	}

	const int32 GridSize = Puzzle->GetGridSize();
	const TArray<FCircuitTile>& Tiles = Puzzle->GetTiles();
	if (GridSize <= 0 || Tiles.Num() != GridSize * GridSize)
	{
		return;
	}

	const float CellSize = 84.0f;
	const float Gap = 8.0f;
	const float TotalGridW = GridSize * CellSize + (GridSize - 1) * Gap;
	const float TotalGridH = GridSize * CellSize + (GridSize - 1) * Gap;

	const float StartX = (Canvas->SizeX - TotalGridW) * 0.5f;
	const float StartY = (Canvas->SizeY - TotalGridH) * 0.5f;

	// Panel backdrop
	DrawRect(FLinearColor(0.03f, 0.03f, 0.05f, 0.85f), StartX - 20.f, StartY - 54.f, TotalGridW + 40.f, TotalGridH + 114.f);

	UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	if (Font)
	{
		DrawText(TEXT("CIRCUIT PANEL"), FLinearColor::Yellow, StartX, StartY - 42.f, Font, 1.3f);
	}

	const int32 SelectedIdx = Puzzle->GetSelectedIndex();
	const int32 StartIdx = Puzzle->GetStartTileIndex();
	const int32 EndIdx = Puzzle->GetEndTileIndex();

	for (int32 Row = 0; Row < GridSize; ++Row)
	{
		for (int32 Col = 0; Col < GridSize; ++Col)
		{
			const int32 Idx = Row * GridSize + Col;
			const float CellX = StartX + Col * (CellSize + Gap);
			const float CellY = StartY + Row * (CellSize + Gap);

			const FLinearColor CellBg = (Idx == SelectedIdx)
				? FLinearColor(0.22f, 0.22f, 0.30f, 1.0f)
				: FLinearColor(0.10f, 0.10f, 0.14f, 1.0f);

			DrawRect(CellBg, CellX, CellY, CellSize, CellSize);

			// Selected highlight border
			if (Idx == SelectedIdx)
			{
				const float T = 3.0f;
				DrawRect(FLinearColor::Yellow, CellX, CellY, CellSize, T);
				DrawRect(FLinearColor::Yellow, CellX, CellY + CellSize - T, CellSize, T);
				DrawRect(FLinearColor::Yellow, CellX, CellY, T, CellSize);
				DrawRect(FLinearColor::Yellow, CellX + CellSize - T, CellY, T, CellSize);
			}

			bool OpenDirs[4] = { false, false, false, false };
			Tiles[Idx].GetOpenDirections(OpenDirs);

			const FLinearColor WireColor = Tiles[Idx].bPowered
				? FLinearColor(1.0f, 0.85f, 0.1f, 1.0f)
				: FLinearColor(0.45f, 0.48f, 0.55f, 1.0f);

			const float CX = CellX + CellSize * 0.5f;
			const float CY = CellY + CellSize * 0.5f;
			const float WireThickness = 8.0f;
			const float HalfWire = WireThickness * 0.5f;
			const float ArmLen = CellSize * 0.42f;

			// Center node
			DrawRect(WireColor, CX - HalfWire, CY - HalfWire, WireThickness, WireThickness);

			// [0]=Up, [1]=Right, [2]=Down, [3]=Left
			if (OpenDirs[0])
			{
				DrawRect(WireColor, CX - HalfWire, CY - ArmLen, WireThickness, ArmLen);
			}
			if (OpenDirs[1])
			{
				DrawRect(WireColor, CX, CY - HalfWire, ArmLen, WireThickness);
			}
			if (OpenDirs[2])
			{
				DrawRect(WireColor, CX - HalfWire, CY, WireThickness, ArmLen);
			}
			if (OpenDirs[3])
			{
				DrawRect(WireColor, CX - ArmLen, CY - HalfWire, ArmLen, WireThickness);
			}

			if (Font)
			{
				if (Idx == StartIdx)
				{
					DrawText(TEXT("IN"), FLinearColor::Green, CellX + 6.f, CellY + 4.f, Font, 0.9f);
				}
				else if (Idx == EndIdx)
				{
					DrawText(TEXT("OUT"), FLinearColor(1.0f, 0.35f, 0.35f, 1.0f), CellX + CellSize - 38.f, CellY + 4.f, Font, 0.9f);
				}
			}
		}
	}

	if (Font)
	{
		DrawText(
			TEXT("[WASD/Arrows] 選択   [E/Enter] 回転   [Tab/ESC] 閉じる"),
			FLinearColor::White,
			StartX,
			StartY + TotalGridH + 14.f,
			Font,
			1.1f
		);
	}
}