// Tower Brawler – v25: karty samouczka, kroki na starcie, tabliczka awansu, pytanie o samouczek i okno śmierci.
#include "TBHUD.h"

#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

namespace
{
	FLinearColor TutRgb(int32 R, int32 G, int32 B, float A = 1.f) { return FLinearColor(FMath::Pow(R / 255.f, 2.2f), FMath::Pow(G / 255.f, 2.2f), FMath::Pow(B / 255.f, 2.2f), A); }
	FLinearColor TutGray(float V, float A = 1.f) { return FLinearColor(V, V, V, A); }
	float TutPop(float T) { T = FMath::Clamp(T, 0.f, 1.f); return 1.f + 2.4f * FMath::Pow(T - 1.f, 3.f) + 1.4f * FMath::Pow(T - 1.f, 2.f); }
}

float ATBHUD::DrawWideKey(const TCHAR* Letter, float X, float Y, float KeySize, const FLinearColor& Face)
{
	// klawisz o szerokości dopasowanej do napisu; X to lewa krawędź, Y środek. Zwraca szerokość
	const float LetterScale = KeySize / 52.f;
	float LW = 0.f;
	float LH = 0.f;
	MeasureText(Letter, LW, LH, LetterScale);
	const float KeyW = FMath::Max(KeySize, LW + KeySize * 0.5f);
	const float B = KeySize * 0.06f;
	const float Drop = FMath::Fmod(RealTime, 1.1f) < 0.3f ? B * 1.6f : 0.f;   // klawisz sam się wciska
	const float Top = Y - KeySize * 0.5f;
	DrawRectColor(X - B, Top - B, KeyW + 2.f * B, KeySize + 4.f * B, TutRgb(8, 4, 14), TutRgb(8, 4, 14));
	DrawRectColor(X, Top, KeyW, KeySize + 2.f * B, Face * 0.5f, Face * 0.5f);
	DrawRectColor(X, Top + Drop, KeyW, KeySize, Face, Face * 0.82f);
	DrawRectColor(X, Top + Drop, KeyW, B, FMath::Lerp(Face, FLinearColor::White, 0.55f), FMath::Lerp(Face, FLinearColor::White, 0.55f));
	DrawPixelText(Letter, X + (KeyW - LW) * 0.5f, Y - 18.f * LetterScale + Drop, LetterScale, TutGray(1.f), true);
	return KeyW;
}

// ------------------------------------------------------------------ karta samouczka

void ATBHUD::DrawLessonCard()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const TBData::FLesson& Lesson = TBData::Lessons[FMath::Clamp(Game->GetCurrentLesson(), 0, TBData::LessonCount - 1)];
	const float In = TutPop((RealTime - MenuOpenedAt) * 3.4f);
	DrawRectColor(0.f, 0.f, W, H, TutRgb(10, 6, 22, 0.55f), TutRgb(20, 8, 34, 0.72f));
	const float SheetW = FMath::Min(1180.f * Scale, W * 0.94f);
	const float SheetH = FMath::Min((430.f + 190.f * TextMul) * Scale, H * 0.92f);
	const float X = (W - SheetW) * 0.5f;
	const float Y = (H - SheetH) * 0.5f + (1.f - In) * H;
	const bool bLevel = Game->GetCurrentLesson() == TBData::LessonLevel;
	if (bLevel)
	{
		// awans świętujemy promieniami zza kartki
		DrawSprite(Art(TEXT("fx_glow")), FVector2D(W * 0.5f, H * 0.5f), FVector2D(1900.f, 1300.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, TutRgb(255, 200, 80, 0.4f + 0.12f * FMath::Sin(RealTime * 5.f)), SE_BLEND_Additive);
	}
	DrawParchment(X, Y, SheetW, SheetH);
	float HeadW = 0.f;
	float HeadH = 0.f;
	MeasureText(Lesson.Head, HeadW, HeadH, 2.9f * Scale);
	const float HeadScale = 2.9f * FMath::Min(1.f, (SheetW - 150.f * Scale) / FMath::Max(1.f, HeadW));   // tytuł zawsze mieści się na kartce
	DrawPixelText3D(Lesson.Head, W * 0.5f, Y + 40.f * Scale, HeadScale * Scale, TutRgb(255, 246, 220), TutRgb(210, 70, 50), TutRgb(90, 24, 30), 6);

	// obrazek
	const float Icon = 210.f * Scale;
	const float IX = X + 60.f * Scale;
	const float IY = Y + 170.f * Scale;
	DrawRectColor(IX - 7.f * Scale, IY - 7.f * Scale, Icon + 14.f * Scale, Icon + 14.f * Scale, TutRgb(110, 66, 44), TutRgb(86, 48, 36));
	DrawRectColor(IX, IY, Icon, Icon, TutRgb(90, 66, 120), TutRgb(46, 30, 74));
	if (FTBArt* Picture = Art(Lesson.Icon))
	{
		const float Fit = Icon * 0.86f / FMath::Max(1, FMath::Max(Picture->GetSizeX(), Picture->GetSizeY()));
		DrawSprite(Picture, FVector2D(IX + Icon * 0.5f, IY + Icon * 0.5f + FMath::Sin(RealTime * 2.4f) * 5.f * Scale), FVector2D(Picture->GetSizeX(), Picture->GetSizeY()) * Fit, FVector2D(0.5f, 0.5f));
	}
	const float TX = IX + Icon + 40.f * Scale;
	DrawParagraph(Lesson.Text, TX, IY - 6.f * Scale, X + SheetW - 60.f * Scale - TX, 1.02f, TutRgb(66, 32, 26));

	// klawisz i co robi
	const float BH = (46.f + 14.f * TextMul) * Scale;
	const float KeySize = 84.f * Scale;
	const float KeyY = Y + SheetH - BH - 100.f * Scale;
	const float KeyW = DrawWideKey(Lesson.Key, IX, KeyY, KeySize, bLevel ? TutRgb(70, 170, 90) : TutRgb(80, 110, 200));
	float KeyTextScale = 1.15f;
	float KW = 0.f;
	float KH = 0.f;
	const float KeyRoom = X + SheetW - 60.f * Scale - (IX + KeyW + 28.f * Scale);
	MeasureText(Lesson.KeyText, KW, KH, KeyTextScale * Scale * TextMul);
	KeyTextScale *= FMath::Min(1.f, KeyRoom / FMath::Max(1.f, KW));
	DrawPixelText(Lesson.KeyText, IX + KeyW + 28.f * Scale, KeyY - TextHeight(KeyTextScale) * 0.5f, KeyTextScale * Scale * TextMul, TutRgb(176, 40, 36), false);

	const float Row = Y + SheetH - BH - 26.f * Scale;
	MenuButton(TEXT("WYŁĄCZ SAMOUCZEK"), IX, Row, 380.f * Scale, BH, ETBUiAction::LessonOff, 0, TutRgb(120, 90, 80));
	MenuButton(bLevel ? TEXT("PÓŹNIEJ  (W)") : TEXT("JASNE  (W)"), X + SheetW - 420.f * Scale, Row, 360.f * Scale, BH, ETBUiAction::Close, 0, TutRgb(70, 160, 80));
}

// ------------------------------------------------------------------ lewa strona ekranu: kroki i awans

void ATBHUD::DrawTutorPanel()
{
	if (Game->IsMenuOpen() || Mode->IsGameOver())
	{
		return;
	}
	const float X = 26.f * Scale;
	const float StepW = (330.f + 170.f * TextMul) * Scale;
	const float Pad = 18.f * Scale;
	const auto Panel = [&](float BX, float BY, float BoxW, float BoxH, const FLinearColor& Edge)
	{
		DrawRectColor(BX - 5.f * Scale, BY - 5.f * Scale, BoxW + 10.f * Scale, BoxH + 10.f * Scale, TutRgb(10, 4, 16, 0.9f), TutRgb(10, 4, 16, 0.9f));
		DrawRectColor(BX, BY, BoxW, BoxH, TutRgb(58, 40, 86, 0.92f), TutRgb(32, 22, 54, 0.92f));
		DrawRectColor(BX, BY, BoxW, 5.f * Scale, Edge, Edge);
	};

	// awans: tabliczka z klawiszem zamiast suchego komunikatu
	const float Toast = Time - Game->GetLevelToastTime();
	const float ToastLife = 7.f;
	const float ToastKey = 46.f * Scale;
	const float ToastH = TextHeight(1.15f) + 2.f * (ToastKey + 14.f * Scale) + 40.f * Scale;
	const float ToastY = 420.f * Scale;
	if (Toast >= 0.f && Toast < ToastLife)
	{
		const float Slide = (1.f - TutPop(Toast * 3.f)) + FMath::Max(0.f, Toast - ToastLife + 0.4f) / 0.4f;
		const FString Head = FString::Printf(TEXT("AWANSOWAŁEŚ! Poziom %d"), Game->GetLevel());
		const FString Tree = Game->GetSkillPoints() > 0 ? FString::Printf(TEXT("odpal drzewko (punkty: %d)"), Game->GetSkillPoints()) : FString(TEXT("drzewko umiejętności"));
		const FString Powers = Game->GetAbilityPoints() > 0 ? FString::Printf(TEXT("naucz się mocy (punkty: %d)"), Game->GetAbilityPoints()) : FString(TEXT("umiejętności"));
		float HeadW = 0.f;
		float TreeW = 0.f;
		float PowerW = 0.f;
		float AnyH = 0.f;
		MeasureText(Head, HeadW, AnyH, 1.05f * Scale * TextMul);
		MeasureText(Tree, TreeW, AnyH, 0.85f * Scale * TextMul);
		MeasureText(Powers, PowerW, AnyH, 0.85f * Scale * TextMul);
		const float BoxW = 2.f * Pad + FMath::Max(HeadW, FMath::Max(TreeW, PowerW) + ToastKey + 16.f * Scale) + 6.f * Scale;   // tyle, ile zajmuje tekst
		const float BX = X - Slide * (BoxW + 60.f * Scale);
		DrawSprite(Art(TEXT("fx_glow")), FVector2D(BX + BoxW * 0.5f, ToastY + ToastH * 0.5f), FVector2D(BoxW * 1.5f, ToastH * 2.f), FVector2D(0.5f, 0.5f), false, 0.f, TutRgb(255, 190, 60, 0.3f), SE_BLEND_Additive);
		Panel(BX, ToastY, BoxW, ToastH, TutRgb(255, 210, 90));
		DrawTextShadowed(Head, BX + Pad, ToastY + 14.f * Scale, 1.05f, TutRgb(255, 225, 120), false);
		float RowY = ToastY + 22.f * Scale + TextHeight(1.15f) + ToastKey * 0.5f;
		float KeyW = DrawWideKey(TEXT("T"), BX + Pad, RowY, ToastKey, TutRgb(70, 170, 90));
		DrawTextShadowed(Tree, BX + Pad + KeyW + 16.f * Scale, RowY - TextHeight(0.85f) * 0.5f, 0.85f, TutGray(1.f), false);
		RowY += ToastKey + 14.f * Scale;
		KeyW = DrawWideKey(TEXT("J"), BX + Pad, RowY, ToastKey, TutRgb(80, 110, 200));
		DrawTextShadowed(Powers, BX + Pad + KeyW + 16.f * Scale, RowY - TextHeight(0.85f) * 0.5f, 0.85f, TutGray(1.f), false);
	}

	const int32 Step = Game->GetTutorStep();
	if (Step < 0 || Game->IsBossActive() || Game->IsInRoom() || Time - StoryBannerTime < 4.5f)   // nazwa poziomu ma pierwszeństwo
	{
		return;
	}
	const float DoneAge = Time - Game->GetTutorDoneTime();
	const float Y = 190.f * Scale;
	const float KeySize = 54.f * Scale;
	const FLinearColor Edge = DoneAge < 0.6f ? FMath::Lerp(TutRgb(140, 255, 150), TutRgb(110, 170, 255), DoneAge / 0.6f) : TutRgb(110, 170, 255);
	const float BoxH = TextHeight(0.75f) + KeySize + 3.f * TextHeight(0.8f) + 56.f * Scale;
	Panel(X, Y, StepW, BoxH, Edge);
	if (Step >= TBData::TutorStepCount)
	{
		DrawTextShadowed(TEXT("SAMOUCZEK ZALICZONY!"), X + Pad, Y + 14.f * Scale, 0.95f, TutRgb(150, 255, 160), false);
		DrawParagraph(TEXT("Umiesz już więcej niż połowa wsi. Teraz do góry! Resztę podpowiem po drodze."), X + Pad, Y + 24.f * Scale + TextHeight(0.95f), StepW - 2.f * Pad, 0.8f, TutGray(1.f));
		return;
	}
	const TBData::FTutorStep& Now = TBData::TutorSteps[Step];
	DrawTextShadowed(FString::Printf(TEXT("SAMOUCZEK  %d / %d"), Step + 1, TBData::TutorStepCount), X + Pad, Y + 14.f * Scale, 0.75f, TutRgb(170, 210, 255), false);
	const float KeyY = Y + 26.f * Scale + TextHeight(0.75f) + KeySize * 0.5f;
	const float First = DrawWideKey(Now.Key, X + Pad, KeyY, KeySize, TutRgb(80, 110, 200));
	if (Now.Key2)
	{
		DrawWideKey(Now.Key2, X + Pad + First + 14.f * Scale, KeyY, KeySize, TutRgb(80, 110, 200));
	}
	DrawParagraph(Now.Text, X + Pad, KeyY + KeySize * 0.5f + 16.f * Scale, StepW - 2.f * Pad, 0.8f, TutGray(1.f));
}

// ------------------------------------------------------------------ pytanie o samouczek (na ekranie tytułowym)

void ATBHUD::DrawTutorialAsk()
{
	const float W = Canvas->ClipX;
	const float BoxW = 980.f * Scale;
	const float BoxH = (330.f + 130.f * TextMul) * Scale;
	const float X = (W - BoxW) * 0.5f;
	const float Y = 400.f * Scale;
	DrawParchment(X, Y, BoxW, BoxH);
	DrawPixelText(TEXT("Pierwszy raz w wieży?"), X + 60.f * Scale, Y + 36.f * Scale, 1.6f * Scale * TextMul, TutRgb(176, 40, 36), false);
	DrawParagraph(TEXT("Samouczek pokaże sterowanie, a potem podpowie, gdy trafisz na coś nowego: awans, obóz, rozmowę, uwięzionych albo bossa. Wyłączysz go w każdej chwili."),
		X + 60.f * Scale, Y + 52.f * Scale + TextHeight(1.6f), BoxW - 120.f * Scale, 0.95f, TutRgb(66, 32, 26));
	const float BH = (52.f + 14.f * TextMul) * Scale;
	const float BW = (BoxW - 150.f * Scale) * 0.5f;
	const float Row = Y + BoxH - BH - 34.f * Scale;
	MenuButton(TEXT("TAK, POKAŻ MI"), X + 60.f * Scale, Row, BW, BH, ETBUiAction::TutorPick, 1, TutRgb(70, 160, 80));
	MenuButton(TEXT("NIE, UMIEM CHODZIĆ"), X + 90.f * Scale + BW, Row, BW, BH, ETBUiAction::TutorPick, 0, TutRgb(80, 90, 170));
	MenuButton(TEXT("WRÓĆ  (ESC)"), W * 0.5f - 160.f * Scale, Y + BoxH + 24.f * Scale, 320.f * Scale, BH * 0.86f, ETBUiAction::TutorPick, 2, TutRgb(120, 60, 70));
}

bool ATBHUD::CancelTutorialAsk()
{
	const bool bWas = AskRunMode >= 0;
	AskRunMode = -1;
	bConfirmNewStory = false;
	return bWas;
}

// ------------------------------------------------------------------ okno śmierci

void ATBHUD::PickDeath(int32 Pick, bool bFromKey)
{
	if (!Game.IsValid() || !Mode.IsValid() || Game->GetOpenMenu() != ETBMenu::Death || RealTime - MenuOpenedAt < 0.7f)
	{
		return;   // chwila zwłoki, żeby nie wybrać przypadkiem w ferworze walki
	}
	if (bFromKey)
	{
		PlayUiSound(TEXT("ui_click"));
	}
	const bool bReturn = Game->CanReturnFromDeath();
	if (Pick == 0 && !bReturn)
	{
		Pick = 1;   // nie ma dokąd wracać: zostaje nowa gra
	}
	if (Pick == 0)
	{
		Game->ReturnFromDeath();
	}
	else if (Pick == 1)
	{
		if (bReturn && !bConfirmRestart)
		{
			bConfirmRestart = true;   // pierwsze naciśnięcie tylko pyta
			return;
		}
		if (Game->IsStoryRun())
		{
			Mode->ClearStory();
		}
		Mode->RestartRun();
	}
	else
	{
		if (Game->IsStoryRun())
		{
			Game->ReturnFromDeath();   // wyjście do menu nie omija kary
			Game->SaveBeforeExit();
		}
		Mode->ReturnToTitle();
	}
}

void ATBHUD::DrawGameOverScreen()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	if (DeathShownAt < 0.f)
	{
		DeathShownAt = RealTime;
	}
	const float Age = RealTime - DeathShownAt;
	const float In = FMath::Clamp(Age / 0.6f, 0.f, 1.f);
	DrawRectColor(0.f, 0.f, W, H, FLinearColor(0.08f, 0.f, 0.02f, 0.55f * In), FLinearColor(0.02f, 0.f, 0.04f, 0.88f * In));
	DrawSprite(Art(TEXT("fx_glow")), FVector2D(W * 0.5f, H * 0.22f), FVector2D(W * 0.9f, H * 0.6f), FVector2D(0.5f, 0.5f), false, 0.f, TutRgb(255, 40, 30, 0.25f * In), SE_BLEND_Additive);

	// napis 3D spada z góry i odbija się
	const float Drop = In < 1.f ? (1.f - In) * (1.f - In) * -400.f * Scale : FMath::Abs(FMath::Sin(Age * 2.f)) * -6.f * Scale * FMath::Exp(-(Age - 0.6f));
	const float Shake = Age < 0.9f && Age > 0.55f ? FMath::Sin(Age * 90.f) * 8.f * Scale : 0.f;
	DrawPixelText3D(TEXT("POLEGŁEŚ!"), W * 0.5f + Shake, 74.f * Scale + Drop, 5.2f * Scale, TutRgb(255, 120, 80), TutRgb(200, 30, 40), TutRgb(110, 10, 30), 10);
	static const TCHAR* Subtitles[] = { TEXT("Wieża wygrała tym razem."), TEXT("Nawet kot jest zawiedziony."), TEXT("Upadek był... widowiskowy."), TEXT("Wędrowiec widział wszystko."), TEXT("Krowa udaje, że nie patrzyła.") };
	DrawTextShadowed(Subtitles[(FMath::Abs(Mode->GetScore()) + Game->GetKillCount()) % UE_ARRAY_COUNT(Subtitles)], W * 0.5f, 306.f * Scale, 1.15f, TutRgb(255, 200, 190, In), true);

	const bool bOpen = Game->GetOpenMenu() == ETBMenu::Death;
	const float Top = 390.f * Scale;
	const float Tall = H - Top - 50.f * Scale;
	const float Gap = 36.f * Scale;
	const float LeftW = 700.f * Scale;
	const float RightW = 900.f * Scale;
	const float LX = (W - LeftW - RightW - Gap) * 0.5f;
	const float RX = LX + LeftW + Gap;
	const auto Panel = [&](float X, float PanelW, const FLinearColor& Edge)
	{
		DrawRectColor(X - 6.f * Scale, Top - 6.f * Scale, PanelW + 12.f * Scale, Tall + 12.f * Scale, TutRgb(10, 4, 16, In), TutRgb(10, 4, 16, In));
		DrawRectColor(X, Top, PanelW, Tall, TutRgb(50, 30, 60, 0.96f * In), TutRgb(28, 16, 36, 0.96f * In));
		DrawRectColor(X, Top, PanelW, 5.f * Scale, Edge, Edge);
	};

	// tablica wyników
	Panel(LX, LeftW, TutRgb(255, 190, 110, In));
	constexpr int32 Rows = 7;
	const float RowScale = 0.92f;
	const float RowH = (Tall - 40.f * Scale) / Rows;
	const int32 Class = Game->GetCurrentClass();
	const FString Labels[Rows] = { TEXT("Najwyższe piętro"), TEXT("Wynik"), TEXT("Poziom"), TEXT("Klasa"), TEXT("Trudność"), TEXT("Pokonani wrogowie"), TEXT("Pogłaskane koty") };
	const FString Values[Rows] = {
		FString::Printf(TEXT("%d%s"), Mode->GetHighestFloor(), Mode->IsNewRecord() ? TEXT(" REKORD!") : TEXT("")),
		FString::FromInt(Mode->GetScore()), FString::FromInt(Game->GetLevel()), FString(TBData::Classes[Class].Name), FString(Game->Difficulty().Name), FString::FromInt(Game->GetKillCount()),
		FString::FromInt(Game->GetCatPets()) };
	for (int32 Row = 0; Row < Rows; ++Row)
	{
		const float Appear = FMath::Clamp((Age - 0.4f - Row * 0.06f) / 0.25f, 0.f, 1.f);
		const float RY = Top + 20.f * Scale + Row * RowH;
		if (Row % 2 == 0)
		{
			DrawRectColor(LX + 16.f * Scale, RY, LeftW - 32.f * Scale, RowH, TutRgb(255, 255, 255, 0.05f * Appear), TutRgb(255, 255, 255, 0.05f * Appear));
		}
		const float TY = RY + (RowH - TextHeight(RowScale)) * 0.5f;
		DrawTextShadowed(Labels[Row], LX + 34.f * Scale, TY, RowScale, TutRgb(210, 200, 235, Appear), false);
		float VW = 0.f;
		float VH = 0.f;
		MeasureText(Values[Row], VW, VH, RowScale * Scale * TextMul);
		const bool bRecord = Row == 0 && Mode->IsNewRecord();
		DrawTextShadowed(Values[Row], LX + LeftW - 34.f * Scale - VW, TY, RowScale,
			bRecord ? TutRgb(255, 150, 60, Appear * (0.75f + 0.25f * FMath::Sin(RealTime * 6.f))) : (Row == 3 ? ClassColor(Class) * FLinearColor(1, 1, 1, Appear) : TutRgb(255, 225, 140, Appear)), false);
	}

	// wybór: co dalej
	Panel(RX, RightW, TutRgb(140, 220, 150, In));
	if (!bOpen)
	{
		return;   // bohater jeszcze pada
	}
	const float BX = RX + 40.f * Scale;
	const float BW = RightW - 80.f * Scale;
	const float BH = (54.f + 14.f * TextMul) * Scale;
	float Y = Top + 26.f * Scale;
	const bool bReturn = Game->CanReturnFromDeath();
	const bool bTale = Game->IsStoryRun();
	const FString Back = !bReturn ? FString(TEXT("NIE MASZ JESZCZE OBOZU"))
		: (bTale ? FString::Printf(TEXT("WRÓĆ NA PIĘTRO %d  (E)"), Game->GetReturnFloor()) : FString::Printf(TEXT("WRÓĆ DO OBOZU, PIĘTRO %d  (E)"), Game->GetReturnFloor()));
	MenuButton(Back, BX, Y, BW, BH, ETBUiAction::DeathPick, 0, TutRgb(60, 150, 75), bReturn);
	Y += BH + 14.f * Scale;
	if (bReturn)
	{
		FString Items = TEXT("nic, bo nic nie masz");
		if (Game->GetDeathBag() > 0)
		{
			Items = FString::Printf(TEXT("cały plecak (rzeczy: %d)"), Game->GetDeathBag());
		}
		else if (Game->GetDeathSlot() >= 0)
		{
			Items = Game->GetEquipped(Game->GetDeathSlot()).Name;
		}
		FString Cost = FString::Printf(TEXT("Tracisz: %s"), *Items);
		if (Game->GetDeathGold() > 0)
		{
			Cost += FString::Printf(TEXT(", %d złota"), Game->GetDeathGold());
		}
		if (Game->GetDeathXp() > 0)
		{
			Cost += FString::Printf(TEXT(", %d doświadczenia"), Game->GetDeathXp());
		}
		Y = DrawParagraph(Cost + TEXT("."), BX, Y, BW, 0.88f, TutRgb(255, 150, 130)) + 4.f * Scale;
		DrawParagraph(Game->GetDeathSlot() >= 0 ? TEXT("Plecak był pusty, więc wieża ściąga rzecz z ciebie. Broń, poziom i umiejętności zostają.") : TEXT("Zostaje: broń, założone rzeczy, poziom i umiejętności."), BX, Y, BW, 0.88f, TutRgb(170, 240, 180));
	}
	else
	{
		DrawParagraph(TEXT("Pierwszy obóz stoi na piętrze 25. Dotrzyj tam, a po śmierci będzie dokąd wracać."), BX, Y, BW, 0.88f, TutRgb(220, 210, 240));
	}
	const float LowY = Top + Tall - 2.f * BH - 44.f * Scale;
	const FString Again = bConfirmRestart ? FString(bTale ? TEXT("SKASUJE CAŁĄ FABUŁĘ! NA PEWNO?  (R)") : TEXT("NA PEWNO OD ZERA?  (R)")) : FString(bReturn ? TEXT("ZACZNIJ OD NOWA  (R)") : TEXT("JESZCZE RAZ  (E)"));
	MenuButton(Again, BX, LowY, BW, BH, ETBUiAction::DeathPick, 1, bReturn ? (bConfirmRestart ? TutRgb(200, 40, 40) : TutRgb(150, 60, 60)) : TutRgb(60, 150, 75));
	MenuButton(TEXT("MENU GŁÓWNE  (ESC)"), BX, LowY + BH + 16.f * Scale, BW, BH, ETBUiAction::DeathPick, 2, TutRgb(80, 70, 120));
}
