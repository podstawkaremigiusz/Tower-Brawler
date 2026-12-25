// Tower Brawler – ekran startowy starego komputera i plansza TY vs BOSS.
#include "TBHUD.h"

#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace
{
	FLinearColor RetroRgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}

	bool bBootShown = false;   // raz na uruchomienie edytora albo gry
}

bool ATBHUD::DrawBoot()
{
	if (bBootShown)
	{
		return false;
	}
	if (BootStart < 0.f)
	{
		BootStart = RealTime;
	}
	const float Age = RealTime - BootStart;
	APlayerController* PC = GetOwningPlayerController();
	const bool bSkip = Age > 0.4f && PC && (PC->WasInputKeyJustPressed(EKeys::AnyKey) || PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::Enter) || PC->WasInputKeyJustPressed(EKeys::LeftMouseButton));
	if (Age > 8.6f || bSkip)
	{
		bBootShown = true;
		PlayUiSound(TEXT("ui_click"));
		return false;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const FLinearColor Ink = RetroRgb(10, 14, 12);
	const FLinearColor Green = RetroRgb(110, 255, 140);
	DrawRectColor(0.f, 0.f, W, H, Ink, Ink);
	struct FBootRow
	{
		const TCHAR* Label;
		const TCHAR* Result;
	};
	static const FBootRow Rows[] = {
		{ TEXT("KAMIONKA-64, wersja 0,19"), TEXT("Sołtys i Synowie, 1987") },
		{ TEXT("Pamięć"), TEXT("640 KB. Każdemu wystarczy.") },
		{ TEXT("Szukam wieży"), TEXT("Jest. Nie prosiliśmy.") },
		{ TEXT("Szukam windy"), TEXT("Brak. Przykro nam.") },
		{ TEXT("Krowa na dachu"), TEXT("OK") },
		{ TEXT("Wychodek"), TEXT("BŁĄD 404") },
		{ TEXT("Kot"), TEXT("Ignoruje polecenia") },
		{ TEXT("Odwaga bohatera"), TEXT("2 z 10") },
		{ TEXT("Kanapka"), TEXT("Zjedzona podczas ładowania") } };
	const int32 Count = static_cast<int32>(UE_ARRAY_COUNT(Rows));
	const float RowH = TextHeight(1.1f) + 16.f * Scale;
	float Y = 130.f * Scale;
	const int32 Line = FMath::Min(Count - 1, FMath::FloorToInt(Age / 0.55f));
	if (Line != BootLine)
	{
		BootLine = Line;
		PlayUiSound(TEXT("talk"));
	}
	for (int32 Index = 0; Index <= Line; ++Index)
	{
		const float Since = Age - Index * 0.55f;
		DrawTextShadowed(FString(TEXT("> ")) + Rows[Index].Label, W * 0.12f, Y, 1.1f, Green, false);
		if (Since > 0.28f)
		{
			DrawTextShadowed(Rows[Index].Result, W * 0.52f, Y, 1.1f, Index == 5 ? RetroRgb(255, 90, 90) : (Index == 0 ? RetroRgb(255, 220, 110) : RetroRgb(210, 255, 220)), false);
		}
		Y += RowH;
	}
	const float Load = FMath::Clamp((Age - Count * 0.55f) / 2.6f, 0.f, 1.f);
	if (Load > 0.f)
	{
		// pasek z kwadratów i kolorowa ramka jak przy wczytywaniu z kasety
		const float BarW = W * 0.76f;
		const float BarY = H - 210.f * Scale;
		const int32 Cells = 32;
		const float Cell = BarW / Cells;
		// zacina się na 99%, bo tak robi każdy pasek
		const float Shown = Load < 0.55f ? Load / 0.55f * 0.99f : (Load < 0.92f ? 0.99f : 1.f);
		for (int32 Index = 0; Index < Cells; ++Index)
		{
			const bool bOn = Index < FMath::FloorToInt(Shown * Cells);
			DrawRectColor(W * 0.12f + Index * Cell, BarY, Cell - 6.f * Scale, 44.f * Scale, bOn ? Green : RetroRgb(30, 60, 40), bOn ? Green : RetroRgb(30, 60, 40));
		}
		DrawTextShadowed(FString::Printf(TEXT("Wczytuję wieżę... %d%%"), FMath::FloorToInt(Shown * 100.f)), W * 0.12f, BarY - TextHeight(1.1f) - 14.f * Scale, 1.1f, RetroRgb(255, 220, 110), false);
		if (Load < 0.55f)
		{
			static const uint8 Tape[6][3] = { { 255, 80, 80 }, { 255, 220, 80 }, { 90, 220, 255 }, { 200, 90, 255 }, { 90, 255, 130 }, { 255, 255, 255 } };
			const float Edge = 34.f * Scale;
			const float Strip = 18.f * Scale;
			for (int32 Index = 0; Index * Strip < H; ++Index)
			{
				const int32 Pick = (Index * 7 + FMath::FloorToInt(RealTime * 24.f) * 5) % 6;
				const FLinearColor Color = RetroRgb(Tape[Pick][0], Tape[Pick][1], Tape[Pick][2]);
				DrawRectColor(0.f, Index * Strip, Edge, Strip, Color, Color);
				DrawRectColor(W - Edge, Index * Strip, Edge, Strip, Color, Color);
			}
		}
	}
	if (FMath::Fmod(RealTime, 0.9f) < 0.55f)
	{
		DrawTextShadowed(TEXT("Dowolny klawisz - pomiń. Nam też się spieszy."), W * 0.5f, H - 90.f * Scale, 0.9f, RetroRgb(130, 190, 145), true);
	}
	return true;
}

void ATBHUD::DrawVersus(float Age, int32 BossType)
{
	struct FFighter
	{
		const TCHAR* Frame;
		float Width;
		float Height;
		const TCHAR* Fact;
	};
	static const FFighter Fighters[TBData::BossCount] = {
		{ TEXT("boss_rat_0"), 375.f, 300.f, TEXT("Hobby: ser. Słaby punkt: też ser.") },
		{ TEXT("boss_golem_0"), 320.f, 320.f, TEXT("Waga: tak.") },
		{ TEXT("boss_witch_0"), 310.f, 310.f, TEXT("Trzy gwiazdki za zupę.") },
		{ TEXT("sphinx_0"), 372.f, 310.f, TEXT("Zna odpowiedź. Nie powie.") },
		{ TEXT("boss_foot_0"), 262.f, 311.f, TEXT("Udaje kontuzję od 1998 roku.") },
		{ TEXT("boss_frost_0"), 300.f, 317.f, TEXT("Lodowate spojrzenie. I stopy.") },
		{ TEXT("boss_lock_0"), 300.f, 317.f, TEXT("Dieta: dusze. Bez glutenu.") },
		{ TEXT("boss_dragon_0"), 420.f, 360.f, TEXT("Od poniedziałku je tylko sałatę.") },
		{ TEXT("boss_dozer_0"), 434.f, 310.f, TEXT("Przegląd techniczny: nieważny.") },
		{ TEXT("boss_clock_0"), 262.f, 311.f, TEXT("Zawsze punktualny. Zawsze zły.") },
		{ TEXT("boss_cow_0"), 420.f, 315.f, TEXT("Mleko: 3,2%. Litość: 0%.") } };
	const int32 Type = FMath::Clamp(BossType, 0, TBData::BossCount - 1);
	const FFighter& Foe = Fighters[Type];
	const float W = Canvas->ClipX;
	const float In = FMath::Clamp(Age / 0.22f, 0.f, 1.f);
	const float Out = FMath::Clamp((Age - 2.2f) / 0.3f, 0.f, 1.f);
	const float Slide = (1.f - In * (2.f - In) + Out * Out) * W * 0.62f;
	const float Y0 = 170.f * Scale;
	const float Y1 = 510.f * Scale;
	const float Slant = 70.f * Scale;
	const float Mid = W * 0.5f;
	auto Panel = [&](float LeftTop, float RightTop, float RightBottom, float LeftBottom, float Top, float Bottom, const FLinearColor& Color)
	{
		TArray<FCanvasUVTri> Tris;
		AddQuad(Tris, FVector2D(LeftTop, Top), FVector2D(RightTop, Top), FVector2D(RightBottom, Bottom), FVector2D(LeftBottom, Bottom),
			FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), Color, Color, Color, Color);
		DrawTris(Art(TEXT("white")), Tris);
	};
	const float Edge = 10.f * Scale;
	const float L = -Slide;
	const float R = Slide;
	Panel(L, L + Mid + Slant, L + Mid - Slant, L, Y0 - Edge, Y1 + Edge, RetroRgb(255, 225, 120));
	Panel(L, L + Mid + Slant - Edge * 1.4f, L + Mid - Slant - Edge * 1.4f, L, Y0, Y1, RetroRgb(36, 74, 160));
	Panel(R + Mid + Slant, R + W, R + W, R + Mid - Slant, Y0 - Edge, Y1 + Edge, RetroRgb(255, 225, 120));
	Panel(R + Mid + Slant + Edge * 1.4f, R + W, R + W, R + Mid - Slant + Edge * 1.4f, Y0, Y1, RetroRgb(150, 26, 50));
	for (int32 Index = 0; Index < 9; ++Index)
	{
		// pędzące kreski w tle
		const float Speed = FMath::Frac(RealTime * (0.9f + 0.13f * Index) + Index * 0.37f);
		const float LineY = Y0 + (Index + 0.5f) * (Y1 - Y0) / 9.f;
		DrawRectColor(L + Mid * 0.82f * Speed - 60.f * Scale, LineY, 120.f * Scale, 6.f * Scale, RetroRgb(90, 140, 235, 0.6f), RetroRgb(90, 140, 235, 0.6f));
		DrawRectColor(R + W - Mid * 0.82f * Speed - 60.f * Scale, LineY, 120.f * Scale, 6.f * Scale, RetroRgb(235, 80, 100, 0.6f), RetroRgb(235, 80, 100, 0.6f));
	}
	const float Pulse = FMath::Sin(RealTime * 9.f) * 5.f * Scale;
	DrawKnightLayers(TEXT("knight_brace"), FVector2D(L + W * 0.31f, Y1 + 4.f * Scale + Pulse * 0.4f), FVector2D(400.f, 400.f) * Scale, false, 0.f, FLinearColor::White, TEXT("a"));
	DrawSprite(Art(Foe.Frame), FVector2D(R + W * 0.69f, Y1 - Pulse * 0.4f), FVector2D(Foe.Width, Foe.Height) * Scale, FVector2D(0.5f, 0.97f), true);
	const float NameY = Y1 + 20.f * Scale;
	const float FactY = NameY + TextHeight(1.5f) + 6.f * Scale;
	DrawTextShadowed(TEXT("TY"), L + W * 0.25f, NameY, 1.5f, RetroRgb(255, 240, 190), true);
	DrawTextShadowed(TBData::Bosses[Type].Name, R + W * 0.75f, NameY, 1.5f, RetroRgb(255, 240, 190), true);
	DrawTextShadowed(TEXT("Zjadł śniadanie. Podobno."), L + W * 0.25f, FactY, 0.9f, RetroRgb(190, 215, 255), true);
	DrawTextShadowed(Foe.Fact, R + W * 0.75f, FactY, 0.9f, RetroRgb(255, 195, 200), true);
	if (Age > 0.25f && Out <= 0.f)
	{
		const float Pop = FMath::Clamp((Age - 0.25f) / 0.16f, 0.f, 1.f);
		DrawPixelText3D(TEXT("VS"), Mid, (Y0 + Y1) * 0.5f - 95.f * Scale * (1.f + 1.5f * (1.f - Pop)), 5.2f * (1.f + 1.5f * (1.f - Pop)) * Scale, RetroRgb(255, 255, 220), RetroRgb(255, 150, 40), RetroRgb(120, 20, 40), 10);
	}
}
