// Tower Brawler – v24: ekrany nowych QTE, kubki, jednoręki bandyta, wyścig ślimaków, zlecenie na wejściu i kartki z dziennika.
#include "TBHUD.h"

#include "Engine/Canvas.h"
#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

namespace
{
	FLinearColor PlayRgb(int32 R, int32 G, int32 B, float A = 1.f) { return FLinearColor(FMath::Pow(R / 255.f, 2.2f), FMath::Pow(G / 255.f, 2.2f), FMath::Pow(B / 255.f, 2.2f), A); }
	FLinearColor PlayGray(float V, float A = 1.f) { return FLinearColor(V, V, V, A); }
	float PlayEase(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
	float PlayPop(float T) { T = FMath::Clamp(T, 0.f, 1.f); return 1.f + 2.4f * FMath::Pow(T - 1.f, 3.f) + 1.4f * FMath::Pow(T - 1.f, 2.f); }
}

// ------------------------------------------------------------------ QTE

void ATBHUD::DrawKeyCap(const TCHAR* Letter, float X, float Y, float KeySize, bool bDown, const FLinearColor& Face)
{
	const float B = KeySize * 0.06f;
	const float Drop = bDown ? B * 1.6f : 0.f;
	DrawRectColor(X - KeySize * 0.5f - B, Y - KeySize * 0.5f - B, KeySize + 2.f * B, KeySize + 4.f * B, PlayRgb(8, 4, 14), PlayRgb(8, 4, 14));
	DrawRectColor(X - KeySize * 0.5f, Y - KeySize * 0.5f, KeySize, KeySize + 2.f * B, Face * 0.5f, Face * 0.5f);
	DrawRectColor(X - KeySize * 0.5f, Y - KeySize * 0.5f + Drop, KeySize, KeySize, Face, Face * 0.82f);
	DrawRectColor(X - KeySize * 0.5f, Y - KeySize * 0.5f + Drop, KeySize, B, FMath::Lerp(Face, FLinearColor::White, 0.55f), FMath::Lerp(Face, FLinearColor::White, 0.55f));
	const float LetterScale = KeySize / 48.f;
	float LW = 0.f;
	float LH = 0.f;
	MeasureText(Letter, LW, LH, LetterScale);
	DrawPixelText(Letter, X - LW * 0.5f, Y - 18.f * LetterScale + Drop, LetterScale, PlayGray(1.f), true);
}

void ATBHUD::DrawSpeedLines(const FVector2D& Focus, const FLinearColor& Color, float Power)
{
	const float W = Canvas->ClipX;
	for (int32 Line = 0; Line < 34; ++Line)
	{
		const float Seed = FMath::Frac(FMath::Sin(Line * 91.7f) * 4375.5f + 1.f);
		const float A = Line * 0.1848f + Seed * 0.12f;
		const FVector2D Way(FMath::Cos(A), FMath::Sin(A));
		const float Start = W * (0.2f + 0.14f * Seed + 0.03f * FMath::Sin(RealTime * 21.f + Line * 2.f));
		DrawStreak(Focus + Way * W * 0.8f, Way, W * 0.8f - Start, W * (0.006f + 0.016f * Seed), FLinearColor(Color.R, Color.G, Color.B, Power * (0.35f + 0.65f * Seed)));
	}
}

void ATBHUD::DrawQteKind()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const int32 State = Game->GetQteState();
	const float Flash = Game->GetQteFlash();
	const uint8 Kind = Game->GetQteKind();
	const bool bWon = Game->IsQteWon();
	const float Letterbox = 86.f * Scale;
	const FVector2D Mid(0.5f, 0.5f);
	const FVector2D Jolt(Flash < 0.f ? FMath::Sin(RealTime * 80.f) * 14.f * Scale : 0.f, 0.f);
	const float Intro = State == 0 ? PlayPop((1.f - Game->GetQteRatio()) * 2.2f) : 1.f;
	const TCHAR* Title = TEXT("");
	const TCHAR* Hint = TEXT("");
	FLinearColor Accent = PlayRgb(255, 190, 80);

	if (Kind == TBData::QteMash)
	{
		Title = TEXT("WNYKI!");
		Hint = TEXT("Wyrwij nogę! Wciskaj na zmianę A i D.");
		Accent = PlayRgb(255, 120, 70);
		DrawRectColor(0.f, 0.f, W, H, PlayRgb(30, 10, 24, 0.86f), PlayRgb(70, 20, 24, 0.9f));
		const float Value = Game->GetQteValue();
		const uint8 Last = Game->GetQteLastKey();
		const float Pull = (Last == 1 ? -1.f : (Last == 3 ? 1.f : 0.f)) * (Flash > 0.f ? 26.f : 10.f) * Scale;
		const FVector2D Spot(W * 0.5f, H * 0.74f);
		DrawSprite(Art(TEXT("fx_glow")), Spot - FVector2D(0.f, 120.f * Scale), FVector2D(1000.f, 700.f) * Scale, Mid, false, 0.f, PlayRgb(255, 90, 50, 0.28f + 0.3f * Value), SE_BLEND_Additive);
		DrawKnightLayers(State == 2 && bWon ? TEXT("knight_jump") : (Last == 1 ? TEXT("knight_teeter_0") : (Last == 3 ? TEXT("knight_teeter_1") : TEXT("knight_hurt"))), Spot + FVector2D(Pull, State == 2 && bWon ? -90.f * Scale : 0.f), FVector2D(440.f, 440.f) * Scale, false, 0.f, PlayGray(1.f));
		const float Open = State == 2 && bWon ? 1.f : Value * 0.7f;
		DrawSprite(Art(Open > 0.55f ? TEXT("trap_bear_0") : TEXT("trap_bear_1")), Spot + FVector2D(Pull * 0.3f, 30.f * Scale), FVector2D(400.f, 220.f) * Scale, FVector2D(0.5f, 0.9f), false, Pull * 0.08f / Scale);
		if (State == 1)
		{
			DrawKeyCap(TEXT("A"), W * 0.5f - 380.f * Scale, H * 0.5f, 170.f * Scale, Last == 1, Last == 1 ? PlayRgb(110, 90, 130) : PlayRgb(255, 190, 70));
			DrawKeyCap(TEXT("D"), W * 0.5f + 380.f * Scale, H * 0.5f, 170.f * Scale, Last == 3, Last == 3 ? PlayRgb(110, 90, 130) : PlayRgb(255, 190, 70));
			DrawPixelBar(W * 0.5f - 330.f * Scale, 150.f * Scale, 660.f * Scale, 46.f * Scale, Value, 0.f, PlayRgb(255, 220, 90), PlayRgb(240, 120, 40));
			DrawPixelBar(W * 0.5f - 330.f * Scale, 214.f * Scale, 660.f * Scale, 14.f * Scale, Game->GetQteRatio(), 0.f, PlayRgb(120, 200, 255), PlayRgb(60, 110, 200));
		}
	}
	else if (Kind == TBData::QteFinisher)
	{
		Title = TEXT("DOBIJ GO!");
		Hint = TEXT("Uderz (W, SPACJA albo klik), gdy pierścień pokryje się z kołem.");
		Accent = PlayRgb(255, 70, 70);
		DrawRectColor(0.f, 0.f, W, H, PlayRgb(24, 6, 30, 0.88f), PlayRgb(90, 10, 30, 0.92f));
		const FVector2D Target(W * 0.5f, H * 0.47f);
		DrawSpeedLines(Target, PlayRgb(255, 150, 90), State == 1 ? 0.5f : 0.8f);
		const float Lunge = State == 2 && bWon ? PlayEase((1.f - Game->GetQteRatio()) * 3.f) : (Flash > 0.f ? Flash : 0.f);
		DrawKnightLayers(State == 2 && bWon ? TEXT("knight_dash") : TEXT("knight_brace"), FVector2D(W * (0.2f + 0.3f * Lunge), H * 0.86f), FVector2D(520.f, 520.f) * Scale, false, 0.f, PlayGray(1.f), TEXT("a"));
		const FTBBoss& Boss = Game->GetBoss();
		FString Frame;
		FVector2D Size(330.f, 264.f);
		FVector2D Pivot(0.5f, 0.98f);
		if (!GreatBossFrame(Boss, Frame, Size, Pivot))
		{
			static const TCHAR* Frames[] = { TEXT("boss_rat_1"), TEXT("boss_golem_2"), TEXT("boss_witch_1"), TEXT("sphinx_1"), TEXT("boss_foot_3"), TEXT("boss_frost_3"), TEXT("boss_lock_3") };
			static const FVector2D Sizes[] = { FVector2D(330.f, 264.f), FVector2D(340.f, 340.f), FVector2D(250.f, 250.f), FVector2D(400.f, 333.f), FVector2D(250.f, 297.f), FVector2D(300.f, 317.f), FVector2D(360.f, 380.f) };
			const int32 Index = FMath::Clamp<int32>(Boss.Type, 0, 6);
			Frame = Frames[Index];
			Size = Sizes[Index];
			Pivot = FVector2D(0.5f, 0.98f);
		}
		FTBBend Bend;
		Bend.Lean = Flash > 0.f || (State == 2 && bWon) ? 40.f : -8.f + 8.f * FMath::Sin(RealTime * 2.f);
		Bend.Lift = 5.f * FMath::Sin(RealTime * 5.f);
		const FVector2D BossPos = FVector2D(W * 0.78f, H * 0.86f) + Jolt * 0.5f + FVector2D(Flash > 0.f ? FMath::Sin(RealTime * 90.f) * 12.f * Scale : 0.f, 0.f);
		DrawSprite(Art(TEXT("fx_glow")), BossPos - FVector2D(0.f, 220.f * Scale), FVector2D(900.f, 800.f) * Scale, Mid, false, 0.f, PlayRgb(255, 60, 60, 0.4f), SE_BLEND_Additive);
		DrawSpriteBent(Art(*Frame), BossPos, Size * 1.75f * Scale, Pivot, true, State == 2 && bWon ? 16.f * PlayEase((1.f - Game->GetQteRatio()) * 2.f) : 0.f, Flash > 0.f ? FLinearColor(1.8f, 1.5f, 1.4f, 1.f) : PlayGray(1.f), Bend);
		if (State == 1)
		{
			const float Full = 640.f * Scale;
			const float Value = Game->GetQteValue();
			const bool bHot = FMath::Abs(Value - 0.3f) < Game->GetQteWidth() * 0.55f;
			DrawSprite(Art(TEXT("fx_glow")), Target, FVector2D(Full, Full) * 0.62f, Mid, false, 0.f, bHot ? PlayRgb(120, 255, 130, 0.85f) : PlayRgb(255, 210, 90, 0.4f), SE_BLEND_Additive);
			for (int32 Ring = 0; Ring < 3; ++Ring)
			{
				DrawSprite(Art(TEXT("fx_ring")), Target, FVector2D(Full, Full) * (0.3f + 0.006f * Ring), Mid, false, 0.f, bHot ? PlayRgb(140, 255, 150) : PlayRgb(255, 236, 170), SE_BLEND_Additive);
				DrawSprite(Art(TEXT("fx_ring")), Target, FVector2D(Full, Full) * (FMath::Max(0.05f, Value) + 0.008f * Ring), Mid, false, 0.f, PlayRgb(255, 90, 90), SE_BLEND_Additive);
			}
			DrawSprite(Art(TEXT("icon_w_sword")), Target, FVector2D(110.f, 110.f) * Scale, Mid, false, 45.f);
		}
		for (int32 Hit = 0; Hit < Game->GetQteNeed(); ++Hit)
		{
			const FVector2D Pip(W * 0.5f + (Hit - 1) * 84.f * Scale, H - Letterbox - 60.f * Scale);
			DrawRectColor(Pip.X - 30.f * Scale, Pip.Y - 30.f * Scale, 60.f * Scale, 60.f * Scale, PlayRgb(10, 4, 16), PlayRgb(10, 4, 16));
			DrawRectColor(Pip.X - 24.f * Scale, Pip.Y - 24.f * Scale, 48.f * Scale, 48.f * Scale, Hit < Game->GetQteHits() ? PlayRgb(120, 240, 120) : PlayRgb(70, 50, 90), Hit < Game->GetQteHits() ? PlayRgb(50, 160, 70) : PlayRgb(50, 34, 70));
		}
	}
	else if (Kind == TBData::QteLock)
	{
		Title = TEXT("ZAMEK!");
		Hint = TEXT("Kliknij (W, SPACJA albo myszka), gdy wytrych jest na zielonym polu. Trzy razy.");
		DrawRectColor(0.f, 0.f, W, H, PlayRgb(20, 14, 40, 0.88f), PlayRgb(60, 40, 14, 0.92f));
		const FVector2D Lock = FVector2D(W * 0.5f, H * 0.42f) + Jolt;
		for (int32 Ray = 0; Ray < 10; ++Ray)
		{
			const float A = Ray * 0.628f + RealTime * 0.25f;
			DrawStreak(Lock, FVector2D(-FMath::Cos(A), -FMath::Sin(A)), 620.f * Scale, 90.f * Scale, PlayRgb(255, 210, 90, 0.16f));
		}
		DrawSprite(Art(TEXT("fx_glow")), Lock, FVector2D(760.f, 760.f) * Scale, Mid, false, 0.f, PlayRgb(255, 200, 80, 0.45f), SE_BLEND_Additive);
		const float Bump = Flash > 0.f ? 1.f + 0.12f * Flash / 0.3f : 1.f;
		const bool bOpen = State == 2 && bWon;
		DrawSprite(Art(TEXT("qte_lock")), Lock, FVector2D(384.f, 416.f) * Bump * Scale, Mid, false, bOpen ? FMath::Sin(RealTime * 30.f) * 6.f : FMath::Sin(RealTime * 2.f) * 2.f);
		if (bOpen)
		{
			for (int32 Coin = 0; Coin < 26; ++Coin)
			{
				const float T = (1.f - Game->GetQteRatio()) * 1.1f;
				const float A = Coin * 2.399f;
				DrawSprite(Art(TEXT("fx_coin")), Lock + FVector2D(FMath::Cos(A) * 700.f * T, FMath::Sin(A) * 420.f * T - 300.f * T + 900.f * T * T) * Scale, FVector2D(44.f * FMath::Abs(FMath::Cos(T * 12.f + Coin)) + 6.f, 44.f) * Scale, Mid);
			}
		}
		if (State == 1)
		{
			const float BarW = 860.f * Scale;
			const float BarX = (W - BarW) * 0.5f;
			const float BarY = H * 0.71f;
			const float BarH = 64.f * Scale;
			DrawRectColor(BarX - 8.f * Scale, BarY - 8.f * Scale, BarW + 16.f * Scale, BarH + 16.f * Scale, PlayRgb(10, 6, 18), PlayRgb(10, 6, 18));
			DrawRectColor(BarX, BarY, BarW, BarH, PlayRgb(86, 64, 112), PlayRgb(50, 36, 74));
			const float ZoneW = BarW * Game->GetQteWidth();
			const float ZoneX = BarX + BarW * Game->GetQteZone() - ZoneW * 0.5f;
			DrawRectColor(ZoneX, BarY, ZoneW, BarH, PlayRgb(140, 255, 130), PlayRgb(50, 170, 70));
			DrawSprite(Art(TEXT("fx_glow")), FVector2D(ZoneX + ZoneW * 0.5f, BarY + BarH * 0.5f), FVector2D(ZoneW * 2.6f, BarH * 3.f), Mid, false, 0.f, PlayRgb(120, 255, 120, 0.4f), SE_BLEND_Additive);
			const float PickX = BarX + BarW * (0.5f + 0.5f * FMath::Sin(Game->GetQtePhase()));
			DrawRectColor(PickX - 7.f * Scale, BarY - 26.f * Scale, 14.f * Scale, BarH + 52.f * Scale, PlayRgb(255, 250, 230), PlayRgb(190, 200, 230));
			DrawRectColor(PickX - 18.f * Scale, BarY + BarH + 20.f * Scale, 36.f * Scale, 34.f * Scale, PlayRgb(200, 70, 60), PlayRgb(120, 30, 40));
			for (int32 Pin = 0; Pin < 3; ++Pin)
			{
				DrawRectColor(W * 0.5f + (Pin - 1) * 90.f * Scale - 26.f * Scale, H * 0.71f + 130.f * Scale, 52.f * Scale, 26.f * Scale, Pin < Game->GetQteHits() ? PlayRgb(140, 255, 130) : PlayRgb(70, 50, 90), Pin < Game->GetQteHits() ? PlayRgb(50, 170, 70) : PlayRgb(46, 32, 64));
			}
		}
	}
	else
	{
		Title = TEXT("DESZCZ GRATÓW!");
		Hint = TEXT("Uciekaj spod cieni! A i D zmieniają miejsce.");
		Accent = PlayRgb(120, 200, 255);
		DrawRectColor(0.f, 0.f, W, H, PlayRgb(20, 20, 54, 0.9f), PlayRgb(70, 40, 90, 0.92f));
		for (int32 Drop = 0; Drop < 40; ++Drop)
		{
			const float X = FMath::Frac(Drop * 0.6180f) * W;
			const float Y = FMath::Frac(Drop * 0.37f + RealTime * (1.4f + 0.02f * Drop)) * H * 1.3f - 0.2f * H;
			DrawStreak(FVector2D(X, Y), FVector2D(0.f, 1.f), 160.f * Scale, 6.f * Scale, PlayRgb(180, 210, 255, 0.35f));
		}
		const float Ground = H * 0.82f;
		DrawRectColor(0.f, Ground, W, H - Ground, PlayRgb(110, 74, 60), PlayRgb(50, 30, 40));
		DrawRectColor(0.f, Ground, W, 12.f * Scale, PlayRgb(190, 130, 90), PlayRgb(190, 130, 90));
		auto LaneX = [&](int32 Lane) { return W * 0.5f + (Lane - 1) * 360.f * Scale; };
		static const TCHAR* Grats[4] = { TEXT("qte_piano"), TEXT("qte_barrel"), TEXT("trap_boot"), TEXT("icon_cow") };
		static const FVector2D GratSizes[4] = { FVector2D(288.f, 246.f), FVector2D(192.f, 192.f), FVector2D(264.f, 180.f), FVector2D(240.f, 240.f) };
		for (const FTBJunk& Grat : Game->GetJunk())
		{
			const float Near = FMath::Clamp(Grat.Fall, 0.f, 1.f);
			const float X = LaneX(Grat.Lane);
			DrawSprite(Art(TEXT("fx_blob")), FVector2D(X, Ground + 34.f * Scale), FVector2D(300.f, 70.f) * (0.35f + 0.65f * Near) * Scale, Mid, false, 0.f, FLinearColor(0.f, 0.f, 0.f, 0.35f + 0.4f * Near));
			if (Grat.Fall < 1.f)
			{
				DrawSprite(Art(TEXT("fx_ring")), FVector2D(X, Ground + 34.f * Scale), FVector2D(340.f, 90.f) * Scale, Mid, false, 0.f, PlayRgb(255, 70, 60, 0.4f + 0.5f * Near), SE_BLEND_Additive);
			}
		}
		const FVector2D Hero(LaneX(Game->GetQteLane()), Ground + 40.f * Scale);
		QteHeroX = State == 0 || QteHeroX <= 0.f ? static_cast<float>(Hero.X) : FMath::Lerp(QteHeroX, static_cast<float>(Hero.X), FMath::Clamp(GetWorld()->GetDeltaSeconds() * 18.f, 0.f, 1.f));
		const float Slip = static_cast<float>(Hero.X) - QteHeroX;
		DrawKnightLayers(Flash < 0.f ? TEXT("knight_splat") : (FMath::Abs(Slip) > 30.f * Scale ? TEXT("knight_dash") : (FMath::Fmod(RealTime, 0.4f) < 0.2f ? TEXT("knight_look_0") : TEXT("knight_crouch"))), FVector2D(QteHeroX, Hero.Y), FVector2D(330.f, 330.f) * Scale, Slip < 0.f, 0.f, PlayGray(1.f));
		for (const FTBJunk& Grat : Game->GetJunk())
		{
			const float X = LaneX(Grat.Lane);
			const float Fall = FMath::Clamp(Grat.Fall, 0.f, 1.f);
			const float Bounce = Grat.Fall > 1.f ? FMath::Sin(FMath::Clamp((Grat.Fall - 1.f) / 0.25f, 0.f, 1.f) * PI) * 60.f * Scale : 0.f;
			const float Y = FMath::Lerp(-260.f * Scale, Ground + 44.f * Scale, Fall * Fall) - Bounce;
			const float Alpha = Grat.Fall > 1.f ? FMath::Clamp((1.25f - Grat.Fall) / 0.12f, 0.f, 1.f) : 1.f;
			if (Alpha > 0.f)
			{
				DrawSprite(Art(Grats[Grat.Kind % 4]), FVector2D(X, Y - GratSizes[Grat.Kind % 4].Y * 0.5f * Scale), GratSizes[Grat.Kind % 4] * Scale, Mid, false, Grat.Kind == 1 ? RealTime * 300.f : FMath::Sin(RealTime * 9.f + Grat.Lane) * 7.f, PlayGray(1.f, Alpha));
			}
			if (Grat.Fall > 1.f && Grat.Fall < 1.2f)
			{
				const float T = (Grat.Fall - 1.f) / 0.2f;
				DrawSprite(Art(TEXT("fx_ring")), FVector2D(X, Ground + 34.f * Scale), FVector2D(700.f, 180.f) * T * Scale, Mid, false, 0.f, PlayRgb(255, 220, 160, 1.f - T), SE_BLEND_Additive);
			}
		}
		if (State == 1)
		{
			DrawKeyCap(TEXT("A"), 150.f * Scale, H * 0.5f, 130.f * Scale, false, PlayRgb(120, 180, 255));
			DrawKeyCap(TEXT("D"), W - 150.f * Scale, H * 0.5f, 130.f * Scale, false, PlayRgb(120, 180, 255));
		}
	}

	// pasy jak w kinie, tytuł wskakuje na ekran
	DrawRectColor(0.f, 0.f, W, Letterbox, PlayRgb(8, 4, 14), PlayRgb(8, 4, 14));
	DrawRectColor(0.f, H - Letterbox, W, Letterbox, PlayRgb(8, 4, 14), PlayRgb(8, 4, 14));
	if (State == 0)
	{
		DrawPixelText3D(Title, W * 0.5f, 130.f * Scale, FMath::Max(0.2f, Intro) * 4.6f * Scale, PlayRgb(255, 250, 230), Accent, PlayRgb(50, 14, 50), 9);
	}
	else if (State == 2)
	{
		static const TCHAR* Good[5] = { TEXT(""), TEXT("WOLNY!"), TEXT("PADŁ!"), TEXT("KLIK!"), TEXT("SUCHO!") };
		static const TCHAR* Bad[5] = { TEXT(""), TEXT("AUĆ!"), TEXT("WSTAŁ..."), TEXT("TRZASK!"), TEXT("PŁASKO...") };
		const int32 Index = FMath::Clamp<int32>(Kind, 0, 4);
		DrawPixelText3D(bWon ? Good[Index] : Bad[Index], W * 0.5f, 150.f * Scale, PlayPop((1.f - Game->GetQteRatio()) * 4.f) * 5.f * Scale, PlayRgb(255, 255, 235), bWon ? PlayRgb(110, 230, 120) : PlayRgb(255, 70, 90), bWon ? PlayRgb(20, 80, 50) : PlayRgb(90, 10, 40), 9);
	}
	DrawTextShadowed(Hint, W * 0.5f, H - Letterbox + 22.f * Scale, 1.f, PlayRgb(255, 236, 210), true);
	if (Flash < 0.f)
	{
		DrawRectColor(0.f, 0.f, W, H, FLinearColor(1.f, 0.05f, 0.05f, 0.35f * -Flash / 0.3f), FLinearColor(1.f, 0.05f, 0.05f, 0.35f * -Flash / 0.3f));
	}
}

// ------------------------------------------------------------------ pergamin: zlecenie i kartki

void ATBHUD::DrawParchment(float X, float Y, float SheetW, float SheetH)
{
	// kartka z postrzępionym brzegiem i cieniem
	DrawRectColor(X + 16.f * Scale, Y + 20.f * Scale, SheetW, SheetH, FLinearColor(0.f, 0.f, 0.f, 0.5f), FLinearColor(0.f, 0.f, 0.f, 0.5f));
	const float Px = 8.f * Scale;
	DrawRectColor(X - Px, Y, SheetW + 2.f * Px, SheetH, PlayRgb(70, 40, 30), PlayRgb(54, 28, 24));
	DrawRectColor(X, Y - Px, SheetW, SheetH + 2.f * Px, PlayRgb(70, 40, 30), PlayRgb(54, 28, 24));
	DrawRectColor(X, Y, SheetW, SheetH, PlayRgb(246, 226, 180), PlayRgb(222, 190, 138));
	for (int32 Tooth = 0; Tooth < 40; ++Tooth)
	{
		const float T = FMath::Frac(FMath::Sin(Tooth * 71.3f) * 951.7f + 1.f);
		const float Side = Tooth % 2 ? 1.f : 0.f;
		DrawRectColor(X + T * (SheetW - 4.f * Px), Y + Side * (SheetH - Px), Px * (1.f + FMath::FloorToFloat(T * 3.f)), Px, PlayRgb(206, 172, 120), PlayRgb(206, 172, 120));
	}
	for (int32 Stain = 0; Stain < 5; ++Stain)
	{
		const float T = FMath::Frac(FMath::Sin(Stain * 17.9f + 3.f) * 713.1f + 1.f);
		DrawSprite(Art(TEXT("fx_blob")), FVector2D(X + SheetW * (0.1f + 0.8f * T), Y + SheetH * FMath::Frac(T * 7.3f)), FVector2D(170.f, 120.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, PlayRgb(150, 100, 50, 0.12f));
	}
}

void ATBHUD::DrawBriefing()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float In = PlayPop((RealTime - MenuOpenedAt) * 3.f);
	DrawRectColor(0.f, 0.f, W, H, PlayRgb(10, 6, 22, 0.72f), PlayRgb(20, 8, 34, 0.86f));
	const float SheetW = FMath::Min(1500.f * Scale, W * 0.94f);
	const float SheetH = FMath::Min(900.f * Scale, H * 0.92f);
	const float X = (W - SheetW) * 0.5f;
	const float Y = (H - SheetH) * 0.5f + (1.f - In) * -H;
	DrawParchment(X, Y, SheetW, SheetH);
	const FLinearColor Ink = PlayRgb(66, 32, 26);
	const FLinearColor Red = PlayRgb(176, 40, 36);
	DrawPixelText3D(TEXT("ZLECENIE"), W * 0.5f, Y + 34.f * Scale, 3.4f * Scale, PlayRgb(255, 246, 220), PlayRgb(210, 70, 50), PlayRgb(90, 24, 30), 6);

	const bool bTale = Game->IsStory();
	struct FStep { const TCHAR* Icon; const TCHAR* Head; const TCHAR* Text; };
	const FStep Tale[4] = {
		{ TEXT("boss_lock_0"), TEXT("CO SIĘ STAŁO?"), TEXT("Czarownik Morwid porwał całą twoją wieś, Kamionkę. Trzyma ludzi w tej wieży i karmi nimi jej Serce.") },
		{ TEXT("icon_w_sword"), TEXT("KIM JESTEŚ?"), TEXT("Jedyną osobą, która akurat była poza domem. Wchodzisz na górę, bo ktoś musi.") },
		{ TEXT("icon_note"), TEXT("CO ROBISZ?"), TEXT("Skaczesz z platformy na platformę. Co 75 pięter drogi pilnuje boss. Po drodze ratujesz więźniów.") },
		{ TEXT("icon_cow"), TEXT("GDZIE KONIEC?"), TEXT("Na szczycie, piętro 1125. Tam jest Serce Wieży, Morwid i krowa sołtysa. Wszystko da się odkręcić.") } };
	const FStep Free[4] = {
		{ TEXT("icon_note"), TEXT("CO TO ZA MIEJSCE?"), TEXT("Wieża bez końca. Rośnie szybciej, niż ktokolwiek potrafi po niej wejść.") },
		{ TEXT("icon_w_sword"), TEXT("CO ROBISZ?"), TEXT("Wchodzisz jak najwyżej: skaczesz po platformach, bijesz potwory i zbierasz coraz lepszy sprzęt.") },
		{ TEXT("icon_potion"), TEXT("NA CO UWAŻAĆ?"), TEXT("Od dołu idzie mgła. Kto stoi za długo, ten znika. Obóz co 25 pięter to bezpieczne miejsce.") },
		{ TEXT("icon_cow"), TEXT("KTO STOI NA DRODZE?"), TEXT("Co 75 pięter boss. Żadnego nie da się zaklikać: patrz, co robi, i używaj umiejętności.") } };
	const FStep* Steps = bTale ? Tale : Free;
	const float CellW = (SheetW - 150.f * Scale) * 0.5f;
	const float Top = Y + 190.f * Scale;
	const float RowH = (SheetH - 380.f * Scale) * 0.5f;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const float Show = PlayEase((RealTime - MenuOpenedAt) * 2.4f - 0.5f - Index * 0.35f);
		const float CX = X + 60.f * Scale + (Index % 2) * (CellW + 30.f * Scale);
		const float CY = Top + (Index / 2) * RowH + (1.f - Show) * 30.f * Scale;
		const float Icon = 130.f * Scale;
		const float Bob = FMath::Sin(RealTime * 2.2f + Index * 1.4f) * 4.f * Scale;
		DrawRectColor(CX - 6.f * Scale, CY - 6.f * Scale, Icon + 12.f * Scale, Icon + 12.f * Scale, PlayRgb(110, 66, 44, Show), PlayRgb(86, 48, 36, Show));
		DrawRectColor(CX, CY, Icon, Icon, PlayRgb(90, 66, 120, Show), PlayRgb(46, 30, 74, Show));
		FTBArt* Picture = Art(Steps[Index].Icon);
		DrawSprite(Picture ? Picture : Art(TEXT("boss_lock_0")), FVector2D(CX + Icon * 0.5f, CY + Icon * 0.5f + Bob), FVector2D(Icon, Icon) * 0.84f, FVector2D(0.5f, 0.5f), false, 0.f, PlayGray(1.f, Show));
		DrawPixelText(Steps[Index].Head, CX + Icon + 26.f * Scale, CY - 4.f * Scale, 1.15f * Scale * TextMul, FLinearColor(Red.R, Red.G, Red.B, Show), false);
		DrawParagraph(Steps[Index].Text, CX + Icon + 26.f * Scale, CY + TextHeight(1.15f) + 2.f * Scale, CellW - Icon - 40.f * Scale, 0.86f, FLinearColor(Ink.R, Ink.G, Ink.B, Show));
	}
	const float LineY = Y + SheetH - 178.f * Scale;
	DrawRectColor(X + 50.f * Scale, LineY, SheetW - 100.f * Scale, 4.f * Scale, PlayRgb(150, 104, 70), PlayRgb(150, 104, 70));
	const FString KeyLine = TEXT("W skok   SPACJA lina   LPM cios   PPM blok   1-5 i R umiejętności   T drzewko   Shift ślizg");
	float KeyW = 0.f;
	float KeyH = 0.f;
	MeasureText(KeyLine, KeyW, KeyH, 0.8f * Scale * TextMul);
	const float KeyFit = FMath::Min(1.f, (SheetW - 120.f * Scale) / FMath::Max(1.f, KeyW));   // klawisze zawsze mieszczą się na kartce
	DrawPixelText(*KeyLine, X + (SheetW - KeyW * KeyFit) * 0.5f, LineY + 18.f * Scale, 0.8f * KeyFit * Scale * TextMul, Ink, false);
	const float BH = (46.f + 14.f * TextMul) * Scale;
	MenuButton(TEXT("WCHODZĘ NA GÓRĘ  (W)"), W * 0.5f - 280.f * Scale, Y + SheetH - BH - 28.f * Scale, 560.f * Scale, BH, ETBUiAction::Close, 0, PlayRgb(70, 160, 80));
}

void ATBHUD::DrawNoteMenu()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const int32 Index = Game->GetOpenNote();
	if (Index < 0 || Index >= TBData::NoteCount)
	{
		return;
	}
	const float In = PlayPop((RealTime - MenuOpenedAt) * 3.2f);
	DrawRectColor(0.f, 0.f, W, H, PlayRgb(10, 6, 22, 0.6f), PlayRgb(20, 8, 34, 0.76f));
	const float SheetW = 1020.f * Scale;
	const float SheetH = 620.f * Scale;
	const float X = (W - SheetW) * 0.5f;
	const float Y = (H - SheetH) * 0.5f + (1.f - In) * H;
	DrawParchment(X, Y, SheetW, SheetH);
	DrawPixelText(TBData::Notes[Index].Title, X + 60.f * Scale, Y + 44.f * Scale, 1.6f * Scale * TextMul, PlayRgb(176, 40, 36), false);
	// pismo pojawia się litera po literze
	const FString Whole(TBData::Notes[Index].Text);
	const int32 Shown = FMath::Clamp(FMath::FloorToInt((RealTime - MenuOpenedAt - 0.3f) * 60.f), 0, Whole.Len());
	DrawParagraph(Whole.Left(Shown), X + 60.f * Scale, Y + 60.f * Scale + TextHeight(1.6f), SheetW - 120.f * Scale, 1.12f, PlayRgb(66, 32, 26));
	DrawPixelText(*FString::Printf(TEXT("Kartki: %d / %d"), Game->CountNotes(), TBData::NoteCount), X + 60.f * Scale, Y + SheetH - 60.f * Scale, 0.8f * Scale * TextMul, PlayRgb(130, 84, 56), false);
	const float BH = (44.f + 12.f * TextMul) * Scale;
	MenuButton(TEXT("DALEJ  (W)"), X + SheetW - 330.f * Scale, Y + SheetH - BH - 30.f * Scale, 270.f * Scale, BH, ETBUiAction::Close, 0, PlayRgb(70, 160, 80));
}

float ATBHUD::DrawParagraph(const FString& Text, float X, float Y, float MaxWidth, float TextScale, const FLinearColor& Color)
{
	// tekst bez cienia, wyrównany do lewej: na papierze lepiej się czyta
	const float Final = TextScale * Scale * TextMul;
	FString Line;
	FString Word;
	auto Flush = [&]()
	{
		DrawPixelText(*Line, X, Y, Final, Color, false);
		Y += TextHeight(TextScale);
		Line = FString();
	};
	for (int32 Index = 0; Index <= Text.Len(); ++Index)
	{
		const TCHAR Letter = Index < Text.Len() ? Text[Index] : TCHAR(' ');
		if (Letter != TCHAR(' '))
		{
			Word.AppendChar(Letter);
			continue;
		}
		const FString Try = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
		float TryW = 0.f;
		float TryH = 0.f;
		MeasureText(Try, TryW, TryH, Final);
		if (TryW > MaxWidth && !Line.IsEmpty())
		{
			Flush();
			Line = Word;
		}
		else
		{
			Line = Try;
		}
		Word = FString();
	}
	if (!Line.IsEmpty())
	{
		Flush();
	}
	return Y;
}

void ATBHUD::DrawNoteDrops()
{
	for (const FTBNote& Drop : Game->GetNoteDrops())
	{
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Drop.Angle);
		const float Top = Drop.Floor * Game->FloorSpacing;
		if (FMath::Cos(Phi) < 0.1f || FMath::Abs(Top - CameraHeight) > ATBTowerGame::ViewHalfHeight + 200.f)
		{
			continue;
		}
		const FVector2D Pos = Project(Game->GetWalkRadius(), Phi, Top + 46.f + FMath::Sin(Time * 2.4f) * 8.f);
		DrawSprite(Art(TEXT("fx_ray")), Project(Game->GetWalkRadius(), Phi, Top), FVector2D(120.f, 300.f) * Scale, FVector2D(0.5f, 1.f), false, 0.f, PlayRgb(255, 226, 150, 0.45f), SE_BLEND_Additive);
		DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(170.f, 170.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, PlayRgb(255, 220, 140, 0.5f), SE_BLEND_Additive);
		DrawSprite(Art(TEXT("prop_note")), Pos, FVector2D(88.f, 96.f) * Scale, FVector2D(0.5f, 0.5f), false, FMath::Sin(Time * 1.7f) * 9.f);
	}
}

// ------------------------------------------------------------------ minigry

void ATBHUD::DrawGameTable(float PX, float PY, float PW, float PH, const FLinearColor& Top, const FLinearColor& Bottom, float& OutX, float& OutY, float& OutW, float& OutH)
{
	OutW = PW - 700.f * Scale;
	OutX = PX + 40.f * Scale;
	OutY = PY + 110.f * Scale;
	OutH = PH - 200.f * Scale;
	DrawRectColor(OutX, OutY, OutW, OutH, Top, Bottom);
	DrawFrame(OutX, OutY, OutW, OutH, 6.f * Scale, PlayRgb(120, 70, 30));
	// żarówki dookoła stołu
	const int32 Bulbs = 22;
	for (int32 Bulb = 0; Bulb < Bulbs; ++Bulb)
	{
		const float T = static_cast<float>(Bulb) / Bulbs;
		const bool bLit = (Bulb + FMath::FloorToInt(RealTime * 5.f)) % 3 == 0;
		for (int32 Edge = 0; Edge < 2; ++Edge)
		{
			const FVector2D Spot(OutX + OutW * (T + 0.5f / Bulbs), Edge ? OutY + OutH : OutY);
			DrawRectColor(Spot.X - 5.f * Scale, Spot.Y - 5.f * Scale, 10.f * Scale, 10.f * Scale, bLit ? PlayRgb(255, 240, 160) : PlayRgb(150, 90, 40), bLit ? PlayRgb(255, 200, 80) : PlayRgb(110, 60, 30));
			if (bLit)
			{
				DrawSprite(Art(TEXT("fx_glow")), Spot, FVector2D(46.f, 46.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, PlayRgb(255, 200, 90, 0.6f), SE_BLEND_Additive);
			}
		}
	}
}

void ATBHUD::DrawGameNet(float X, float Y)
{
	const int32 Net = Game->GetGameNet();
	DrawTextShadowed(Net > 0 ? FString::Printf(TEXT("WYGRANA  +%d zł"), Net) : (Net == 0 ? FString(TEXT("NA ZERO")) : FString::Printf(TEXT("PRZEGRANA  %d zł"), Net)), X, Y, 1.5f, Net > 0 ? PlayRgb(120, 255, 120) : (Net == 0 ? PlayGray(0.9f) : PlayRgb(255, 110, 100)), true);
}

void ATBHUD::DrawCupsTab(float PX, float PY, float PW, float PH)
{
	float TX, TY, TW, TH;
	DrawGameTable(PX, PY, PW, PH, PlayRgb(30, 70, 110, 0.95f), PlayRgb(14, 30, 64, 0.95f), TX, TY, TW, TH);
	const int32 State = Game->GetCupState();
	const float Age = RealTime - static_cast<float>(Game->GetCupStart());
	const float Table = TY + TH * 0.68f;
	DrawRectColor(TX + 20.f * Scale, Table, TW - 40.f * Scale, 60.f * Scale, PlayRgb(150, 94, 54), PlayRgb(92, 52, 34));
	const float Spread = TW * 0.27f;
	// pozycje kubków: miejsce -> który kubek i skąd teraz jedzie
	float X[3] = { -1.f, 0.f, 1.f };
	float Depth[3] = { 0.f, 0.f, 0.f };
	int32 At[3] = { 0, 1, 2 };   // kubek stojący na miejscu
	const TArray<uint8>& Swaps = Game->GetCupSwaps();
	const float Mixing = (Age - ATBTowerGame::CupShow) / ATBTowerGame::CupSwapTime;
	if (State > 0)
	{
		for (int32 Index = 0; Index < Swaps.Num(); ++Index)
		{
			const int32 A = Swaps[Index] == 1 ? 1 : 0;
			const int32 B = Swaps[Index] == 0 ? 1 : 2;
			const float T = State == 1 ? FMath::Clamp(Mixing - Index, 0.f, 1.f) : 1.f;
			if (T <= 0.f)
			{
				break;
			}
			const int32 CupA = At[A];
			const int32 CupB = At[B];
			if (T < 1.f)
			{
				const float S = PlayEase(T);
				X[CupA] = FMath::Lerp(A - 1.f, B - 1.f, S);
				X[CupB] = FMath::Lerp(B - 1.f, A - 1.f, S);
				Depth[CupA] = FMath::Sin(T * PI);
				Depth[CupB] = -FMath::Sin(T * PI);
				break;
			}
			At[A] = CupB;
			At[B] = CupA;
			X[CupA] = B - 1.f;
			X[CupB] = A - 1.f;
		}
	}
	// gdzie jest kulka: w trakcie mieszania pokazujemy ją tylko na początku, na końcu po wybraniu
	const int32 BallSpot = Game->GetCupBall();
	const float Lift = State == 1 ? (Age < 0.75f ? 1.f - PlayEase((Age - 0.4f) / 0.35f) : 0.f) : 0.f;
	const float CupH = 230.f * Scale;
	const float MidX = TX + TW * 0.5f;
	for (int32 Pass = 0; Pass < 3; ++Pass)
	{
		for (int32 Cup = 0; Cup < 3; ++Cup)
		{
			const int32 Layer = Depth[Cup] < -0.01f ? 0 : (Depth[Cup] > 0.01f ? 2 : 1);
			if (Layer != Pass)
			{
				continue;
			}
			const int32 Spot = FMath::RoundToInt(X[Cup]) + 1;
			const bool bChosen = State == 3 && (Spot == Game->GetCupPick() || Spot == BallSpot);
			const bool bHasBall = State == 1 ? Spot == BallSpot && Mixing < 0.f : (State == 3 ? Spot == BallSpot : (State == 0 && Cup == 1));
			const float Up = State == 0 ? (Cup == 1 ? 0.55f + 0.1f * FMath::Sin(RealTime * 2.f) : 0.f) : (bChosen ? PlayPop((RealTime - CupRevealAt) * 3.f) : (bHasBall ? Lift : 0.f));
			const float S = 1.f + 0.14f * Depth[Cup];
			const FVector2D Foot(MidX + X[Cup] * Spread, Table + 34.f * Scale + Depth[Cup] * 26.f * Scale);
			DrawSprite(Art(TEXT("fx_blob")), Foot, FVector2D(230.f, 50.f) * S * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(0.f, 0.f, 0.f, 0.45f));
			if (bHasBall && Up > 0.05f)
			{
				DrawSprite(Art(TEXT("game_ball")), Foot - FVector2D(0.f, 34.f * Scale), FVector2D(76.f, 76.f) * Scale, FVector2D(0.5f, 0.5f));
			}
			DrawSprite(Art(TEXT("game_cup")), Foot - FVector2D(0.f, Up * 150.f * Scale), FVector2D(CupH, CupH) * S, FVector2D(0.5f, 0.97f), false, Up * 14.f * (Cup == 0 ? -1.f : 1.f));
			if (State == 2)
			{
				const bool bHover = IsMouseOver(Foot.X - CupH * 0.45f, Foot.Y - CupH, CupH * 0.9f, CupH);
				DrawSprite(Art(TEXT("fx_glow")), Foot - FVector2D(0.f, CupH * 0.5f), FVector2D(CupH, CupH) * 1.7f, FVector2D(0.5f, 0.5f), false, 0.f, PlayRgb(255, 230, 130, bHover ? 0.6f : 0.18f + 0.1f * FMath::Sin(RealTime * 5.f)), SE_BLEND_Additive);
				Buttons.Add({ FVector2D(Foot.X - CupH * 0.45f, Foot.Y - CupH), FVector2D(Foot.X + CupH * 0.45f, Foot.Y), ETBUiAction::CupPick, Spot });
			}
		}
	}
	if (State != 3)
	{
		CupRevealAt = RealTime;
	}
	DrawTextShadowed(State == 1 ? TEXT("Patrz uważnie...") : (State == 2 ? TEXT("Pod którym? Kliknij kubek.") : TEXT("Trzy kubki, jedna kulka, zero oszustwa.")), MidX, TY + 26.f * Scale, 0.95f, PlayRgb(255, 236, 170), true);
	if (State == 3)
	{
		DrawGameNet(MidX, TY + TH - TextHeight(1.5f) - 16.f * Scale);
	}
	const float RX = TX + TW + 40.f * Scale;
	const float RW = PX + PW - 50.f * Scale - RX;
	const bool bIdle = !Game->IsGameRunning();
	float Y = DrawStakeChips(RX, PY + 110.f * Scale, RW, bIdle);
	const float BH = (46.f + 12.f * TextMul) * Scale;
	MenuButton(TEXT("MIESZAJ!"), RX, Y, RW, BH, ETBUiAction::CupStart, 0, PlayRgb(60, 160, 80), bIdle && Game->GetGold() > 0);
	DrawWrapped(TEXT("Zapamiętaj kubek z kulką i nie spuszczaj go z oka. Trafiony płaci x2,7. Im wyżej w wieży, tym dłużej Lucek miesza."), RX + RW * 0.5f, Y + BH + 20.f * Scale, RW, 0.66f, PlayRgb(200, 196, 220));
}

void ATBHUD::DrawSlotsTab(float PX, float PY, float PW, float PH)
{
	float TX, TY, TW, TH;
	DrawGameTable(PX, PY, PW, PH, PlayRgb(90, 24, 70, 0.95f), PlayRgb(40, 10, 44, 0.95f), TX, TY, TW, TH);
	const float Age = RealTime - static_cast<float>(Game->GetSlotStart());
	const bool bSpin = Game->IsSlotsSpinning();
	const bool bEver = Game->GetSlotStart() > 0.0;
	const float Cell = FMath::Min(TW * 0.24f, TH * 0.34f);
	const float BoxW = Cell * 3.f + 60.f * Scale;
	const float BoxX = TX + TW * 0.47f - BoxW * 0.5f;
	const float BoxY = TY + TH * 0.2f;
	const float BoxH = Cell * 1.7f;
	DrawRectColor(BoxX - 34.f * Scale, BoxY - 34.f * Scale, BoxW + 68.f * Scale, BoxH + 68.f * Scale, PlayRgb(230, 70, 70), PlayRgb(130, 24, 50));
	DrawFrame(BoxX - 34.f * Scale, BoxY - 34.f * Scale, BoxW + 68.f * Scale, BoxH + 68.f * Scale, 8.f * Scale, PlayRgb(255, 210, 90));
	DrawPixelText3D(TEXT("KROWA SZCZĘŚCIA"), BoxX + BoxW * 0.5f, TY + 14.f * Scale, 1.8f * Scale, PlayRgb(255, 250, 220), PlayRgb(255, 180, 60), PlayRgb(120, 30, 40), 5);
	for (int32 Reel = 0; Reel < 3; ++Reel)
	{
		const float RX0 = BoxX + Reel * (Cell + 30.f * Scale);
		DrawRectColor(RX0, BoxY, Cell, BoxH, PlayRgb(250, 246, 232), PlayRgb(206, 196, 214));
		// bęben: pozycja w symbolach, zwalnia i zatrzymuje się na wyniku
		const float Stop = 1.2f + 0.7f * Reel;
		const float T = bSpin ? FMath::Clamp(Age / Stop, 0.f, 1.f) : 1.f;
		const float Turns = 14.f + 6.f * Reel;
		const float Roll = bEver ? (1.f - FMath::Pow(1.f - T, 2.4f)) * Turns : 0.f;
		const float Offset = Turns - Roll;
		const float Wobble = T >= 1.f && bSpin && Age - Stop < 0.25f ? FMath::Sin((Age - Stop) * 40.f) * 10.f * Scale * (1.f - (Age - Stop) / 0.25f) : 0.f;
		const int32 Base = FMath::FloorToInt(Offset);
		const float Part = Offset - Base;
		for (int32 Row = -1; Row <= 1; ++Row)
		{
			const int32 Symbol = ((Game->GetSlotResult(Reel) + (bEver ? Base : 0) + Row) % TBData::SlotSymbols + TBData::SlotSymbols) % TBData::SlotSymbols;
			const float CY = BoxY + BoxH * 0.5f + (Part - Row) * Cell * 0.92f + Wobble;
			const float Squash = FMath::Clamp(1.f - FMath::Abs(CY - (BoxY + BoxH * 0.5f)) / (BoxH * 0.62f), 0.f, 1.f);
			if (Squash > 0.12f)
			{
				DrawSprite(Art(TBData::SlotIcons24[Symbol]), FVector2D(RX0 + Cell * 0.5f, CY), FVector2D(Cell * 0.8f, Cell * 0.8f * FMath::Min(1.f, 0.35f + Squash)), FVector2D(0.5f, 0.5f), false, 0.f, PlayGray(0.45f + 0.55f * Squash, FMath::Min(1.f, Squash * 3.f)));
			}
		}
		DrawRectColor(RX0, BoxY, Cell, BoxH * 0.3f, FLinearColor(0.02f, 0.f, 0.05f, 0.75f), FLinearColor(0.02f, 0.f, 0.05f, 0.f));
		DrawRectColor(RX0, BoxY + BoxH * 0.7f, Cell, BoxH * 0.3f, FLinearColor(0.02f, 0.f, 0.05f, 0.f), FLinearColor(0.02f, 0.f, 0.05f, 0.75f));
	}
	const bool bLine = !bSpin && bEver && Game->GetGameNet() > 0;
	DrawRectColor(BoxX - 20.f * Scale, BoxY + BoxH * 0.5f - 3.f * Scale, BoxW + 40.f * Scale, 6.f * Scale, bLine && FMath::Fmod(RealTime, 0.3f) < 0.15f ? PlayRgb(120, 255, 120) : PlayRgb(255, 60, 60, 0.75f), bLine ? PlayRgb(120, 255, 120, 0.8f) : PlayRgb(255, 60, 60, 0.75f));
	// wajcha
	const float Pull = bSpin ? FMath::Sin(FMath::Clamp(Age / 0.5f, 0.f, 1.f) * PI) : 0.f;
	const FVector2D Joint(BoxX + BoxW + 64.f * Scale, BoxY + BoxH * 0.6f);
	const FVector2D Knob = Joint + FVector2D(26.f, -170.f + 250.f * Pull) * Scale;
	DrawLineQuad(Joint, Knob, 18.f * Scale, PlayRgb(170, 180, 206));
	DrawSprite(Art(TEXT("fx_blob")), Joint, FVector2D(60.f, 60.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, PlayRgb(90, 96, 124));
	DrawSprite(Art(TEXT("fx_blob")), Knob, FVector2D(76.f, 76.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, PlayRgb(230, 50, 50));
	DrawSprite(Art(TEXT("fx_blob")), Knob - FVector2D(12.f, 14.f) * Scale, FVector2D(24.f, 24.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, PlayRgb(255, 190, 190));
	if (bLine)
	{
		for (int32 Coin = 0; Coin < 16; ++Coin)
		{
			const float T = FMath::Frac(RealTime * 0.8f + Coin * 0.0625f);
			DrawSprite(Art(TEXT("fx_coin")), FVector2D(BoxX + BoxW * FMath::Frac(Coin * 0.618f), BoxY + BoxH + (40.f + 240.f * T * T) * Scale), FVector2D(38.f * FMath::Abs(FMath::Cos(T * 14.f + Coin)) + 5.f, 38.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, PlayGray(1.f, 1.f - T));
		}
	}
	if (!bSpin && bEver)
	{
		DrawGameNet(TX + TW * 0.5f, TY + TH - TextHeight(1.5f) - 16.f * Scale);
	}
	const float RX = TX + TW + 40.f * Scale;
	const float RW = PX + PW - 50.f * Scale - RX;
	const bool bIdle = !Game->IsGameRunning();
	float Y = DrawStakeChips(RX, PY + 110.f * Scale, RW, bIdle);
	const float BH = (46.f + 12.f * TextMul) * Scale;
	MenuButton(TEXT("POCIĄGNIJ WAJCHĘ"), RX, Y, RW, BH, ETBUiAction::SlotSpin, 0, PlayRgb(200, 60, 60), bIdle && Game->GetGold() > 0);
	Y += BH + 14.f * Scale;
	for (int32 Symbol = TBData::SlotSymbols - 1; Symbol >= 0; --Symbol)
	{
		const float Icon = 44.f * Scale;
		for (int32 Copy = 0; Copy < 3; ++Copy)
		{
			DrawSprite(Art(TBData::SlotIcons24[Symbol]), FVector2D(RX + Icon * (0.5f + Copy), Y + Icon * 0.5f), FVector2D(Icon, Icon), FVector2D(0.5f, 0.5f));
		}
		DrawTextShadowed(FString::Printf(TEXT("x%.0f     (dwa: x%.1f)"), TBData::SlotThree[Symbol], TBData::SlotTwo[Symbol]), RX + Icon * 3.f + 16.f * Scale, Y + (Icon - TextHeight(0.8f)) * 0.5f, 0.8f, PlayRgb(255, 226, 150), false);
		Y += Icon + 4.f * Scale;
	}
}

void ATBHUD::DrawSnailsTab(float PX, float PY, float PW, float PH)
{
	float TX, TY, TW, TH;
	DrawGameTable(PX, PY, PW, PH, PlayRgb(60, 120, 60, 0.95f), PlayRgb(24, 60, 44, 0.95f), TX, TY, TW, TH);
	const bool bRace = Game->IsSnailRace();
	const float Age = RealTime - static_cast<float>(Game->GetSnailStart());
	const bool bEver = Game->GetSnailStart() > 0.0;
	const float LaneH = (TH - 170.f * Scale) / 4.f;
	const float StartX = TX + 130.f * Scale;
	const float EndX = TX + TW - 130.f * Scale;
	for (int32 Box = 0; Box < 16; ++Box)
	{
		const float Side = LaneH * 4.f / 16.f;
		DrawRectColor(EndX + (Box % 2) * 18.f * Scale, TY + 40.f * Scale + Box * Side, 18.f * Scale, Side, PlayGray(1.f), PlayGray(1.f));
		DrawRectColor(EndX + (1 - Box % 2) * 18.f * Scale, TY + 40.f * Scale + Box * Side, 18.f * Scale, Side, PlayRgb(20, 16, 30), PlayRgb(20, 16, 30));
	}
	for (int32 Snail = 0; Snail < 4; ++Snail)
	{
		const float LaneY = TY + 40.f * Scale + Snail * LaneH;
		DrawRectColor(TX + 14.f * Scale, LaneY + 3.f * Scale, TW - 28.f * Scale, LaneH - 6.f * Scale, Snail % 2 ? PlayRgb(140, 100, 66, 0.55f) : PlayRgb(120, 84, 58, 0.55f), Snail % 2 ? PlayRgb(110, 74, 52, 0.55f) : PlayRgb(96, 64, 48, 0.55f));
		const float Go = bEver ? Game->SnailProgress(Snail, bRace ? Age : 99.f) : 0.f;
		const float Finish = bRace || !bEver || Snail == Game->GetSnailWinner() ? Go : FMath::Min(Go, 0.93f - 0.05f * ((Snail + Game->GetSnailWinner()) % 4));
		const FVector2D Foot(FMath::Lerp(StartX, EndX, Finish), LaneY + LaneH - 12.f * Scale);
		// ślad ze śluzu
		DrawRectColor(StartX - 60.f * Scale, Foot.Y - 6.f * Scale, FMath::Max(0.f, static_cast<float>(Foot.X) - StartX + 20.f * Scale), 7.f * Scale, PlayRgb(190, 240, 220, 0.5f), PlayRgb(140, 210, 190, 0.35f));
		const bool bMove = bRace && Go < 1.f;
		const int32 Frame = bMove ? FMath::FloorToInt(RealTime * 5.f + Snail * 0.37f) % 2 : 0;
		const float SnailH = FMath::Min(LaneH * 0.86f, 112.f * Scale);
		FTBBend Bend;
		Bend.Lean = bMove ? 5.f * FMath::Sin(RealTime * 6.f + Snail) : 0.f;
		DrawSpriteBent(Art(*FString::Printf(TEXT("game_snail_%d_%d"), Snail, Frame)), Foot, FVector2D(SnailH * 48.f / 28.f, SnailH), FVector2D(0.5f, 1.f), false, 0.f, PlayGray(1.f), Bend);
		const bool bMine = bEver && Game->GetSnailBet() == Snail;
		DrawTextShadowed(TBData::SnailNames[Snail], TX + 26.f * Scale, LaneY + 6.f * Scale, 0.75f, bMine ? PlayRgb(255, 230, 110) : PlayGray(0.9f), false);
		if (!bRace && bEver && Snail == Game->GetSnailWinner())
		{
			DrawSprite(Art(TEXT("fx_glow")), Foot - FVector2D(0.f, SnailH * 0.5f), FVector2D(260.f, 200.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, PlayRgb(255, 220, 100, 0.6f), SE_BLEND_Additive);
		}
	}
	DrawTextShadowed(bRace ? (Age < 1.f ? TEXT("RUSZYŁY! Chyba.") : (Age < 3.f ? TEXT("Tempo mordercze...") : TEXT("KTO PIERWSZY?!"))) : TEXT("Wybierz zawodnika. Doping dozwolony."), TX + TW * 0.5f, TY + TH - TextHeight(1.f) - (bRace || !bEver ? 22.f : 78.f) * Scale, 1.f, PlayRgb(255, 240, 190), true);
	if (!bRace && bEver)
	{
		DrawGameNet(TX + TW * 0.5f, TY + TH - TextHeight(1.5f) - 8.f * Scale);
	}
	const float RX = TX + TW + 40.f * Scale;
	const float RW = PX + PW - 50.f * Scale - RX;
	const bool bIdle = !Game->IsGameRunning();
	float Y = DrawStakeChips(RX, PY + 110.f * Scale, RW, bIdle);
	const float BH = (46.f + 12.f * TextMul) * Scale;
	const FLinearColor Colors[4] = { PlayRgb(190, 50, 60), PlayRgb(50, 100, 190), PlayRgb(190, 140, 30), PlayRgb(120, 60, 180) };
	for (int32 Snail = 0; Snail < 4; ++Snail)
	{
		MenuButton(FString::Printf(TEXT("%s   x3,7"), TBData::SnailNames[Snail]), RX, Y, RW, BH, ETBUiAction::SnailBet, Snail, Colors[Snail], bIdle && Game->GetGold() > 0);
		Y += BH + 8.f * Scale;
	}
	DrawWrapped(TEXT("Cztery ślimaki, jedna meta. Wyścig trwa około sześciu sekund, emocje dłużej."), RX + RW * 0.5f, Y + 8.f * Scale, RW, 0.66f, PlayRgb(200, 196, 220));
}
