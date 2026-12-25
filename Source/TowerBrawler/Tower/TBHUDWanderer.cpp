// Tower Brawler – wędrowiec (świat + rozmowa), nowy ekran śmierci z napisem 3D.
#include "TBHUD.h"

#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"

namespace
{
	FLinearColor WandRgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}
}

void ATBHUD::DrawWanderer()
{
	if (!Game->HasWanderer())
	{
		return;
	}
	const float Top = Game->GetWandererFloor() * Game->FloorSpacing;
	if (FMath::Abs(Top - CameraHeight) > ATBTowerGame::ViewHalfHeight + 300.f)
	{
		return;
	}
	const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Game->GetWandererAngle());
	const float Facing = FMath::Cos(Phi);
	if (Facing < 0.15f)
	{
		return;
	}
	const float Fade = Game->GetWandererFade();
	const FVector2D Feet = Project(Game->GetWalkRadius() + 8.f, Phi, Top);
	const bool bAlt = FMath::Fmod(Time, 1.4f) < 0.7f;
	const FVector2D Size = FVector2D(230.f, 230.f) * Scale;
	// mgiełka i blask latarni
	DrawSprite(Art(TEXT("fx_glow")), Feet - FVector2D(0.f, 100.f * Scale), FVector2D(340.f, 340.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
		WandRgb(140, 90, 255, 0.3f * Fade * Facing), SE_BLEND_Additive);
	const FVector2D Lantern = Feet + FVector2D(-Size.X * (0.5f - 11.f / 64.f), -Size.Y * (1.f - 29.f / 64.f));
	DrawSprite(Art(TEXT("fx_glow")), Lantern, FVector2D(150.f, 150.f) * (0.9f + 0.1f * FMath::Sin(Time * 9.f)) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
		WandRgb(255, 200, 90, 0.6f * Fade * Facing), SE_BLEND_Additive);
	DrawSprite(Art(bAlt ? TEXT("npc_wanderer_0") : TEXT("npc_wanderer_1")), Feet, Size, FVector2D(0.5f, 62.f / 64.f), false, 0.f,
		FLinearColor(0.55f + 0.45f * Facing, 0.55f + 0.45f * Facing, 0.55f + 0.45f * Facing, Fade));
	if (Fade < 1.f)
	{
		DrawSprite(Art(TEXT("fx_mist")), Feet - FVector2D(0.f, 80.f * Scale), FVector2D(300.f, 200.f) * Scale, FVector2D(0.5f, 0.5f), false, Time * 20.f,
			FLinearColor(0.7f, 0.6f, 1.f, (1.f - Fade) * 0.8f));
	}
	if (!Game->IsWanderQuestActive())
	{
		const float Bob = FMath::Sin(Time * 4.f) * 8.f * Scale;
		DrawPixelText3D(TEXT("?"), Feet.X, Feet.Y - 300.f * Scale + Bob, 2.2f * Scale * TextMul, WandRgb(255, 240, 120, Fade), WandRgb(255, 170, 40, Fade), WandRgb(140, 70, 20, Fade), 4);
	}
	DrawTextShadowed(TEXT("Tajemniczy wędrowiec"), Feet.X, Feet.Y - 245.f * Scale, 0.8f, WandRgb(200, 170, 255, Fade * Facing), true);
	if (Game->GetNearbyNpc() == 9 && !Game->IsMenuOpen())
	{
		DrawTextShadowed(TEXT("[E] Porozmawiaj"), Feet.X, Feet.Y - 245.f * Scale + TextHeight(0.8f) + FMath::Sin(RealTime * 5.f) * 4.f * Scale, 0.85f,
			WandRgb(255, 255, 200, Facing), true);
	}
}

void ATBHUD::DrawWandererMenu()
{
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("TAJEMNICZY WĘDROWIEC"), PX, PY, PW, PH, 1300.f, 760.f);
	const FVector2D Portrait(PX + 230.f * Scale, PY + PH - 90.f * Scale);
	DrawSprite(Art(TEXT("fx_glow")), Portrait - FVector2D(0.f, 230.f * Scale), FVector2D(520.f, 520.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, WandRgb(130, 80, 255, 0.35f),
		SE_BLEND_Additive);
	DrawSprite(Art(FMath::Fmod(RealTime, 1.4f) < 0.7f ? TEXT("npc_wanderer_0") : TEXT("npc_wanderer_1")), Portrait, FVector2D(440.f, 440.f) * Scale, FVector2D(0.5f, 62.f / 64.f));

	const float RX = PX + 470.f * Scale;
	const float RW = PX + PW - 50.f * Scale - RX;
	float Y = PY + 120.f * Scale;
	Y += DrawWrapped(FString::Printf(TEXT("\"%s\""), *Game->GetWandererLine()), RX + RW * 0.5f, Y, RW, 0.85f, WandRgb(220, 205, 255)) + 24.f * Scale;

	// karta zlecenia
	const float BoxH = 230.f * Scale + TextHeight(1.f);
	DrawRectColor(RX, Y, RW, BoxH, WandRgb(60, 44, 30), WandRgb(40, 28, 18));
	DrawFrame(RX, Y, RW, BoxH, 4.f * Scale, WandRgb(200, 150, 80));
	DrawFrame(RX + 8.f * Scale, Y + 8.f * Scale, RW - 16.f * Scale, BoxH - 16.f * Scale, 2.f * Scale, WandRgb(120, 84, 44));
	float BY = Y + 20.f * Scale;
	DrawPixelText3D(TEXT("ZLECENIE"), RX + RW * 0.5f, BY, 1.3f * Scale * TextMul, WandRgb(255, 230, 150), WandRgb(240, 170, 70), WandRgb(110, 60, 20), 3);
	BY += TextHeight(1.3f) + 6.f * Scale;
	BY += DrawWrapped(Game->GetWandererQuestText(), RX + RW * 0.5f, BY, RW - 60.f * Scale, 1.f, WandRgb(255, 250, 235)) + 8.f * Scale;
	DrawTextShadowed(FString::Printf(TEXT("Nagroda: %s"), *Game->GetWandererRewardText()), RX + RW * 0.5f, BY, 0.9f, WandRgb(255, 215, 90), true);
	Y += BoxH + 30.f * Scale;

	const float BH = (52.f + 12.f * TextMul) * Scale;
	if (Game->IsWanderQuestActive())
	{
		DrawTextShadowed(TEXT("Masz już moje zlecenie. Wróć do wspinaczki."), RX + RW * 0.5f, Y, 0.9f, WandRgb(200, 190, 230), true);
		return;
	}
	MenuButton(TEXT("PRZYJMIJ"), RX, Y, (RW - 20.f * Scale) * 0.5f, BH, ETBUiAction::WandererAction, 0, WandRgb(70, 160, 80));
	MenuButton(TEXT("ODMÓW"), RX + (RW + 20.f * Scale) * 0.5f, Y, (RW - 20.f * Scale) * 0.5f, BH, ETBUiAction::WandererAction, 1, WandRgb(150, 60, 60));
	DrawTextShadowed(TEXT("Po rozmowie wędrowiec znika. Zlecenie widać w panelu w lewym górnym rogu."), RX + RW * 0.5f, Y + BH + 16.f * Scale, 0.65f, WandRgb(180, 170, 210), true);
}
