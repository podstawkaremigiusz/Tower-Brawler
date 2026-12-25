// Tower Brawler – menu: ekran tytułowy, pauza, ustawienia, sterowanie, sklep, wielkie drzewko
// umiejętności, ekwipunek, ruletka i dymki z opisami po najechaniu myszką.
#include "TBHUD.h"

#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"

namespace
{
	FLinearColor MenuRgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}

	FLinearColor MenuGray(float Value, float Alpha = 1.f)
	{
		return FLinearColor(Value, Value, Value, Alpha);
	}

	FLinearColor Darker(const FLinearColor& Color, float Amount)
	{
		return FLinearColor(Color.R * Amount, Color.G * Amount, Color.B * Amount, Color.A);
	}

	const FLinearColor BranchColors[TBData::BranchCount] = {
		FLinearColor(FColor(255, 110, 90)), FLinearColor(FColor(120, 230, 140)), FLinearColor(FColor(110, 180, 255)), FLinearColor(FColor(220, 150, 255)),
		FLinearColor(FColor(255, 170, 120)), FLinearColor(FColor(255, 120, 120)), FLinearColor(FColor(170, 230, 120)), FLinearColor(FColor(255, 150, 60)),
		FLinearColor(FColor(120, 210, 255)), FLinearColor(FColor(255, 215, 90)),
		FLinearColor(FColor(230, 80, 70)), FLinearColor(FColor(90, 200, 120)), FLinearColor(FColor(150, 110, 255)), FLinearColor(FColor(110, 200, 90)),
		FLinearColor(FColor(220, 90, 90)), FLinearColor(FColor(255, 130, 50)), FLinearColor(FColor(255, 215, 80)), FLinearColor(FColor(120, 170, 255)),
	};
}

// ------------------------------------------------------------------ pomocnicze

float ATBHUD::TextHeight(float TextScale) const
{
	return 36.f * TextScale * TextMul * Scale;
}

FLinearColor ATBHUD::RarityColor(uint8 Rarity)
{
	switch (Rarity)
	{
	case TBData::Rare: return MenuRgb(90, 170, 255);
	case TBData::Epic: return MenuRgb(200, 110, 255);
	case TBData::Legendary: return MenuRgb(255, 170, 40);
	default: return MenuRgb(220, 220, 225);
	}
}

FString ATBHUD::StatLine(uint8 Stat, float Value)
{
	if (Stat >= TBData::StatCount)
	{
		return FString();
	}
	const FString Number = Stat == TBData::Regen ? FString::Printf(TEXT("%.1f"), FMath::Abs(Value)) : FString::FromInt(FMath::RoundToInt(FMath::Abs(Value)));
	return FString::Printf(TEXT("%s%s%s"), Value < 0.f ? TEXT("-") : TEXT("+"), *Number, TBData::Stats[Stat].Suffix);
}

bool ATBHUD::MenuButton(const FString& Label, float X, float Y, float W, float H, uint8 Action, int32 Index, const FLinearColor& Base, bool bEnabled)
{
	const bool bHover = bEnabled && IsMouseOver(X, Y, W, H);
	const FLinearColor Fill = !bEnabled ? MenuRgb(70, 66, 84) : (bHover ? FMath::Lerp(Base, MenuGray(1.f), 0.22f) : Base);
	// pikselowy przycisk: czarna obwódka, jasna górna krawędź, ciemna dolna, wciśnięcie przy najechaniu
	const float B = FMath::Max(2.f, 4.f * Scale);
	const float Press = bHover ? B * 0.5f : 0.f;
	DrawRectColor(X, Y + B, W, H, MenuRgb(8, 4, 14, 0.9f), MenuRgb(8, 4, 14, 0.9f));                   // cień pod spodem
	DrawRectColor(X, Y + Press, W, H - B, MenuRgb(14, 8, 22), MenuRgb(14, 8, 22));                     // obwódka
	DrawRectColor(X + B, Y + B + Press, W - 2.f * B, H - 3.f * B, Fill, Fill);
	DrawRectColor(X + B, Y + B + Press, W - 2.f * B, B, FMath::Lerp(Fill, MenuGray(1.f), 0.35f), FMath::Lerp(Fill, MenuGray(1.f), 0.35f));
	DrawRectColor(X + B, Y + H - 3.f * B + Press, W - 2.f * B, B, Darker(Fill, 0.6f), Darker(Fill, 0.6f));
	if (bHover)
	{
		DrawFrame(X + B, Y + B + Press, W - 2.f * B, H - 3.f * B, B * 0.5f, MenuRgb(255, 230, 150));
	}
	float LabelScale = FMath::Min(1.1f, (H / Scale - 14.f) / (36.f * TextMul));
	float LabelW = 0.f;
	float LabelH = 0.f;
	MeasureText(Label, LabelW, LabelH, LabelScale * Scale * TextMul);
	if (LabelW > W - 28.f * Scale)
	{
		LabelScale *= (W - 28.f * Scale) / LabelW;   // napis zawsze mieści się w przycisku
	}
	DrawTextShadowed(Label, X + W * 0.5f, Y + Press + (H - B - TextHeight(LabelScale)) * 0.5f, LabelScale, MenuGray(bEnabled ? 1.f : 0.55f), true);
	if (bEnabled)
	{
		Buttons.Add({ FVector2D(X, Y), FVector2D(X + W, Y + H), Action, Index });
	}
	return bHover;
}

void ATBHUD::DrawMenuPanel(const FString& Title, float& OutX, float& OutY, float& OutW, float& OutH, float Width, float Height)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	DrawRectColor(0.f, 0.f, W, H, FLinearColor(0.01f, 0.f, 0.04f, 0.6f), FLinearColor(0.01f, 0.f, 0.04f, 0.75f));

	OutW = FMath::Min(Width * Scale, W - 20.f * Scale);
	OutH = FMath::Min(Height * Scale, H - 20.f * Scale);
	OutX = (W - OutW) * 0.5f;
	// okno wjeżdża od dołu z lekkim odbiciem
	const float OpenT = FMath::Clamp((RealTime - MenuOpenedAt) / 0.22f, 0.f, 1.f);
	const float Ease = 1.f - FMath::Pow(1.f - OpenT, 3.f) * FMath::Cos(OpenT * 5.f);
	OutY = (H - OutH) * 0.5f + (1.f - Ease) * 160.f * Scale;
	// pikselowe okno: gruba czarna obwódka, złota rama z fazą, w środku pasy jak na starym monitorze
	const float B = FMath::Max(2.f, 4.f * Scale);
	DrawRectColor(OutX - 2.f * B, OutY - 2.f * B, OutW + 4.f * B, OutH + 4.f * B, MenuRgb(8, 4, 14), MenuRgb(8, 4, 14));
	DrawRectColor(OutX - B, OutY - B, OutW + 2.f * B, OutH + 2.f * B, MenuRgb(220, 170, 70), MenuRgb(150, 100, 40));
	DrawRectColor(OutX, OutY, OutW, OutH, MenuRgb(42, 32, 72, 0.98f), MenuRgb(24, 16, 44, 0.98f));
	for (float Band = OutY + 2.f * B; Band < OutY + OutH - B; Band += 6.f * B)
	{
		DrawRectColor(OutX, Band, OutW, B, MenuRgb(255, 255, 255, 0.025f), MenuRgb(255, 255, 255, 0.025f));
	}
	DrawRectColor(OutX, OutY, OutW, B, MenuRgb(255, 240, 180, 0.35f), MenuRgb(255, 240, 180, 0.35f));
	DrawFrame(OutX + 3.f * B, OutY + 3.f * B, OutW - 6.f * B, OutH - 6.f * B, B * 0.5f, MenuRgb(255, 200, 90, 0.3f));
	for (const FVector2D Corner : { FVector2D(OutX, OutY), FVector2D(OutX + OutW, OutY), FVector2D(OutX, OutY + OutH), FVector2D(OutX + OutW, OutY + OutH) })
	{
		DrawRectColor(Corner.X - 2.f * B, Corner.Y - 2.f * B, 4.f * B, 4.f * B, MenuRgb(255, 225, 120), MenuRgb(190, 130, 50));   // nity
	}
	// wstęga z tytułem 3D
	float TitleW = 0.f;
	float TitleH = 0.f;
	MeasureText(Title, TitleW, TitleH, 1.8f * Scale * TextMul);
	const float RibbonW = TitleW + 120.f * Scale;
	const float RibbonH = TextHeight(1.8f) + 24.f * Scale;
	const float RibbonX = OutX + (OutW - RibbonW) * 0.5f;
	const float RibbonY = OutY - RibbonH * 0.45f;
	DrawRectColor(RibbonX - 2.f * B, RibbonY - B, RibbonW + 4.f * B, RibbonH + 2.f * B, MenuRgb(8, 4, 14), MenuRgb(8, 4, 14));
	DrawRectColor(RibbonX, RibbonY, RibbonW, RibbonH, MenuRgb(150, 40, 60), MenuRgb(100, 24, 44));
	DrawRectColor(RibbonX, RibbonY, RibbonW, B, MenuRgb(220, 90, 100), MenuRgb(220, 90, 100));
	DrawPixelText3D(Title, OutX + OutW * 0.5f, RibbonY + 10.f * Scale, 1.8f * Scale * TextMul, MenuRgb(255, 240, 170), MenuRgb(255, 180, 60), MenuRgb(120, 50, 20), 4);

	// przycisk zamknięcia
	const float CloseSize = 54.f * Scale;
	const float CloseX = OutX + OutW - CloseSize - 16.f * Scale;
	const float CloseY = OutY + 22.f * Scale;
	MenuButton(TEXT("X"), CloseX, CloseY, CloseSize, CloseSize, ETBUiAction::Close, 0, MenuRgb(150, 45, 45));
	DrawTextShadowed(TEXT("Esc - zamknij"), OutX + OutW * 0.5f, OutY + OutH - TextHeight(0.75f) - 14.f * Scale, 0.75f, MenuRgb(180, 170, 210), true);
}

void ATBHUD::DrawTooltip()
{
	if (!Tooltip.bShow)
	{
		return;
	}
	const float MaxW = (420.f + 160.f * TextMul) * Scale;
	const float LineScale = 0.8f;
	const float FontScale = LineScale * Scale * TextMul;

	// zawijanie linii po słowach
	TArray<FString> Lines;
	TArray<FLinearColor> Colors;
	for (int32 Index = 0; Index < Tooltip.Lines.Num(); ++Index)
	{
		TArray<FString> Words;
		Tooltip.Lines[Index].ParseIntoArray(Words, TEXT(" "));
		FString Line;
		for (const FString& Word : Words)
		{
			const FString Candidate = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
			float CW = 0.f;
			float CH = 0.f;
			MeasureText(Candidate, CW, CH, FontScale);
			if (CW > MaxW - 30.f * Scale && !Line.IsEmpty())
			{
				Lines.Add(Line);
				Colors.Add(Tooltip.Colors[Index]);
				Line = Word;
			}
			else
			{
				Line = Candidate;
			}
		}
		Lines.Add(Line);
		Colors.Add(Tooltip.Colors[Index]);
	}
	float TitleW = 0.f;
	float TitleH = 0.f;
	MeasureText(Tooltip.Title, TitleW, TitleH, 1.f * Scale * TextMul);
	float BoxW = FMath::Max(TitleW + 40.f * Scale, 260.f * Scale);
	for (const FString& Line : Lines)
	{
		float LW = 0.f;
		float LH = 0.f;
		MeasureText(Line, LW, LH, FontScale);
		BoxW = FMath::Max(BoxW, LW + 40.f * Scale);
	}
	BoxW = FMath::Min(BoxW, MaxW);
	const float BoxH = TextHeight(1.f) + 14.f * Scale + Lines.Num() * TextHeight(LineScale) + 22.f * Scale;
	float X = Mouse.X + 24.f * Scale;
	float Y = Mouse.Y + 20.f * Scale;
	if (X + BoxW > Canvas->ClipX - 8.f * Scale)
	{
		X = Mouse.X - BoxW - 16.f * Scale;
	}
	if (Y + BoxH > Canvas->ClipY - 8.f * Scale)
	{
		Y = Canvas->ClipY - BoxH - 8.f * Scale;
	}
	X = FMath::Max(X, 8.f * Scale);
	Y = FMath::Max(Y, 8.f * Scale);
	DrawRectColor(X + 6.f * Scale, Y + 6.f * Scale, BoxW, BoxH, FLinearColor(0, 0, 0, 0.45f), FLinearColor(0, 0, 0, 0.45f));
	DrawRectColor(X, Y, BoxW, BoxH, MenuRgb(24, 18, 42, 0.98f), MenuRgb(12, 8, 24, 0.98f));
	DrawFrame(X, Y, BoxW, BoxH, 2.f * Scale, Tooltip.TitleColor);
	float LineY = Y + 10.f * Scale;
	DrawTextShadowed(Tooltip.Title, X + 18.f * Scale, LineY, 1.f, Tooltip.TitleColor, false);
	LineY += TextHeight(1.f) + 6.f * Scale;
	DrawRectColor(X + 16.f * Scale, LineY - 3.f * Scale, BoxW - 32.f * Scale, 2.f * Scale, Darker(Tooltip.TitleColor, 0.6f), Darker(Tooltip.TitleColor, 0.6f));
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		DrawTextShadowed(Lines[Index], X + 18.f * Scale, LineY + 4.f * Scale, LineScale, Colors[Index], false);
		LineY += TextHeight(LineScale);
	}
}

// ------------------------------------------------------------------ ekran tytułowy i pauza

void ATBHUD::DrawTitleMenu()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	DrawRectColor(0.f, 0.f, W, H, FLinearColor(0.02f, 0.f, 0.06f, 0.35f), FLinearColor(0.02f, 0.f, 0.06f, 0.85f));

	// zachodzące słońce w pasy i siatka jak ze starego automatu
	const FVector2D Sun(W * 0.5f, 300.f * Scale);
	const float SunR = 330.f * Scale;
	const float Row = FMath::Max(3.f, 8.f * Scale);
	for (float Y = -SunR; Y < SunR; Y += Row)
	{
		const float T = (Y + SunR) / (2.f * SunR);
		if (T > 0.45f && FMath::Fmod(Y + SunR + RealTime * 14.f * Scale, Row * 5.f) < Row * (0.6f + 2.4f * (T - 0.45f)))
		{
			continue;   // przerwy między pasami
		}
		const float Half = FMath::FloorToFloat(FMath::Sqrt(FMath::Max(0.f, SunR * SunR - Y * Y)) / Row) * Row;
		const FLinearColor Color = FMath::Lerp(MenuRgb(255, 214, 90, 0.6f), MenuRgb(255, 50, 130, 0.6f), T);
		DrawRectColor(Sun.X - Half, Sun.Y + Y, 2.f * Half, Row, Color, Color);
	}
	const float Horizon = H * 0.86f;
	for (int32 Line = 0; Line < 7; ++Line)
	{
		const float T = FMath::Frac(Line / 7.f + RealTime * 0.12f);
		const float Y = Horizon + T * T * (H - Horizon);
		DrawRectColor(0.f, Y, W, FMath::Max(2.f, 4.f * T * Scale), MenuRgb(255, 70, 190, 0.6f * T), MenuRgb(255, 70, 190, 0.6f * T));
	}
	for (int32 Line = -10; Line <= 10; ++Line)
	{
		DrawLineQuad(FVector2D(W * 0.5f + Line * 60.f * Scale, Horizon), FVector2D(W * 0.5f + Line * 260.f * Scale, H), 3.f * Scale, MenuRgb(255, 70, 190, 0.35f));
	}

	// logo: każda litera faluje osobno
	const FString Logo = TEXT("TOWER BRAWLER");
	const float LogoScale = 5.4f * Scale;
	float LogoW = 0.f;
	float LogoH = 0.f;
	MeasureText(Logo, LogoW, LogoH, LogoScale);
	float LetterX = W * 0.5f - LogoW * 0.5f;
	for (int32 Index = 0; Index < Logo.Len(); ++Index)
	{
		const FString Letter = Logo.Mid(Index, 1);
		float LW = 0.f;
		float LH = 0.f;
		MeasureText(Letter, LW, LH, LogoScale);
		if (Letter != TEXT(" "))
		{
			const float Bob = FMath::Sin(RealTime * 2.4f + Index * 0.55f) * 12.f * Scale;
			const float Shine = FMath::Pow(FMath::Max(0.f, FMath::Cos(RealTime * 2.f - Index * 0.35f)), 12.f);
			DrawPixelText3D(Letter, LetterX + LW * 0.5f, 90.f * Scale + Bob, LogoScale, FMath::Lerp(MenuRgb(255, 240, 150), MenuGray(1.f), Shine),
				FMath::Lerp(MenuRgb(255, 120, 40), MenuRgb(255, 230, 180), Shine), MenuRgb(130, 30, 80), 9);
		}
		LetterX += LW;
	}
	static const TCHAR* Slogans[] = { TEXT("Im wyżej, tym głupiej!"), TEXT("Teraz z 40% więcej kurczaka!"), TEXT("Kot zaakceptował tę wersję."), TEXT("Uwaga: syreny fałszują."),
		TEXT("Pij odpowiedzialnie. Albo nie."), TEXT("Wieża nie ma windy. Sprawdzaliśmy."),
		TEXT("Krowa jest cała i zdrowa."), TEXT("Czarownik ma dietę bezglutenową."), TEXT("Wychodka nie odnaleziono.") };
	const int32 Slogan = FMath::FloorToInt(RealTime / 4.f) % static_cast<int32>(UE_ARRAY_COUNT(Slogans));
	DrawTextShadowed(Slogans[Slogan], W * 0.5f, 320.f * Scale, 1.15f + 0.04f * FMath::Sin(RealTime * 6.f), MenuRgb(255, 245, 160), true);

	// rycerz, towarzysze i boss
	const bool bAlt = FMath::Fmod(RealTime, 1.2f) < 0.6f;
	DrawSprite(Art(TEXT("fx_glow")), FVector2D(W * 0.17f, H * 0.66f), FVector2D(520.f, 520.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, MenuRgb(120, 170, 255, 0.25f), SE_BLEND_Additive);
	DrawKnightLayers(HeroIdleFrame(RealTime), FVector2D(W * 0.17f, H * 0.93f), FVector2D(440.f, 440.f) * Scale, false, 0.f, MenuGray(1.f));
	DrawSprite(Art(TEXT("arm_axe")), FVector2D(W * 0.17f + 23.f * Scale, H * 0.93f - 168.f * Scale), FVector2D(440.f, 220.f) * Scale, FVector2D(68.f / 256.f, 0.5f),
		false, -60.f + FMath::Sin(RealTime * 2.f) * 8.f);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const float Turn = RealTime * 0.9f + Index * 2.1f;
		const FString Pal = FString::Printf(TEXT("comp_%d_%d"), Index * 2, FMath::Fmod(RealTime + Index * 0.1f, 0.36f) < 0.18f ? 0 : 1);
		DrawSprite(Art(*Pal), FVector2D(W * 0.17f + FMath::Cos(Turn) * 210.f * Scale, H * 0.52f + FMath::Sin(Turn * 1.3f) * 60.f * Scale), FVector2D(128.f, 128.f) * Scale, FVector2D(0.5f, 0.5f), FMath::Sin(Turn) > 0.f);
	}
	// kot pilnuje menu: siedzi, a co jakiś czas idzie na spacer
	{
		const float Walk = FMath::Fmod(RealTime, 16.f);
		const bool bGoing = Walk > 6.f && Walk < 8.f;
		const bool bBack = Walk > 14.f;
		const float Way = bGoing ? (Walk - 6.f) / 2.f : (bBack ? 1.f - (Walk - 14.f) / 2.f : (Walk >= 8.f ? 1.f : 0.f));
		static const TCHAR* Steps[4] = { TEXT("cat_walk_0"), TEXT("cat_walk_1"), TEXT("cat_walk_2"), TEXT("cat_walk_3") };
		const TCHAR* CatFrame = (bGoing || bBack) ? Steps[FMath::FloorToInt(RealTime * 8.f) % 4] : TEXT("cat_sit");
		DrawSprite(Art(CatFrame), FVector2D(W * 0.05f + Way * 90.f * Scale, H * 0.95f), FVector2D(256.f, 192.f) * Scale, FVector2D(0.5f, 23.f / 24.f), bBack, 0.f, MenuGray(1.f));
	}
	// po drugiej stronie główny zły: czaruje, a wokół krążą czaszki
	const FVector2D LockFeet(W * 0.84f, H * 0.93f);
	const float Curse = 0.5f + 0.5f * FMath::Sin(RealTime * 2.4f);
	DrawSprite(Art(TEXT("fx_glow")), LockFeet - FVector2D(0.f, 250.f * Scale), FVector2D(620.f, 620.f) * (0.92f + 0.12f * Curse) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, MenuRgb(190, 60, 255, 0.3f), SE_BLEND_Additive);
	DrawSprite(Art(FMath::Fmod(RealTime, 4.8f) > 3.6f ? TEXT("boss_lock_1") : TEXT("boss_lock_0")), LockFeet + FVector2D(0.f, (bAlt ? 0.f : 4.f) * Scale), FVector2D(450.f, 475.f) * Scale, FVector2D(0.5f, 74.f / 76.f), true);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const float Turn = RealTime * -0.9f + Index * 2.1f;
		const FVector2D Spot(W * 0.84f + FMath::Cos(Turn) * 230.f * Scale, H * 0.5f + FMath::Sin(Turn * 1.3f) * 60.f * Scale);
		DrawSprite(Art(TEXT("fx_glow")), Spot, FVector2D(120.f, 120.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, MenuRgb(190, 60, 255, 0.5f), SE_BLEND_Additive);
		DrawSprite(Art(TEXT("proj_skull")), Spot, FVector2D(76.f, 76.f) * Scale, FVector2D(0.5f, 0.5f), FMath::Sin(Turn) < 0.f);
	}

	if (AskRunMode >= 0)
	{
		DrawTutorialAsk();
		return;
	}

	// przyciski
	const float BW = 460.f * Scale;
	const float BH = (50.f + 12.f * TextMul) * Scale;
	const float BX = (W - BW) * 0.5f;
	float BY = 400.f * Scale;
	const float Step = BH + 14.f * Scale;
	BY = DrawModeButtons(W * 0.5f, 385.f * Scale);
	BY = DrawDifficultyPicker(W * 0.5f, BY) + 12.f * Scale;
	MenuButton(TEXT("USTAWIENIA"), W * 0.5f - BW - 7.f * Scale, BY, BW, BH, ETBUiAction::Command, ETBUiCommand::Settings, MenuRgb(80, 90, 170));
	MenuButton(TEXT("STEROWANIE I PORADY"), W * 0.5f + 7.f * Scale, BY, BW, BH, ETBUiAction::Command, ETBUiCommand::Help, MenuRgb(80, 90, 170));
	BY += Step;
	MenuButton(TEXT("WYJDŹ Z GRY"), BX, BY, BW, BH, ETBUiAction::Command, ETBUiCommand::Quit, MenuRgb(150, 50, 50));
	BY += Step + 4.f * Scale;
	DrawTextShadowed(FString::Printf(TEXT("Rekord: %d pięter   •   najlepszy wynik: %d"), Mode->GetBestFloor(), Mode->GetBestScore()), W * 0.5f, BY, 1.f,
		MenuRgb(255, 215, 110), true);
}

void ATBHUD::DrawPauseMenu()
{
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("PAUZA"), PX, PY, PW, PH, 660.f, 800.f);
	const float BW = PW - 160.f * Scale;
	const float BH = (46.f + 14.f * TextMul) * Scale;
	const float BX = PX + 80.f * Scale;
	float BY = PY + 120.f * Scale;
	const float Step = BH + 14.f * Scale;
	MenuButton(TEXT("WZNÓW GRĘ"), BX, BY, BW, BH, ETBUiAction::Command, ETBUiCommand::Resume, MenuRgb(70, 170, 80));
	BY += Step;
	MenuButton(TEXT("EKWIPUNEK (I)"), BX, BY, BW, BH, ETBUiAction::Command, ETBUiCommand::Inventory, MenuRgb(150, 110, 60));
	BY += Step;
	MenuButton(TEXT("DRZEWKO UMIEJĘTNOŚCI (T)"), BX, BY, BW, BH, ETBUiAction::Command, ETBUiCommand::Skills, MenuRgb(90, 80, 170));
	BY += Step;
	MenuButton(TEXT("USTAWIENIA"), BX, BY, BW, BH, ETBUiAction::Command, ETBUiCommand::Settings, MenuRgb(80, 90, 170));
	BY += Step;
	MenuButton(TEXT("STEROWANIE I PORADY"), BX, BY, BW, BH, ETBUiAction::Command, ETBUiCommand::Help, MenuRgb(80, 90, 170));
	BY += Step;
	MenuButton(Game->IsStoryRun() ? TEXT("ZAPISZ I WYJDŹ DO MENU") : TEXT("MENU GŁÓWNE"), BX, BY, BW, BH, ETBUiAction::Command, ETBUiCommand::MainMenu, MenuRgb(130, 80, 60));
	BY += Step;
	MenuButton(TEXT("WYJDŹ Z GRY"), BX, BY, BW, BH, ETBUiAction::Command, ETBUiCommand::Quit, MenuRgb(150, 50, 50));
	DrawDetailsPanel();   // pełne statystyki: chwała, klasa, mgła, wynik
}

// ------------------------------------------------------------------ ustawienia

void ATBHUD::ApplySettingChange(int32 Setting, int32 Delta)
{
	FTBSettings& S = Mode->EditSettings();
	auto Step = [Delta](float& Value, float StepSize, float Min, float Max)
	{
		Value = FMath::Clamp(FMath::RoundToFloat((Value + Delta * StepSize) / StepSize) * StepSize, Min, Max);
	};
	switch (Setting)
	{
	case 0: Step(S.MasterVolume, 0.1f, 0.f, 1.f); break;
	case 1: Step(S.MusicVolume, 0.1f, 0.f, 1.f); break;
	case 2: Step(S.SfxVolume, 0.1f, 0.f, 1.f); break;
	case 3: Step(S.TextScale, 0.05f, 0.8f, 1.8f); break;
	case 4: S.bDamageNumbers = !S.bDamageNumbers; break;
	case 5: S.bScreenShake = !S.bScreenShake; break;
	case 6: S.bFullscreen = !S.bFullscreen; break;
	case 7: S.bShowHints = !S.bShowHints; break;
	case 8: S.bCrt = !S.bCrt; break;
	case 9: S.bRetroPixels = !S.bRetroPixels; break;
	case 10: Game->SetTutorial(S.Tutorial != 1, true); break;
	default: break;
	}
	Mode->ApplySettings();
	Mode->SaveSettings();
}

void ATBHUD::DrawSettingsMenu()
{
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("USTAWIENIA"), PX, PY, PW, PH, 1100.f, 1000.f);
	const FTBSettings& S = Mode->GetSettings();
	struct FRow { const TCHAR* Label; FString Value; bool bToggle; const TCHAR* Hint; };
	const FRow Rows[] = {
		{ TEXT("Głośność ogólna"), FString::Printf(TEXT("%d%%"), FMath::RoundToInt(S.MasterVolume * 100.f)), false, TEXT("Wszystkie dźwięki i muzyka.") },
		{ TEXT("Muzyka"), FString::Printf(TEXT("%d%%"), FMath::RoundToInt(S.MusicVolume * 100.f)), false, TEXT("Muzyka wieży, bossów i menu.") },
		{ TEXT("Efekty dźwiękowe"), FString::Printf(TEXT("%d%%"), FMath::RoundToInt(S.SfxVolume * 100.f)), false, TEXT("Ciosy, skoki, monety, ruletka...") },
		{ TEXT("Rozmiar tekstu"), FString::Printf(TEXT("%d%%"), FMath::RoundToInt(S.TextScale * 100.f)), false, TEXT("Większy tekst w całej grze.") },
		{ TEXT("Liczby obrażeń"), S.bDamageNumbers ? TEXT("WŁ.") : TEXT("WYŁ."), true, TEXT("Wyskakujące liczby nad wrogami.") },
		{ TEXT("Trzęsienie ekranu"), S.bScreenShake ? TEXT("WŁ.") : TEXT("WYŁ."), true, TEXT("Ekran drży przy mocnych uderzeniach.") },
		{ TEXT("Pełny ekran"), S.bFullscreen ? TEXT("WŁ.") : TEXT("WYŁ."), true, TEXT("Działa w samodzielnej grze (nie w edytorze).") },
		{ TEXT("Podpowiedzi"), S.bShowHints ? TEXT("WŁ.") : TEXT("WYŁ."), true, TEXT("Podpowiedzi sterowania na ekranie.") },
		{ TEXT("Stary monitor"), S.bCrt ? TEXT("WŁ.") : TEXT("WYŁ."), true, TEXT("Linie i przyciemnione brzegi jak na starym telewizorze.") },
		{ TEXT("Grube piksele"), S.bRetroPixels ? TEXT("WŁ.") : TEXT("WYŁ."), true, TEXT("Świat gry w rozdzielczości 480x270, jak na starej konsoli. Wyłącz, jeśli obraz się psuje.") },
		{ TEXT("Samouczek"), S.Tutorial == 1 ? TEXT("WŁ.") : TEXT("WYŁ."), true, TEXT("Podpowiada, co i jak, gdy robisz coś pierwszy raz. Włączony od nowa pokaże wszystko jeszcze raz.") },
	};
	const float RowH = FMath::Min((46.f + 16.f * TextMul) * Scale, (PH - 240.f * Scale) / static_cast<float>(UE_ARRAY_COUNT(Rows)));
	float Y = PY + 110.f * Scale;
	const float BtnH = RowH - 18.f * Scale;
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Rows)); ++Index)
	{
		const FRow& Row = Rows[Index];
		const bool bHoverRow = IsMouseOver(PX + 40.f * Scale, Y, PW - 80.f * Scale, RowH);
		DrawRectColor(PX + 40.f * Scale, Y, PW - 80.f * Scale, RowH - 6.f * Scale, MenuRgb(60, 48, 100, bHoverRow ? 0.7f : 0.4f), MenuRgb(40, 30, 70, 0.4f));
		DrawTextShadowed(Row.Label, PX + 64.f * Scale, Y + (RowH - TextHeight(1.f)) * 0.5f - 3.f * Scale, 1.f, MenuGray(1.f), false);
		const float ValueX = PX + PW * 0.62f;
		DrawTextShadowed(Row.Value, ValueX, Y + (RowH - TextHeight(1.f)) * 0.5f - 3.f * Scale, 1.f, MenuRgb(255, 220, 120), true);
		const float BX = PX + PW - 60.f * Scale;
		if (Row.bToggle)
		{
			MenuButton(TEXT("ZMIEŃ"), BX - 180.f * Scale, Y + 6.f * Scale, 180.f * Scale, BtnH, ETBUiAction::Setting, Index * 10 + 1, MenuRgb(80, 120, 190));
		}
		else
		{
			MenuButton(TEXT("-"), BX - 180.f * Scale, Y + 6.f * Scale, 80.f * Scale, BtnH, ETBUiAction::Setting, Index * 10 + 0, MenuRgb(150, 70, 70));
			MenuButton(TEXT("+"), BX - 80.f * Scale, Y + 6.f * Scale, 80.f * Scale, BtnH, ETBUiAction::Setting, Index * 10 + 2, MenuRgb(70, 150, 80));
		}
		if (bHoverRow)
		{
			Tooltip.bShow = true;
			Tooltip.Title = Row.Label;
			Tooltip.TitleColor = MenuRgb(255, 220, 120);
			Tooltip.Add(Row.Hint, MenuGray(1.f));
		}
		Y += RowH;
	}
	MenuButton(TEXT("WRÓĆ"), PX + PW * 0.5f - 160.f * Scale, PY + PH - 120.f * Scale, 320.f * Scale, (46.f + 12.f * TextMul) * Scale, ETBUiAction::Command,
		ETBUiCommand::Back, MenuRgb(90, 80, 150));
}

void ATBHUD::DrawHelpMenu()
{
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("STEROWANIE I PORADY"), PX, PY, PW, PH, 1600.f, 940.f);
	const TCHAR* Controls[] = {
		TEXT("A / D albo strzałki - bieg dookoła wieży"),
		TEXT("W / strzałka w górę - skok: klik = niski, przytrzymaj = wysoki (w biegu najwyżej)"),
		TEXT("SPACJA (trzymaj) - lina: łapiesz się góry i bujasz, A i D rozpędzają, puszczenie wystrzeliwuje cię dalej. Celuj we wroga, żeby go przyciągnąć"),
		TEXT("Stojąc przytrzymaj skok - skok ładowany"),
		TEXT("Shift w biegu - ślizg: podcina i zrzuca mniejszych wrogów w otchłań"),
		TEXT("S / strzałka w dół - zeskok przez platformę"),
		TEXT("Klik LPM - szybki atak w stronę kursora"),
		TEXT("Przytrzymaj LPM - mocny atak, puść, gdy pasek jest żółty"),
		TEXT("PPM - blok tarczą z przodu. Wciśnięty tuż przed ciosem = PAROWANIE: wróg się przewraca, pocisk wraca"),
		TEXT("Shift w miejscu albo w powietrzu - unik, chwila nietykalności"),
		TEXT("F / środkowy przycisk - atak specjalny broni"),
		TEXT("1, 2, 3, 4, 5, R - umiejętności. Wybierasz je i uczysz się nowych pod J"),
		TEXT("G - granat, V - granat lodowy (rzut łukiem w stronę kursora)"),
		TEXT("C - drzewo klas: wybór klasy i awans"),
		TEXT("Q - wypij miksturę z sakiewki"),
		TEXT("X - wypij energetyk, Z - zmień puszkę"),
		TEXT("B - zakazana moc albo łaska światła, N - zmień moc"),
		TEXT("SPACJA / E / klik - następna kwestia w scenie, Esc - pomiń scenę"),
		TEXT("W A S D podczas walki z syreną - wciskaj litery, które się pojawiają"),
		TEXT("1 / 2 / 3 w rozmowie - wybór odpowiedzi (albo kliknij)"),
		TEXT("Kółko myszy - zmiana broni (konkretną wybierzesz w ekwipunku, I)"),
		TEXT("E - rozmowa: sprzedawca, zbrojmistrz, płatnerz, mistrz czarów, czarodziej, hazard, mistrz klas"),
		TEXT("I / Tab - ekwipunek    T albo K - drzewko"),
		TEXT("Esc / P - pauza, ustawienia, zamykanie okien (w edytorze Play zatrzymuje Shift+Esc)"),
	};
	const TCHAR* Tips[] = {
		TEXT("Pełne statystyki (klasa, chwała, mgła, wynik) zobaczysz w pauzie: Esc albo P."),
		TEXT("FABUŁA: 15 poziomów po 75 pięter, na końcu każdego boss. Po śmierci wybierasz: wracasz na najwyższe zdobyte piętro bez plecaka i części złota albo zaczynasz od nowa."),
		TEXT("BEZ KOŃCA: bicie rekordów. Po śmierci wracasz do ostatniego obozu bez plecaka i części złota albo zaczynasz od nowa."),
		TEXT("Więźnia możesz uratować (chwała, zniżki, łaski światła) albo poświęcić (dusza, stałe wzmocnienie, zakazane moce)."),
		TEXT("Przy niskiej chwale postacie tobą gardzą, potem atakują. Kto ich zabija, staje się potworem. Przy -80 zmieniasz stronę."),
		TEXT("Zmianę strony da się cofnąć: ratuj ludzi, aż chwała wróci powyżej -40."),
		TEXT("Co 25 pięter wieża się zmienia: lawa parzy, lód jest śliski, grzyby wybijają w górę, neony znikają, a w kosmosie skaczesz wyżej."),
		TEXT("Platformy z żółtymi strzałkami jeżdżą w lewo i prawo i wiozą cię ze sobą."),
		TEXT("Szalone zdarzenia (meteory, disco, deszcz kurczaków...) trafiają się tym częściej, im wyżej jesteś."),
		TEXT("Postać ze złotym wykrzyknikiem chce pogadać. Zapamięta twoje słowa: przyjaciele dają zniżki i prezenty, wrogowie podnoszą ceny."),
		TEXT("Energetyki kupisz u sprzedawcy. Dwa naraz są super, trzy naraz to przedawkowanie i ucieka ci zdrowie."),
		TEXT("Towarzysza znajdziesz w klatce na wieży albo przygarniesz w schronisku. Od 2 punktów sympatii możesz mieć dwóch."),
		TEXT("KRÓL STRZELCÓW: odbij piłkę ciosem w jego stronę. Gol go przewraca, a wtedy obrywa prawie dwa razy mocniej."),
		TEXT("SYRENA: trzy pomyłki i spadasz z platformy. Bez ani jednej pomyłki dostajesz energetyk."),
		TEXT("Zabijaj szybko, jednego po drugim: seria daje złoto, doświadczenie i trochę zdrowia, a piąte zabójstwo FURIĘ."),
		TEXT("Wróg przysiada i odchyla się, a broń błyska = zaraz zaatakuje. To moment na PPM!"),
		TEXT("Klasy jak w diep.io: od poziomu 1, 6 i 14 wybierasz kolejną. Hybrydy łączą dwie klasy, bonusy całej drogi się sumują."),
		TEXT("Mistrz klas na punkcie kontrolnym za złoto zmienia drogę klasy albo zwraca punkty umiejętności."),
		TEXT("Tarczownik blokuje z przodu - zajdź go od tyłu albo rozbij gardę mocnym atakiem. Upiór znika - bij, gdy się pojawi."),
		TEXT("Pająk wisi na nici nad platformą i spada, gdy przechodzisz pod nim. Bombę bombiarza możesz odbić ciosem!"),
		TEXT("Czasem trafisz złotą skrzynię legendarną - losowanie jak w CS daje co najmniej rzadki przedmiot."),
		TEXT("Kilka pięter nad tobą czasem stoi tajemniczy wędrowiec z latarnią - daje zlecenia z dobrymi nagrodami."),
		TEXT("Drzwi z łapką prowadzą do KOMNATY: pokonaj strażnika i uratuj zwierzaka. Każdy uratowany = +2% złota i doświadczenia."),
		TEXT("Bossowie są losowani. SFINKS nie walczy - podejdź i odpowiadaj na zagadki (3 dobre odpowiedzi = zwycięstwo)."),
		TEXT("ŁOTRZYK: w drugiej ręce trzymasz drugą broń. Bez niej bijesz wolniej, a przy broni dwuręcznej idzie ona za pas."),
		TEXT("STRZELEC: w drugim slocie masz strzały i bełty. Ogniste, lodowe, wybuchowe, zatrute i z rykoszetem działają w łuku i w kuszy."),
		TEXT("Boss na końcu musi zostać DOBITY: traf w pierścień dwa razy na trzy. Pudło i wstaje z resztką życia."),
		TEXT("Wnyki: A i D na zmianę. Zamek legendarnej skrzyni: klik na zielonym polu. Deszcz gratów: uciekaj spod cieni."),
		TEXT("JEŻA w kuli rozbije tylko mocny atak. KRETA bij, gdy wyjdzie. SZAMANA pierwszego. GARGULEC rusza się, gdy nie patrzysz."),
		TEXT("Świecące KARTKI to dziennik kogoś, kto wchodził tu przed tobą. Jedna na każdy poziom."),
		TEXT("Tarcze to osobny przedmiot. Epickie i legendarne rzeczy świecą na postaci, a osełka rozświetla broń."),
		TEXT("Elitarni wrogowie (złota aura) są silniejsi, ale dają potrójne złoto i często przedmioty."),
		TEXT("Mgła podnosi się od dołu, ale stoi, gdy walczysz."),
		TEXT("15 pięter pod twoim rekordem wieża się kruszy - tam jest otchłań i śmierć."),
		TEXT("FABUŁA: każde piętro to punkt kontrolny. Po śmierci wracasz na najwyższe zdobyte, tracisz 1/5 złota i część doświadczenia."),
		TEXT("Co 25 pięter obóz: sklep, bronie, zbroje, czary, drzewko, hazard, mistrz klas i schronisko z towarzyszami."),
		TEXT("Bronie różnią się szybkością, krytykiem i zasięgiem. Dwuręczne (długi miecz, halabarda, kostur...) są mocne, ale nie pozwalają blokować."),
		TEXT("Co 75 pięter boss, a co trzeci poziom WIELKI boss. Każdy ma słaby punkt i gardę, którą łamią umiejętności."),
		TEXT("Kupiona broń odblokowuje swoją gałąź w drzewku i atak specjalny."),
		TEXT("Cios wręcz odbija pociski wrogów z podwójną siłą."),
		TEXT("Pułapki: kolce wysuwają się z podłogi, dysze plują ogniem, pękające deski spadają - obserwuj ostrzeżenia."),
		TEXT("Gałąź TECHNIKA rozwija osobno szybki atak, mocny atak i ślizg."),
		TEXT("Poziom w górę = punkt umiejętności. Zlecenia dają złoto i doświadczenie."),
	};
	// po kilka porad na stronie: duży, czytelny tekst zamiast ściany liter
	const int32 PerPage = 6;
	const int32 ControlCount = static_cast<int32>(UE_ARRAY_COUNT(Controls));
	const int32 TipCount = static_cast<int32>(UE_ARRAY_COUNT(Tips));
	const int32 ControlPages = (ControlCount + PerPage - 1) / PerPage;
	const int32 Pages = ControlPages + (TipCount + PerPage - 1) / PerPage;
	HelpPage = (HelpPage % Pages + Pages) % Pages;
	const bool bControls = HelpPage < ControlPages;
	const TCHAR* const* Lines = bControls ? Controls : Tips;
	const int32 LineCount = bControls ? ControlCount : TipCount;
	const int32 First = (bControls ? HelpPage : HelpPage - ControlPages) * PerPage;
	float Y = PY + 96.f * Scale;
	DrawTextShadowed(FString::Printf(TEXT("%s   (%d / %d)"), bControls ? TEXT("STEROWANIE") : TEXT("PORADY"), HelpPage + 1, Pages), PX + PW * 0.5f, Y, 1.3f,
		bControls ? MenuRgb(255, 220, 120) : MenuRgb(150, 210, 255), true);
	Y += TextHeight(1.3f) + 14.f * Scale;
	const float RowH = (PY + PH - 130.f * Scale - Y) / PerPage;
	for (int32 Index = 0; Index < PerPage && First + Index < LineCount; ++Index)
	{
		const float RowY = Y + Index * RowH;
		DrawRectColor(PX + 60.f * Scale, RowY, PW - 120.f * Scale, RowH - 8.f * Scale, MenuRgb(70, 56, 116, Index % 2 == 0 ? 0.55f : 0.3f), MenuRgb(46, 36, 84, Index % 2 == 0 ? 0.55f : 0.3f));
		DrawRectColor(PX + 60.f * Scale, RowY, 8.f * Scale, RowH - 8.f * Scale, bControls ? MenuRgb(255, 200, 90) : MenuRgb(110, 190, 255), bControls ? MenuRgb(255, 140, 50) : MenuRgb(70, 110, 230));
		DrawWrapped(Lines[First + Index], PX + PW * 0.5f, RowY + 12.f * Scale, PW - 170.f * Scale, 0.8f, MenuGray(1.f));
	}
	const float ArrowW = 260.f * Scale;
	const float ArrowH = (44.f + 12.f * TextMul) * Scale;
	MenuButton(TEXT("< POPRZEDNIA"), PX + 60.f * Scale, PY + PH - 110.f * Scale, ArrowW, ArrowH, ETBUiAction::HelpPage, -1, MenuRgb(80, 120, 190));
	MenuButton(TEXT("NASTĘPNA >"), PX + PW - 60.f * Scale - ArrowW, PY + PH - 110.f * Scale, ArrowW, ArrowH, ETBUiAction::HelpPage, 1, MenuRgb(80, 120, 190));
	MenuButton(TEXT("WRÓĆ"), PX + PW * 0.5f - 160.f * Scale, PY + PH - 110.f * Scale, 320.f * Scale, (44.f + 12.f * TextMul) * Scale, ETBUiAction::Command,
		ETBUiCommand::Back, MenuRgb(90, 80, 150));
}

// ------------------------------------------------------------------ sklep

// ------------------------------------------------------------------ drzewko umiejętności

// ------------------------------------------------------------------ ekwipunek

void ATBHUD::DrawItemIcon(const FTBItem& Item, float X, float Y, float Size, bool bHover, bool bSelected)
{
	const FLinearColor Color = RarityColor(Item.Rarity);
	if (Item.Rarity == TBData::Legendary)
	{
		DrawSprite(Art(TEXT("fx_glow")), FVector2D(X + Size * 0.5f, Y + Size * 0.5f), FVector2D(Size, Size) * (1.6f + 0.1f * FMath::Sin(RealTime * 4.f)),
			FVector2D(0.5f, 0.5f), false, 0.f, MenuRgb(255, 170, 40, 0.5f), SE_BLEND_Additive);
	}
	DrawRectColor(X, Y, Size, Size, Darker(Color, 0.35f) * FLinearColor(1, 1, 1, 0.95f), MenuRgb(14, 10, 26, 0.95f));
	DrawFrame(X, Y, Size, Size, (bSelected ? 4.f : (bHover ? 3.f : 2.f)) * Scale, bSelected ? MenuGray(1.f) : Color);
	DrawSprite(Art(*ItemIconName(Item)), FVector2D(X + Size * 0.5f, Y + Size * 0.5f), FVector2D(Size, Size) * 0.78f, FVector2D(0.5f, 0.5f), false, 0.f,
		Item.Rarity == TBData::Legendary ? MenuRgb(255, 225, 170) : MenuGray(1.f));
}

void ATBHUD::ItemTooltip(const FTBItem& Item, bool bEquipped, int32 Price)
{
	Tooltip.bShow = true;
	Tooltip.Title = Item.Name;
	Tooltip.TitleColor = RarityColor(Item.Rarity);
	Tooltip.Add(FString::Printf(TEXT("%s • %s%s"), TBData::RarityNames[Item.Rarity], TBData::SlotNames[Item.Slot], bEquipped ? TEXT(" • ZAŁOŻONY") : TEXT("")),
		MenuRgb(190, 180, 220));
	if (TBData::LookCount(Item.Slot) > 0)
	{
		Tooltip.Add(FString::Printf(TEXT("Wygląd na postaci: %s%s"), TBData::LookName(Item.Slot, Item.Look),
			Item.Rarity >= TBData::Epic ? TEXT("  (świeci!)") : TEXT("")), MenuRgb(170, 220, 255));
	}
	if (Item.Slot == TBData::OffHand && TBData::OffhandNote(Item.Look))
	{
		Tooltip.Add(TBData::OffhandNote(Item.Look), MenuRgb(255, 226, 150));
		if (TBData::OffhandKind(Item.Look) == TBData::OffhandBlade)
		{
			Tooltip.Add(bEquipped && Game->IsOffhandStowed() ? TEXT("Teraz wisi za pasem: główna broń zajmuje obie ręce.") : TEXT("Pasuje obok broni jednoręcznej. Przy dwuręcznej idzie za pas."), MenuRgb(200, 180, 220));
		}
	}
	if (Item.Plus > 0)
	{
		Tooltip.Title = FString::Printf(TEXT("%s +%d"), *Item.Name, static_cast<int32>(Item.Plus));
	}
	if (Item.ClassFamily > 0 || Item.ClassReq > 0)
	{
		const bool bUsable = Game->IsItemUsable(Item);
		Tooltip.Add(FString::Printf(TEXT("Tylko dla klasy: %s%s"), TBData::Classes[Item.ClassReq > 0 ? Item.ClassReq : Item.ClassFamily].Name, bUsable ? TEXT("") : TEXT("  - teraz NIE działa")),
			bUsable ? ClassColor(Item.ClassFamily) : MenuRgb(255, 120, 110));
	}
	for (int32 Index = 0; Index < 3; ++Index)
	{
		if (Item.StatIds[Index] < TBData::StatCount)
		{
			Tooltip.Add(StatLine(Item.StatIds[Index], Item.StatValues[Index] * (Item.StatValues[Index] > 0.f ? 1.f + 0.08f * Item.Plus : 1.f)), Item.StatValues[Index] < 0.f ? MenuRgb(255, 120, 110) : MenuRgb(150, 240, 150));
		}
	}
	for (int32 Bit = 0; Bit < TBData::FlagCount; ++Bit)
	{
		if (Item.Flags & (1u << Bit))
		{
			Tooltip.Add(TBData::FlagNames[Bit], MenuRgb(255, 200, 100));
		}
	}
	if (Item.SetId >= 0 && Item.SetId < TBData::SpecCount)
	{
		const TBData::FSetDef& Set = TBData::Sets[Item.SetId];
		const int32 Pieces = Game->GetSetPieces(Item.SetId);
		Tooltip.Add(FString::Printf(TEXT("KOMPLET: %s  (%d/3)"), Set.Name, Pieces), MenuRgb(120, 255, 190));
		Tooltip.Add(FString::Printf(TEXT("2 części: %s"), *StatLine(Set.Stat2, Set.Value2)), Pieces >= 2 ? MenuRgb(120, 255, 190) : MenuGray(0.55f));
		FString Third = FString::Printf(TEXT("3 części: %s"), *StatLine(Set.Stat3, Set.Value3));
		for (int32 Bit = 0; Bit < TBData::FlagCount; ++Bit)
		{
			if (Set.Flags3 & (1u << Bit))
			{
				Third += FString(TEXT(" + ")) + TBData::FlagNames[Bit];
			}
		}
		Tooltip.Add(Third, Pieces >= 3 ? MenuRgb(120, 255, 190) : MenuGray(0.55f));
	}
	if (Item.Slot == TBData::OffHand && Item.Rarity == TBData::Legendary && Item.ClassReq > 0)
	{
		Tooltip.Add(FString::Printf(TEXT("RELIKT: \"%s\""), TBData::Relics[FMath::Clamp(static_cast<int32>(Item.ClassReq) - TBData::Guardian, 0, TBData::SpecCount - 1)].Story), MenuRgb(200, 170, 130));
	}
	if (Item.Legendary >= 0)
	{
		Tooltip.Add(FString::Printf(TEXT("\"%s\""), TBData::Legendaries[Item.Legendary].Story), MenuRgb(200, 170, 130));
	}
	// porównanie z założonym przedmiotem
	const FTBItem& Worn = Game->GetEquipped(Item.Slot);
	if (!bEquipped && Worn.bValid)
	{
		Tooltip.Add(FString::Printf(TEXT("Teraz założony: %s"), *Worn.Name), MenuGray(0.7f));
	}
	if (Price >= 0)
	{
		Tooltip.Add(FString::Printf(TEXT("Cena: %d zł"), Price), MenuRgb(255, 210, 80));
	}
	else
	{
		Tooltip.Add(FString::Printf(TEXT("Wartość przy sprzedaży: %d zł"), Item.Value), MenuRgb(255, 210, 80));
		Tooltip.Add(bEquipped ? TEXT("Kliknij, żeby zaznaczyć, potem ZDEJMIJ.") : TEXT("Kliknij, żeby zaznaczyć, potem ZAŁÓŻ albo SPRZEDAJ."), MenuRgb(170, 220, 255));
	}
}

void ATBHUD::DrawInventoryMenu()
{
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("EKWIPUNEK"), PX, PY, PW, PH, 1820.f, 1000.f);
	DrawSprite(Art(TEXT("fx_coin")), FVector2D(PX + 60.f * Scale, PY + 50.f * Scale), FVector2D(44.f, 44.f) * Scale, FVector2D(0.5f, 0.5f));
	DrawTextShadowed(FString::Printf(TEXT("%d złota"), Game->GetGold()), PX + 92.f * Scale, PY + 30.f * Scale, 1.3f, MenuRgb(255, 210, 80), false);

	// ---- postać i założone przedmioty
	const float DollX = PX + 40.f * Scale;
	const float DollW = 560.f * Scale;
	const float DollTop = PY + 110.f * Scale;
	const float DollH = PH - 360.f * Scale;
	DrawRectColor(DollX, DollTop, DollW, DollH, MenuRgb(30, 24, 54, 0.9f), MenuRgb(16, 12, 30, 0.9f));
	DrawSprite(Art(TEXT("fx_glow")), FVector2D(DollX + DollW * 0.5f, DollTop + DollH * 0.5f), FVector2D(520.f, 520.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
		MenuRgb(120, 160, 255, 0.25f), SE_BLEND_Additive);
	{
		// postać trzyma to, co naprawdę ma w rękach
		FTBArmView Doll;
		Doll.Feet = FVector2D(DollX + DollW * 0.5f - 34.f * Scale, DollTop + DollH * 0.86f);
		Doll.BodySize = FVector2D(400.f, 400.f) * Scale;
		Doll.Frame = HeroIdleFrame(RealTime);
		DrawBackArm(Doll);
		DrawKnightLayers(Doll.Frame, Doll.Feet, Doll.BodySize, false, 0.f, MenuGray(1.f));
		bOwnBackArm = false;
		DrawFrontArm(Doll);
	}
	DrawWeaponRack(DollX, DollTop + DollH + 26.f * Scale, DollW, PY + PH - 40.f * Scale - DollTop - DollH - 26.f * Scale);
	const float SlotSize = 104.f * Scale;
	const FVector2D SlotPos[TBData::SlotCount] = {
		FVector2D(DollX + 24.f * Scale, DollTop + 24.f * Scale),                         // hełm
		FVector2D(DollX + 24.f * Scale, DollTop + DollH * 0.5f - SlotSize * 0.5f),        // zbroja
		FVector2D(DollX + 24.f * Scale, DollTop + DollH - SlotSize - 42.f * Scale),       // buty
		FVector2D(DollX + DollW - SlotSize - 24.f * Scale, DollTop + 24.f * Scale),       // amulet
		FVector2D(DollX + DollW - SlotSize - 24.f * Scale, DollTop + DollH * 0.5f - SlotSize * 0.5f),  // pierścień
		FVector2D(DollX + DollW - SlotSize - 24.f * Scale, DollTop + DollH - SlotSize - 42.f * Scale),       // tarcza
	};
	for (int32 Slot = 0; Slot < TBData::SlotCount; ++Slot)
	{
		const FTBItem& Item = Game->GetEquipped(Slot);
		const FVector2D P = SlotPos[Slot];
		const bool bHover = IsMouseOver(P.X, P.Y, SlotSize, SlotSize);
		if (Item.bValid)
		{
			DrawItemIcon(Item, P.X, P.Y, SlotSize, bHover, SelectedSlot == Slot);
			if (Slot == TBData::OffHand && Game->IsOffhandStowed())
			{
				DrawRectColor(P.X, P.Y + SlotSize * 0.36f, SlotSize, SlotSize * 0.28f, MenuRgb(20, 8, 26, 0.88f), MenuRgb(20, 8, 26, 0.88f));
				DrawTextShadowed(TEXT("ZA PASEM"), P.X + SlotSize * 0.5f, P.Y + SlotSize * 0.4f, 0.55f, MenuRgb(255, 190, 120), true);
			}
			if (bHover)
			{
				ItemTooltip(Item, true);
			}
		}
		else
		{
			DrawRectColor(P.X, P.Y, SlotSize, SlotSize, MenuRgb(20, 16, 34, 0.9f), MenuRgb(12, 8, 22, 0.9f));
			DrawFrame(P.X, P.Y, SlotSize, SlotSize, 2.f * Scale, MenuRgb(90, 80, 120));
			DrawSprite(Art(TBData::SlotIcons[Slot]), FVector2D(P.X + SlotSize * 0.5f, P.Y + SlotSize * 0.5f), FVector2D(SlotSize, SlotSize) * 0.7f, FVector2D(0.5f, 0.5f),
				false, 0.f, MenuGray(0.35f, 0.5f));
			if (bHover)
			{
				Tooltip.bShow = true;
				Tooltip.Title = TBData::SlotNames[Slot];
				Tooltip.TitleColor = MenuRgb(200, 196, 220);
				Tooltip.Add(TEXT("Pusto. Przedmioty znajdziesz w skrzyniach, u bossów i w ofercie sprzedawcy."), MenuGray(1.f));
			}
		}
		DrawTextShadowed(TBData::SlotNames[Slot], P.X + SlotSize * 0.5f, P.Y + SlotSize + 2.f * Scale, 0.6f, MenuRgb(190, 180, 220), true);
		Buttons.Add({ FVector2D(P.X, P.Y), FVector2D(P.X + SlotSize, P.Y + SlotSize), ETBUiAction::EquippedSlot, Slot });
	}

	// ---- plecak
	const float BagX = DollX + DollW + 40.f * Scale;
	const float Cell = 90.f * Scale;
	const float Gap = 10.f * Scale;
	DrawTextShadowed(FString::Printf(TEXT("PLECAK  %d/%d"), Game->GetBag().Num(), TBData::BagSize), BagX + (Cell + Gap) * 3.f, DollTop - 4.f * Scale, 1.f,
		MenuRgb(255, 220, 120), true);
	const float GridTop = DollTop + TextHeight(1.f) + 4.f * Scale;
	for (int32 Index = 0; Index < TBData::BagSize; ++Index)
	{
		const float CX = BagX + (Index % 6) * (Cell + Gap);
		const float CY = GridTop + (Index / 6) * (Cell + Gap);
		const bool bHover = IsMouseOver(CX, CY, Cell, Cell);
		if (Game->GetBag().IsValidIndex(Index))
		{
			const FTBItem& Item = Game->GetBag()[Index];
			DrawItemIcon(Item, CX, CY, Cell, bHover, SelectedBag == Index);
			if (bHover)
			{
				ItemTooltip(Item, false);
			}
			Buttons.Add({ FVector2D(CX, CY), FVector2D(CX + Cell, CY + Cell), ETBUiAction::BagItem, Index });
		}
		else
		{
			DrawRectColor(CX, CY, Cell, Cell, MenuRgb(20, 16, 34, 0.8f), MenuRgb(12, 8, 22, 0.8f));
			DrawFrame(CX, CY, Cell, Cell, 1.f * Scale, MenuRgb(70, 62, 100));
		}
	}

	// ---- zaznaczony przedmiot i przyciski
	const float ActionY = GridTop + 5.f * (Cell + Gap) + 10.f * Scale;
	const float ActionW = 6.f * (Cell + Gap) - Gap;
	const FTBItem* Selected = nullptr;
	if (Game->GetBag().IsValidIndex(SelectedBag))
	{
		Selected = &Game->GetBag()[SelectedBag];
	}
	else if (SelectedSlot >= 0 && Game->GetEquipped(SelectedSlot).bValid)
	{
		Selected = &Game->GetEquipped(SelectedSlot);
	}
	DrawRectColor(BagX, ActionY, ActionW, PY + PH - 70.f * Scale - ActionY, MenuRgb(30, 24, 54, 0.9f), MenuRgb(16, 12, 30, 0.9f));
	if (Selected)
	{
		DrawTextShadowed(Selected->Name, BagX + 20.f * Scale, ActionY + 10.f * Scale, FitScale(Selected->Name, 0.95f, ActionW - 40.f * Scale), RarityColor(Selected->Rarity), false);
		const float BH = (36.f + 10.f * TextMul) * Scale;
		const float BY = ActionY + 20.f * Scale + TextHeight(0.95f);
		if (SelectedSlot >= 0)
		{
			MenuButton(TEXT("ZDEJMIJ"), BagX + 20.f * Scale, BY, 200.f * Scale, BH, ETBUiAction::InventoryAction, 1, MenuRgb(150, 110, 60));
		}
		else
		{
			MenuButton(TEXT("ZAŁÓŻ"), BagX + 20.f * Scale, BY, 200.f * Scale, BH, ETBUiAction::InventoryAction, 0, MenuRgb(70, 170, 80));
			MenuButton(FString::Printf(TEXT("SPRZEDAJ  %d zł"), Selected->Value), BagX + 240.f * Scale, BY, 280.f * Scale, BH, ETBUiAction::InventoryAction, 2, MenuRgb(160, 120, 40));
		}
	}
	else
	{
		DrawWrapped(TEXT("Kliknij przedmiot, żeby go zaznaczyć. Najedź myszką, żeby zobaczyć statystyki."), BagX + ActionW * 0.5f, ActionY + 20.f * Scale,
			ActionW - 40.f * Scale, 0.75f, MenuRgb(190, 180, 220));
	}

	// ---- statystyki postaci
	const float StatX = BagX + ActionW + 30.f * Scale;
	const float StatW = PX + PW - 30.f * Scale - StatX;
	DrawRectColor(StatX, DollTop, StatW, PH - 180.f * Scale, MenuRgb(30, 24, 54, 0.9f), MenuRgb(16, 12, 30, 0.9f));
	float SY = DollTop + 10.f * Scale;
	DrawTextShadowed(TEXT("POSTAĆ"), StatX + StatW * 0.5f, SY, 1.f, MenuRgb(255, 220, 120), true);
	SY += TextHeight(1.f) + 4.f * Scale;
	int32 LineCount = 4;
	for (int32 Stat = 0; Stat < TBData::StatCount; ++Stat)
	{
		LineCount += FMath::IsNearlyZero(Game->Stat(Stat)) ? 0 : 1;
	}
	for (int32 Bit = 0; Bit < TBData::FlagCount; ++Bit)
	{
		LineCount += Bit != 14 && Game->HasFlag(1u << Bit) ? 1 : 0;
	}
	const float LineScale = LineCount > 28 ? 0.54f : (LineCount > 22 ? 0.6f : 0.68f);   // dużo cech = mniejsze pismo, ale wszystkie widać
	auto Line = [&](const FString& Text, const FLinearColor& Color)
	{
		if (SY < DollTop + PH - 200.f * Scale)
		{
			DrawTextShadowed(Text, StatX + 16.f * Scale, SY, FitScale(Text, LineScale, StatW - 32.f * Scale), Color, false);
			SY += TextHeight(LineScale);
		}
	};
	Line(FString::Printf(TEXT("Poziom %d  (%d/%d XP)"), Game->GetLevel(), Game->GetXp(), Game->GetXpToNext()), MenuRgb(170, 230, 255));
	Line(FString::Printf(TEXT("Zdrowie %d / %d"), FMath::CeilToInt(Game->GetHealth()), FMath::RoundToInt(Game->GetMaxHealth())), MenuRgb(255, 140, 130));
	Line(FString::Printf(TEXT("Krytyk %d%%, siła x%.1f"), FMath::RoundToInt(Game->GetCritChance() * 100.f), Game->GetCritMultiplier()), MenuRgb(255, 210, 100));
	Line(FString::Printf(TEXT("Mikstury %d/%d"), Game->GetPotions(), Game->GetMaxPotions()), MenuRgb(255, 150, 170));
	SY += 6.f * Scale;
	for (int32 Stat = 0; Stat < TBData::StatCount; ++Stat)
	{
		if (!FMath::IsNearlyZero(Game->Stat(Stat)))
		{
			Line(StatLine(Stat, Game->Stat(Stat)), MenuRgb(150, 240, 150));
		}
	}
	for (int32 Bit = 0; Bit < TBData::FlagCount; ++Bit)
	{
		if (Bit != 14 && Game->HasFlag(1u << Bit))
		{
			Line(TBData::FlagNames[Bit], MenuRgb(255, 200, 100));
		}
	}
}

// ------------------------------------------------------------------ ruletka

void ATBHUD::DrawRouletteMenu()
{
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("HAZARDZISTA"), PX, PY, PW, PH, 1760.f, 1010.f);
	DrawSprite(Art(TEXT("fx_coin")), FVector2D(PX + 60.f * Scale, PY + 50.f * Scale), FVector2D(44.f, 44.f) * Scale, FVector2D(0.5f, 0.5f));
	DrawTextShadowed(FString::Printf(TEXT("%d złota"), Game->GetGold()), PX + 92.f * Scale, PY + 30.f * Scale, 1.3f, MenuRgb(255, 210, 80), false);
	DrawGambleTabs(PX, PY, PW);
	PY += 60.f * Scale;   // zawartość zakładki pod przyciskami
	PH -= 60.f * Scale;
	if (GambleTab == 1)
	{
		DrawBlackjackTab(PX, PY, PW, PH);
		return;
	}
	if (GambleTab == 2)
	{
		DrawDiceTab(PX, PY, PW, PH);
		return;
	}
	if (GambleTab == 3)
	{
		DrawCupsTab(PX, PY, PW, PH);
		return;
	}
	if (GambleTab == 4)
	{
		DrawSlotsTab(PX, PY, PW, PH);
		return;
	}
	if (GambleTab == 5)
	{
		DrawSnailsTab(PX, PY, PW, PH);
		return;
	}

	// ---- koło
	const float WheelSize = FMath::Min(640.f * Scale, PH - 200.f * Scale);
	const FVector2D WheelCenter(PX + 60.f * Scale + WheelSize * 0.5f, PY + 120.f * Scale + WheelSize * 0.5f);
	const float Seg = 360.f / TBData::RoulettePockets;
	const bool bSpinning = Game->IsRouletteSpinning();
	const int32 Result = Game->GetRouletteResult();
	int32 ResultIndex = 0;
	for (int32 Index = 0; Index < TBData::RoulettePockets; ++Index)
	{
		if (TBData::RouletteOrder[Index] == Result)
		{
			ResultIndex = Index;
		}
	}
	const float FinalAngle = 360.f * 6.f - ResultIndex * Seg;
	float WheelAngle = FMath::Fmod(RealTime * 6.f, 360.f);
	float BallAngle = 0.f;
	float BallRadius = WheelSize * 0.37f;
	if (bSpinning)
	{
		const float T = FMath::Clamp(static_cast<float>(RealTime - Game->GetRouletteSpinStart()) / ATBTowerGame::RouletteSpinTime, 0.f, 1.f);
		const float Ease = 1.f - FMath::Pow(1.f - T, 3.f);
		WheelAngle = FinalAngle * Ease;
		BallAngle = -1440.f * (1.f - Ease);   // kulka krąży w drugą stronę i staje u góry, pod wskaźnikiem
		BallRadius = FMath::Lerp(WheelSize * 0.46f, WheelSize * 0.37f, FMath::Clamp((T - 0.5f) * 2.f, 0.f, 1.f));
		// tykanie przy każdej kieszeni pod wskaźnikiem
		const int32 Pocket = FMath::RoundToInt(FMath::Fmod(FMath::Fmod(-WheelAngle, 360.f) + 360.f, 360.f) / Seg) % TBData::RoulettePockets;
		if (Pocket != LastRoulettePocket)
		{
			LastRoulettePocket = Pocket;
			PlayUiSound(TEXT("roulette_tick"));
		}
	}
	else if (Result >= 0)
	{
		WheelAngle = FinalAngle;
	}
	DrawSprite(Art(TEXT("fx_glow")), WheelCenter, FVector2D(WheelSize, WheelSize) * 1.25f, FVector2D(0.5f, 0.5f), false, 0.f, MenuRgb(255, 190, 80, 0.25f), SE_BLEND_Additive);
	DrawSprite(Art(TEXT("roulette_wheel")), WheelCenter, FVector2D(WheelSize, WheelSize), FVector2D(0.5f, 0.5f), false, WheelAngle);
	if (bSpinning || Result >= 0)
	{
		const float Rad = FMath::DegreesToRadians(BallAngle - 90.f);
		DrawSprite(Art(TEXT("roulette_ball")), WheelCenter + FVector2D(FMath::Cos(Rad), FMath::Sin(Rad)) * BallRadius, FVector2D(30.f, 30.f) * Scale, FVector2D(0.5f, 0.5f));
	}
	DrawSprite(Art(TEXT("ui_pointer")), FVector2D(WheelCenter.X, WheelCenter.Y - WheelSize * 0.5f - 4.f * Scale), FVector2D(54.f, 54.f) * Scale, FVector2D(0.5f, 0.6f));

	// ---- wynik
	const float RX = WheelCenter.X + WheelSize * 0.5f + 60.f * Scale;
	const float RW = PX + PW - 50.f * Scale - RX;
	float Y = PY + 110.f * Scale;
	if (!bSpinning && Result >= 0)
	{
		const bool bRed = TBData::IsRed(Result);
		const FLinearColor NumberColor = Result == 0 ? MenuRgb(40, 170, 80) : (bRed ? MenuRgb(210, 40, 45) : MenuRgb(30, 26, 34));
		DrawSprite(Art(TEXT("fx_blob")), FVector2D(RX + 60.f * Scale, Y + 55.f * Scale), FVector2D(110.f, 110.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, MenuGray(1.f));
		DrawSprite(Art(TEXT("fx_blob")), FVector2D(RX + 60.f * Scale, Y + 55.f * Scale), FVector2D(100.f, 100.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, NumberColor);
		DrawTextShadowed(FString::FromInt(Result), RX + 60.f * Scale, Y + 55.f * Scale - TextHeight(1.6f) * 0.5f, 1.6f, MenuGray(1.f), true);
		const int32 Net = Game->GetRouletteLastWin();
		DrawTextShadowed(Net > 0 ? FString::Printf(TEXT("WYGRANA  +%d zł"), Net) : FString::Printf(TEXT("PRZEGRANA  %d zł"), Net), RX + 140.f * Scale, Y + 30.f * Scale, 1.4f,
			Net > 0 ? MenuRgb(120, 255, 120) : MenuRgb(255, 110, 100), false);
	}
	else if (bSpinning)
	{
		DrawTextShadowed(TEXT("Koło się kręci..."), RX, Y + 30.f * Scale, 1.4f, MenuRgb(255, 230, 150, 0.7f + 0.3f * FMath::Sin(RealTime * 8.f)), false);
	}
	else
	{
		DrawWrapped(TEXT("Wybierz stawkę, potem kliknij, na co stawiasz. Zero wypłaca x36!"), RX + RW * 0.5f, Y + 20.f * Scale, RW, 0.9f, MenuGray(1.f));
	}
	Y += 130.f * Scale;

	// historia
	DrawTextShadowed(TEXT("Ostatnie:"), RX, Y, 0.75f, MenuRgb(190, 180, 220), false);
	float HX = RX + 140.f * Scale * TextMul;
	for (int32 Number : Game->GetRouletteHistory())
	{
		const FLinearColor Dot = Number == 0 ? MenuRgb(40, 170, 80) : (TBData::IsRed(Number) ? MenuRgb(210, 40, 45) : MenuRgb(40, 36, 44));
		DrawSprite(Art(TEXT("fx_blob")), FVector2D(HX, Y + TextHeight(0.75f) * 0.5f), FVector2D(40.f, 40.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Dot);
		DrawTextShadowed(FString::FromInt(Number), HX, Y + TextHeight(0.75f) * 0.5f - TextHeight(0.55f) * 0.5f, 0.55f, MenuGray(1.f), true);
		HX += 46.f * Scale;
	}
	Y += TextHeight(0.75f) + 24.f * Scale;

	// stawka (wspólna dla ruletki, blackjacka i kości)
	Y = DrawStakeChips(RX, Y, RW, !bSpinning);

	// zakłady
	DrawTextShadowed(TEXT("POSTAW NA:"), RX, Y, 1.f, MenuRgb(255, 220, 120), false);
	Y += TextHeight(1.f) + 6.f * Scale;
	const float BetW = (RW - 10.f * Scale) * 0.5f;
	const float BetH = (40.f + 12.f * TextMul) * Scale;
	for (int32 Bet = 0; Bet < TBData::BetCount; ++Bet)
	{
		const float BX = RX + (Bet % 2) * (BetW + 10.f * Scale);
		const float BY = Y + (Bet / 2) * (BetH + 10.f * Scale);
		FLinearColor Base = MenuRgb(60, 60, 90);
		if (Bet == TBData::BetRed)
		{
			Base = MenuRgb(190, 35, 40);
		}
		else if (Bet == TBData::BetBlack)
		{
			Base = MenuRgb(40, 36, 46);
		}
		else if (Bet == TBData::BetZero)
		{
			Base = MenuRgb(40, 150, 70);
		}
		const bool bHover = MenuButton(FString::Printf(TEXT("%s  x%d"), TBData::RouletteBetNames[Bet], TBData::RouletteBetPayout[Bet]), BX, BY, BetW, BetH,
			ETBUiAction::RouletteBet, Bet, Base, !bSpinning && Game->GetGold() > 0);
		if (bHover)
		{
			Tooltip.bShow = true;
			Tooltip.Title = TBData::RouletteBetNames[Bet];
			Tooltip.TitleColor = MenuRgb(255, 215, 90);
			Tooltip.Add(FString::Printf(TEXT("Wygrana zwraca stawkę razy %d. Zero przegrywa wszystkie zakłady poza ZERO."), TBData::RouletteBetPayout[Bet]), MenuGray(1.f));
			if (Game->HasFlag(TBData::FlagLucky))
			{
				Tooltip.Add(TEXT("Szczęściarz: wygrane +25%!"), MenuRgb(150, 240, 150));
			}
		}
	}
}

// ------------------------------------------------------------------ kliknięcia

void ATBHUD::HandleScroll(float Direction)
{
	if (!Game.IsValid() || FMath::IsNearlyZero(Direction))
	{
		return;
	}
	if (Game->GetOpenMenu() == ETBMenu::Wizard)
	{
		if (TreeZoom <= 0.f)
		{
			return;   // drzewko jeszcze się nie narysowało
		}
		// przybliżenie w stronę kursora
		const float Before = TreeZoom;
		TreeZoom = FMath::Clamp(TreeZoom * (Direction > 0.f ? 1.18f : 0.85f), 0.22f, 1.5f);
		const FVector2D FromMid = Mouse - FVector2D(Center.X, Center.Y);
		TreePan += FromMid * (1.0 / (Before * Scale) - 1.0 / (TreeZoom * Scale));
	}
	else if (Game->GetOpenMenu() == ETBMenu::Inventory)
	{
		RackPage = FMath::Max(0, RackPage + (Direction > 0.f ? -1 : 1));
		PlayUiSound(TEXT("ui_click"));
	}
}

void ATBHUD::HandleRightClick()
{
	if (Game.IsValid() && Game->GetOpenMenu() == ETBMenu::Wizard && HoveredSkill >= 0)
	{
		Game->RefundNode(HoveredSkill);
	}
}

bool ATBHUD::HandleClick(const FVector2D& ScreenPosition)
{
	if (!Game.IsValid() || !Game->IsMenuOpen())
	{
		return false;
	}
	if (Game->GetOpenMenu() == ETBMenu::Qte)
	{
		Game->QtePress(4);   // klik działa jak spacja
		return true;
	}
	for (int32 ButtonIndex = Buttons.Num() - 1; ButtonIndex >= 0; --ButtonIndex)
	{
		const FTBUIButton& Button = Buttons[ButtonIndex];
		if (ScreenPosition.X < Button.Min.X || ScreenPosition.X > Button.Max.X || ScreenPosition.Y < Button.Min.Y || ScreenPosition.Y > Button.Max.Y)
		{
			continue;
		}
		PlayUiSound(TEXT("ui_click"));
		switch (Button.Action)
		{
		case ETBUiAction::Close:
			Game->CloseMenu();
			break;
		case ETBUiAction::WeaponModel:
			Game->BuyOrSelectModel(Button.Index);
			break;
		case ETBUiAction::SpellAction:
			if (Button.Index >= 200)
			{
				Game->SetSecondSpell(Button.Index - 200);
			}
			else if (Button.Index >= 100)
			{
				Game->UpgradeSpell(Button.Index - 100);
			}
			else
			{
				Game->BuySpell(Button.Index);
			}
			break;
		case ETBUiAction::OpenAbilities:
			Game->OpenScreen(ETBMenu::Abilities);
			break;
		case ETBUiAction::AbilityPick:
			PickedAbility = Button.Index;
			break;
		case ETBUiAction::AbilityLearn:
			Game->LearnAbility(Button.Index);
			break;
		case ETBUiAction::AbilitySlot:
			Game->PutInSlot(Button.Index, Game->IsSpellKnown(PickedAbility) ? PickedAbility : Game->GetSkillInSlot(Button.Index));
			break;
		case ETBUiAction::ForgeTab:
			ForgeTab = Button.Index;
			break;
		case ETBUiAction::WeaponGroup:
			WeaponGroupTab = Button.Index;
			break;
		case ETBUiAction::ForgeAction:
			if (Button.Index >= 100)
			{
				Game->InsertRune(Button.Index - 100);
			}
			else if (Button.Index >= 10)
			{
				Game->ForgeItem(Button.Index - 10);
			}
			else if (Button.Index == 1)
			{
				Game->MeltJunk();
			}
			else
			{
				Game->ForgeWeapon();
			}
			break;
		case ETBUiAction::HaggleStart:
			Game->StartHaggle(Button.Index);
			break;
		case ETBUiAction::HaggleHit:
			Game->HaggleStrike();
			break;
		case ETBUiAction::CageMark:
			Game->MarkPrisoner(Button.Index);
			break;
		case ETBUiAction::Reroll:
			Game->RerollOffers();
			break;
		case ETBUiAction::SceneNext:
			Game->SceneAdvance();
			break;
		case ETBUiAction::SceneChoice:
			Game->ChooseScene(Button.Index);
			break;
		case ETBUiAction::VillagerChoice:
			Game->ChooseVillager(Button.Index);
			break;
		case ETBUiAction::StoryEnd:
			Game->ContinueAfterStory();
			break;
		case ETBUiAction::RunMode:
			if (Button.Index == 2 && !bConfirmNewStory)
			{
				bConfirmNewStory = true;   // pierwsze kliknięcie tylko pyta
				break;
			}
			if (AskRunMode < 0 && (Mode->GetSettings().Tutorial == 0 || Button.Index == 2 || (Button.Index == 1 && !Mode->HasStorySave())))
			{
				AskRunMode = Button.Index;   // nowa fabuła albo pierwsza gra: najpierw pytanie o samouczek
				break;
			}
			AskRunMode = -1;
			if (Button.Index == 2)
			{
				Mode->ClearStory();
			}
			bConfirmNewStory = false;
			Mode->EditSettings().RunMode = Button.Index == 0 ? 0 : 1;
			Mode->SaveSettings();
			Game->LeaveTitle();
			break;
		case ETBUiAction::TutorPick:
			if (Button.Index == 2 || AskRunMode < 0)
			{
				CancelTutorialAsk();
				break;
			}
			Game->SetTutorial(Button.Index == 1, true);
			if (AskRunMode == 2)
			{
				Mode->ClearStory();
			}
			bConfirmNewStory = false;
			Mode->EditSettings().RunMode = AskRunMode == 0 ? 0 : 1;
			Mode->SaveSettings();
			AskRunMode = -1;
			Game->LeaveTitle();
			break;
		case ETBUiAction::LessonOff:
			Game->SetTutorial(false, false);
			Game->CloseLesson();
			break;
		case ETBUiAction::DeathPick:
			PickDeath(Button.Index, false);
			break;
		case ETBUiAction::DialogChoice:
			Game->ChooseDialog(Button.Index);
			break;
		case ETBUiAction::DialogNext:
			Game->FinishDialog();
			break;
		case ETBUiAction::CompanionBuy:
			Game->BuyCompanion(Button.Index);
			break;
		case ETBUiAction::CompanionToggle:
			Game->ToggleCompanion(Button.Index);
			break;
		case ETBUiAction::EnergyBuy:
			Game->BuyEnergy(Button.Index);
			break;
		case ETBUiAction::ShopTab:
			ShopTab = Button.Index;
			break;
		case ETBUiAction::DifficultyPick:
			Mode->EditSettings().Difficulty = Button.Index;
			Mode->SaveSettings();
			break;
		case ETBUiAction::HelpPage:
			HelpPage += Button.Index;
			break;
		case ETBUiAction::RiddleAnswer:
			Game->AnswerRiddle(Button.Index);
			break;
		case ETBUiAction::WandererAction:
			if (Button.Index == 0)
			{
				Game->AcceptWandererQuest();
			}
			else
			{
				Game->DeclineWandererQuest();
			}
			break;
		case ETBUiAction::Item:
			Game->BuyItem(Button.Index);
			break;
		case ETBUiAction::Skill:
			Game->LearnSkill(Button.Index);
			break;
		case ETBUiAction::Command:
			switch (Button.Index)
			{
			case ETBUiCommand::Play: Game->LeaveTitle(); break;
			case ETBUiCommand::Resume: Game->CloseMenu(); break;
			case ETBUiCommand::Settings: Game->OpenScreen(ETBMenu::Settings); break;
			case ETBUiCommand::Help: Game->OpenScreen(ETBMenu::Help); break;
			case ETBUiCommand::MainMenu: Game->SaveBeforeExit(); Mode->ReturnToTitle(); break;
			case ETBUiCommand::Quit: Game->SaveBeforeExit(); Mode->QuitGame(); break;
			case ETBUiCommand::Back: Game->HandleEscape(); break;
			case ETBUiCommand::Restart: Mode->RestartRun(); break;
			case ETBUiCommand::Inventory: Game->OpenScreen(ETBMenu::Inventory); break;
			case ETBUiCommand::Skills: Game->OpenScreen(ETBMenu::Wizard); break;
			default: break;
			}
			break;
		case ETBUiAction::Setting:
			ApplySettingChange(Button.Index / 10, Button.Index % 10 - 1);
			break;
		case ETBUiAction::RouletteBet:
			Game->PlaceRouletteBet(Button.Index);
			LastRoulettePocket = -1;
			break;
		case ETBUiAction::RouletteStake:
			if (Button.Index == -1)
			{
				Game->SetRouletteStake(FMath::Max(1, Game->GetGold() / 2));
			}
			else if (Button.Index == -2)
			{
				Game->SetRouletteStake(FMath::Max(1, Game->GetGold()));
			}
			else
			{
				Game->SetRouletteStake(Button.Index);
			}
			break;
		case ETBUiAction::BagItem:
			SelectedBag = SelectedBag == Button.Index ? -1 : Button.Index;
			SelectedSlot = -1;
			break;
		case ETBUiAction::EquippedSlot:
			SelectedSlot = (SelectedSlot == Button.Index || !Game->GetEquipped(Button.Index).bValid) ? -1 : Button.Index;
			SelectedBag = -1;
			break;
		case ETBUiAction::InventoryAction:
			if (Button.Index == 0)
			{
				Game->EquipFromBag(SelectedBag);
			}
			else if (Button.Index == 1)
			{
				Game->Unequip(SelectedSlot);
			}
			else
			{
				Game->SellBagItem(SelectedBag);
			}
			SelectedBag = -1;
			SelectedSlot = -1;
			break;
		case ETBUiAction::ShopOffer:
			Game->BuyOffer(Button.Index);
			break;
		case ETBUiAction::SkillTab:
			SkillTab = Button.Index;
			break;
		case ETBUiAction::ClassPick:
			Game->Promote(Button.Index);
			break;
		case ETBUiAction::MasterAction:
			if (Button.Index == 0)
			{
				Game->ResetClass();
			}
			else if (Button.Index == 1)
			{
				Game->RespecSkills();
			}
			else
			{
				Game->OpenScreen(ETBMenu::Classes);
			}
			break;
		case ETBUiAction::CaseClaim:
			Game->ClaimCase();
			break;
		case ETBUiAction::GambleTab:
			if (!IsGambling())
			{
				GambleTab = Button.Index;
			}
			break;
		case ETBUiAction::Blackjack:
			if (Button.Index == 0)
			{
				LastBJLanded = 0;
				Game->BJDeal();
			}
			else if (Button.Index == 1)
			{
				Game->BJHit();
			}
			else if (Button.Index == 2)
			{
				Game->BJStand();
			}
			else
			{
				Game->BJDouble();
			}
			break;
		case ETBUiAction::DiceBet:
			Game->RollDice(Button.Index);
			break;
		case ETBUiAction::CupStart:
			Game->PlayCups();
			break;
		case ETBUiAction::CupPick:
			Game->PickCup(Button.Index);
			break;
		case ETBUiAction::SlotSpin:
			Game->SpinSlots();
			break;
		case ETBUiAction::SnailBet:
			Game->RaceSnails(Button.Index);
			break;
		default:
			break;
		}
		break;
	}
	if (Game->GetOpenMenu() == ETBMenu::Wizard && ScreenPosition.Y > 90.f * Scale && HoveredSkill < 0)
	{
		bPanning = true;   // łapiesz tło drzewka i przesuwasz
		PanStart = TreePan;
		PanMouse = Mouse;
	}
	return true;  // przy otwartym menu kliknięcie nigdy nie atakuje
}
