// Tower Brawler – v24: ruch bez sztywnych klatek (oddech, pochylanie, falowanie), tkanina peleryny, trafienia, światło i powietrze.
#include "TBHUD.h"

#include "Engine/Canvas.h"
#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

namespace
{
	FLinearColor MoveRgb(int32 R, int32 G, int32 B, float A = 1.f) { return FLinearColor(FMath::Pow(R / 255.f, 2.2f), FMath::Pow(G / 255.f, 2.2f), FMath::Pow(B / 255.f, 2.2f), A); }
	float MoveHash(int32 Seed) { return FMath::Frac(FMath::Sin(Seed * 12.9898f + 4.1f) * 43758.547f + 1.f); }
}

void ATBHUD::DrawSpriteBent(FTBArt* Texture, const FVector2D& Position, const FVector2D& Size, const FVector2D& Pivot, bool bFlipX, float RotationDegrees,
	const FLinearColor& Color, const FTBBend& Bend, ESimpleElementBlendMode Blend)
{
	if (!Texture)
	{
		return;
	}
	// obrazek pocięty w poziome paski: każdy przesuwa się o całe piksele, więc postać gnie się, a nie rozmazuje
	const int32 Strips = FMath::Clamp(FMath::RoundToInt(static_cast<float>(Size.Y) / (bLowRes ? 2.f : 8.f * Scale)), 6, 40);
	const float Reach = FMath::Max(0.05f, FMath::Max(static_cast<float>(Pivot.Y), 1.f - static_cast<float>(Pivot.Y)));
	const float Unit = Scale;
	const float Rad = FMath::DegreesToRadians(RotationDegrees);
	const float Cs = FMath::Cos(Rad);
	const float Sn = FMath::Sin(Rad);
	const float U0 = bFlipX ? 1.f : 0.f;
	const float U1 = 1.f - U0;
	FVector2D Base = Position;
	if (bLowRes && FMath::Abs(RotationDegrees) < 0.5f)
	{
		Base = FVector2D(FMath::FloorToDouble(Position.X + 0.5), FMath::FloorToDouble(Position.Y + 0.5));
	}
	auto Edge = [&](float V, float& OutX, float& OutY)
	{
		const float H = FMath::Clamp(FMath::Abs(V - static_cast<float>(Pivot.Y)) / Reach, 0.f, 1.f);
		OutX = (Bend.Lean * H * H + Bend.Wave * FMath::Sin(Bend.Phase + H * 4.2f) * H) * Unit;
		OutY = (V - static_cast<float>(Pivot.Y)) * static_cast<float>(Size.Y) - Bend.Lift * FMath::Clamp(H * 1.6f - 0.35f, 0.f, 1.f) * Unit;
		if (bLowRes)
		{
			OutX = FMath::RoundToFloat(OutX);
			OutY = FMath::RoundToFloat(OutY);
		}
	};
	auto Place = [&](float X, float Y) { return Base + FVector2D(X * Cs - Y * Sn, X * Sn + Y * Cs); };
	const float Left = FMath::RoundToFloat(static_cast<float>(-Pivot.X * Size.X));
	const float Right = Left + (bLowRes ? FMath::RoundToFloat(static_cast<float>(Size.X)) : static_cast<float>(Size.X));
	TArray<FCanvasUVTri> Tris;
	float OldX = 0.f;
	float OldY = 0.f;
	Edge(0.f, OldX, OldY);
	for (int32 Strip = 0; Strip < Strips; ++Strip)
	{
		const float V0 = static_cast<float>(Strip) / Strips;
		const float V1 = static_cast<float>(Strip + 1) / Strips;
		float NewX = 0.f;
		float NewY = 0.f;
		Edge(V1, NewX, NewY);
		const float Shift = bLowRes ? OldX : (OldX + NewX) * 0.5f;
		AddQuad(Tris, Place(Left + Shift, OldY), Place(Right + Shift, OldY), Place(Right + Shift, NewY), Place(Left + Shift, NewY),
			FVector2D(U0, V0), FVector2D(U1, V0), FVector2D(U1, V1), FVector2D(U0, V1), Color, Color, Color, Color);
		OldX = NewX;
		OldY = NewY;
	}
	DrawTris(Texture, Tris, Blend);
}

ATBHUD::FTBBend ATBHUD::BossBend(const FTBBoss& Boss, FVector2D& Size) const
{
	// boss oddycha, przy zapowiedzi odchyla się i przysiada, a w ataku rzuca się do przodu
	FTBBend Bend;
	const float Dir = Boss.bFacingRight ? 1.f : -1.f;
	Bend.Lift = 3.5f * FMath::Sin(Time * 2.3f) + 1.5f;
	Bend.Wave = 3.f;
	Bend.Phase = Time * 2.6f;
	if (Boss.State == 1)
	{
		const float Ready = FMath::Clamp(Boss.StateTime * 2.f, 0.f, 1.f);
		Bend.Lean = -Dir * 26.f * FMath::Sin(Ready * PI * 0.5f) + FMath::Sin(Time * 55.f) * 2.5f;
		Bend.Lift = 0.f;
		Size = FVector2D(Size.X * (1.f + 0.05f * Ready), Size.Y * (1.f - 0.07f * Ready));
	}
	else if (Boss.State == 2)
	{
		Bend.Lean = Dir * 24.f;
		Bend.Lift = 6.f;
	}
	else if (Boss.State == 3)
	{
		Bend.Lean = Dir * 12.f * FMath::Sin(Time * 1.7f);   // dyszy i kiwa się
		Bend.Lift = 5.f * FMath::Sin(Time * 6.f);
	}
	if (Boss.HitFlash > 0.f)
	{
		Bend.Lean -= Dir * 9.f * FMath::Min(1.f, Boss.HitFlash / 0.12f);
	}
	return Bend;
}

// ------------------------------------------------------------------ światło

void ATBHUD::DrawShade()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const FVector2D Lamp = Project(Game->GetWalkRadius(), ATBTowerGame::AngleDelta(CameraAngle, Game->GetPlayerAngle()), Game->GetPlayerHeight() + 90.f);
	const float Inner = H * 0.46f;
	const float Outer = H * 1.15f;
	constexpr int32 Parts = 28;
	constexpr int32 Rings = 6;
	const FLinearColor Night = MoveRgb(16, 8, 34);
	TArray<FCanvasUVTri> Tris;
	for (int32 Ring = 0; Ring < Rings; ++Ring)
	{
		const float R0 = FMath::Lerp(Inner, Outer, static_cast<float>(Ring) / Rings);
		const float R1 = Ring == Rings - 1 ? W : FMath::Lerp(Inner, Outer, static_cast<float>(Ring + 1) / Rings);
		const float Alpha = 0.4f * FMath::Pow(static_cast<float>(Ring + 1) / Rings, 1.15f);
		const FLinearColor Color(Night.R, Night.G, Night.B, Alpha);
		for (int32 Part = 0; Part < Parts; ++Part)
		{
			const float A = 2.f * PI * Part / Parts;
			const float B = 2.f * PI * (Part + 1) / Parts;
			const FVector2D DA(FMath::Cos(A), FMath::Sin(A) * 0.86f);
			const FVector2D DB(FMath::Cos(B), FMath::Sin(B) * 0.86f);
			AddQuad(Tris, Lamp + DA * R0, Lamp + DB * R0, Lamp + DB * R1, Lamp + DA * R1, FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), Color, Color, Color, Color);
		}
	}
	DrawTris(Art(TEXT("white")), Tris);
}

void ATBHUD::DrawEmbers(const FVector2D& Pos, float Seed, const FLinearColor& Color, float Facing)
{
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const float Rise = FMath::Frac(Time * (0.45f + 0.1f * Index) + Index * 0.27f + Seed);
		const FVector2D Spot = Pos + FVector2D(FMath::Sin(Rise * 7.f + Index * 2.f + Seed) * 12.f * Rise * 2.f, -34.f - 95.f * Rise) * Scale;
		const float Px = bLowRes ? 1.f : 4.f * Scale;
		DrawRectColor(Spot.X, Spot.Y, Px, Px, FLinearColor(Color.R, Color.G, Color.B, (1.f - Rise) * Facing), FLinearColor(Color.R, Color.G, Color.B, (1.f - Rise) * Facing));
	}
}

void ATBHUD::DrawWallDeco(const FTBDecoration& Deco, const FVector2D& Pos, float Facing, int32 Zone)
{
	const float Light = FMath::Max(0.55f, 0.35f + 0.65f * Facing);
	const FLinearColor Tone(Light, Light, Light, 1.f);
	const FVector2D Mid(0.5f, 0.5f);
	const FVector2D Hang(0.5f, 0.f);
	FTBBend Sway;
	Sway.Phase = Time * 1.6f + Deco.Seed;
	switch (Deco.Type)
	{
	case 3:   // lampion na łańcuchu
	{
		const float Swing = FMath::Sin(Time * 1.5f + Deco.Seed) * 9.f;
		const float Rad = FMath::DegreesToRadians(Swing);
		const FVector2D Way(-FMath::Sin(Rad), FMath::Cos(Rad));
		const FVector2D Top = Pos - FVector2D(0.f, 80.f * Scale);
		for (int32 Link = 0; Link < 6; ++Link)
		{
			DrawSprite(Art(TEXT("fx_blob")), Top + Way * Link * 11.f * Scale, FVector2D(8.f, 8.f) * Scale, Mid, false, 0.f, Link % 2 ? MoveRgb(96, 104, 136, 1.f) : MoveRgb(56, 60, 88, 1.f));
		}
		const FVector2D Lamp = Top + Way * 66.f * Scale;
		const float Flicker = 0.9f + 0.1f * FMath::Sin(Time * 11.f + Deco.Seed);
		DrawSprite(Art(TEXT("fx_glow")), Lamp + Way * 44.f * Scale, FVector2D(420.f * Facing, 420.f) * Flicker * Scale, Mid, false, 0.f, MoveRgb(255, 160, 70, 0.34f * Facing), SE_BLEND_Additive);
		DrawSprite(Art(TEXT("deco_lantern")), Lamp, FVector2D(64.f * Facing, 88.f) * Scale, Hang, false, Swing, FLinearColor::White);
		// ćmy
		for (int32 Moth = 0; Moth < 2; ++Moth)
		{
			const float A = Time * (2.3f + Moth) + Deco.Seed + Moth * 3.f;
			const FVector2D Fly = Lamp + Way * 44.f * Scale + FVector2D(FMath::Cos(A) * 46.f, FMath::Sin(A * 1.7f) * 30.f) * Scale;
			const float Px = bLowRes ? 1.f : 4.f * Scale;
			DrawRectColor(Fly.X, Fly.Y, Px * (FMath::Sin(Time * 40.f) > 0.f ? 2.f : 1.f), Px, MoveRgb(255, 236, 200, Facing), MoveRgb(255, 236, 200, Facing));
		}
		break;
	}
	case 4:   // coś, co zwisa ze ściany: bluszcz, sople
		Sway.Wave = Zone == TBData::ZoneIce ? 0.f : 9.f;
		Sway.Lean = Zone == TBData::ZoneIce ? 0.f : FMath::Sin(Time * 0.8f + Deco.Seed) * 6.f;
		DrawSpriteBent(Art(Zone == TBData::ZoneIce || Zone == TBData::ZoneSpace ? TEXT("deco_ice") : (FMath::FloorToInt(Deco.Seed) % 2 ? TEXT("deco_vine_1") : TEXT("deco_vine_0"))), Pos - FVector2D(0.f, 80.f * Scale),
			FVector2D(124.f * Facing, 168.f) * Scale, Hang, false, 0.f, Tone, Sway);
		break;
	case 5:   // posąg, którego oczy czasem błyskają
		DrawSprite(Art(TEXT("deco_niche")), Pos, FVector2D(128.f * Facing, 184.f) * Scale, Mid, false, 0.f, Tone);
		if (FMath::Fmod(Time + Deco.Seed, 7.f) < 0.7f)
		{
			DrawSprite(Art(TEXT("fx_glow")), Pos - FVector2D(0.f, 26.f * Scale), FVector2D(70.f * Facing, 34.f) * Scale, Mid, false, 0.f, MoveRgb(255, 60, 50, 0.9f), SE_BLEND_Additive);
		}
		break;
	case 6:
		if (Zone == TBData::ZoneShroom)
		{
			Sway.Lean = FMath::Sin(Time * 1.2f + Deco.Seed) * 4.f;
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(260.f * Facing, 220.f) * Scale, Mid, false, 0.f, MoveRgb(120, 255, 190, (0.2f + 0.08f * FMath::Sin(Time * 2.f + Deco.Seed)) * Facing), SE_BLEND_Additive);
			DrawSpriteBent(Art(TEXT("deco_shroom")), Pos + FVector2D(0.f, 80.f * Scale), FVector2D(136.f * Facing, 160.f) * Scale, FVector2D(0.5f, 1.f), false, 0.f, Tone, Sway);
		}
		else if (Zone == TBData::ZoneNeon)
		{
			const bool bOff = FMath::Fmod(Time * 1.3f + Deco.Seed, 5.f) < 0.25f;
			DrawSprite(Art(TEXT("deco_neon")), Pos, FVector2D(152.f * Facing, 96.f) * Scale, Mid, false, 0.f, FLinearColor(1.f, 1.f, 1.f, 1.f) * (bOff ? 0.35f : 1.f));
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(330.f * Facing, 200.f) * Scale, Mid, false, 0.f, MoveRgb(255, 90, 200, (bOff ? 0.05f : 0.32f) * Facing), SE_BLEND_Additive);
		}
		else
		{
			DrawSprite(Art(TEXT("deco_trophy")), Pos, FVector2D(136.f * Facing, 136.f) * Scale, Mid, false, 0.f, Tone);
			const float Shine = FMath::Frac(Time * 0.22f + Deco.Seed);
			if (Shine < 0.12f)
			{
				DrawSprite(Art(TEXT("fx_glow")), Pos + FVector2D(-40.f + 80.f * Shine / 0.12f, -20.f) * Scale, FVector2D(34.f, 34.f) * Scale, Mid, false, 0.f, MoveRgb(255, 250, 220, Facing), SE_BLEND_Additive);
			}
		}
		break;
	case 7:   // klatka z kimś, kto czekał za długo
	{
		const float Swing = FMath::Sin(Time * 1.1f + Deco.Seed) * 6.f;
		const FVector2D Top = Pos - FVector2D(0.f, 90.f * Scale);
		const float Rad = FMath::DegreesToRadians(Swing);
		const FVector2D Way(-FMath::Sin(Rad), FMath::Cos(Rad));
		DrawLineQuad(Top, Top + Way * 34.f * Scale, 5.f * Scale, MoveRgb(74, 80, 112));
		DrawSprite(Art(TEXT("deco_cage")), Top + Way * 26.f * Scale, FVector2D(112.f * Facing, 160.f) * Scale, Hang, false, Swing, Tone);
		break;
	}
	default:   // zakratowane okienko: ktoś patrzy
	{
		DrawSprite(Art(TEXT("deco_bars")), Pos, FVector2D(128.f * Facing, 96.f) * Scale, Mid, false, 0.f, Tone);
		const float Blink = FMath::Fmod(Time + Deco.Seed, 4.3f);
		if (Blink > 0.18f && FMath::Fmod(Deco.Seed, 3.f) < 2.f)
		{
			const float Look = FMath::Clamp(static_cast<float>(Canvas->ClipX * 0.5f - Pos.X) / (300.f * Scale), -1.f, 1.f) * 9.f;
			for (int32 Eye = -1; Eye <= 1; Eye += 2)
			{
				const float Px = bLowRes ? 2.f : 8.f * Scale;
				const FVector2D Spot = Pos + FVector2D((Eye * 15.f + Look) * Facing, 2.f) * Scale;
				DrawRectColor(Spot.X - Px * 0.5f, Spot.Y - Px * 0.5f, Px, Px, MoveRgb(255, 226, 90), MoveRgb(255, 226, 90));
			}
			DrawSprite(Art(TEXT("fx_glow")), Pos + FVector2D(Look, 2.f) * Scale, FVector2D(90.f, 40.f) * Scale, Mid, false, 0.f, MoveRgb(255, 200, 60, 0.35f * Facing), SE_BLEND_Additive);
		}
		break;
	}
	}
}

void ATBHUD::DrawAir()
{
	if (Game->IsInRoom())
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const int32 Zone = Game->GetZone();
	const TBData::FZoneDef& Def = TBData::Zones[Zone];
	const FLinearColor Warm = Zone == TBData::ZoneStone ? MoveRgb(255, 214, 150) : MoveRgb(Def.Glow[0], Def.Glow[1], Def.Glow[2]);
	// drobiny kurzu, które łapią światło
	for (int32 Index = 0; Index < 26; ++Index)
	{
		const float A = MoveHash(Index);
		const float B = MoveHash(Index + 90);
		const float U = FMath::Frac(A - CameraAngle * (0.5f + 0.7f * B) + Time * 0.008f * (B - 0.4f) + 8.f);
		const float V = FMath::Frac(B + CameraHeight * Scale / H * (0.8f + 0.4f * A) - Time * 0.012f + 0.02f * FMath::Sin(Time * 0.7f + Index) + 8.f);
		const float Glint = FMath::Max(0.f, FMath::Sin(Time * (0.8f + A) + Index * 1.9f));
		DrawSprite(Art(TEXT("fx_glow")), FVector2D(U * W, V * H), FVector2D(1.f, 1.f) * (10.f + 16.f * B) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(Warm.R, Warm.G, Warm.B, 0.5f * Glint), SE_BLEND_Additive);
	}
	// dwa leniwe pasma mgły tuż przed kamerą
	for (int32 Band = 0; Band < 5; ++Band)
	{
		const float U = FMath::Frac(MoveHash(Band + 7) - CameraAngle * 0.9f + Time * 0.012f * (Band % 2 ? 1.f : -1.f) + 8.f);
		const float V = FMath::Frac(MoveHash(Band + 31) + CameraHeight * Scale / H * 1.25f + 8.f);
		DrawSprite(Art(TEXT("fx_glow")), FVector2D((U * 1.6f - 0.3f) * W, (V * 1.4f - 0.2f) * H), FVector2D(900.f, 190.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(Warm.R, Warm.G, Warm.B, 0.055f), SE_BLEND_Additive);
	}
}

// ------------------------------------------------------------------ trafienia

void ATBHUD::DrawStreak(const FVector2D& Head, const FVector2D& Way, float Length, float Width, const FLinearColor& Color)
{
	const FVector2D Side(-Way.Y * Width * 0.5f, Way.X * Width * 0.5f);
	const FVector2D Tail = Head - Way * Length;
	const FLinearColor None(Color.R, Color.G, Color.B, 0.f);
	TArray<FCanvasUVTri> Tris;
	AddQuad(Tris, Head + Side, Head - Side, Tail, Tail, FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), Color, Color, None, None);
	DrawTris(Art(TEXT("white")), Tris);
}

void ATBHUD::DrawImpact(const FTBParticle& P, const FVector2D& Pos, float T)
{
	const float Size = P.StartSize * Scale;
	const FVector2D Mid(0.5f, 0.5f);
	if (P.Type == 12)
	{
		// kawałek pokonanego potwora: twardy pixel, który kręci się i gaśnie
		const float Side = FMath::Max(bLowRes ? 1.f : 3.f * Scale, Size * (1.f - 0.6f * T));
		DrawSprite(Art(TEXT("white")), Pos, FVector2D(Side, Side), Mid, false, P.Rotation, FLinearColor(P.Color.R, P.Color.G, P.Color.B, FMath::Clamp((1.f - T) * 3.f, 0.f, 1.f)));
		return;
	}
	// gwiazda trafienia: długi błysk wzdłuż ciosu, krótszy w poprzek i promienie
	const float Rad = FMath::DegreesToRadians(P.Rotation);
	const FVector2D Way(FMath::Cos(Rad), FMath::Sin(Rad));
	const FVector2D Cross(-Way.Y, Way.X);
	const float Open = FMath::Min(1.f, T / 0.28f);
	const float Close = T < 0.28f ? 1.f : 1.f - (T - 0.28f) / 0.72f;
	auto Spike = [&](const FVector2D& Dir, float Length, float Width, const FLinearColor& Color)
	{
		TArray<FCanvasUVTri> Tris;
		const FVector2D Side(-Dir.Y * Width * 0.5f, Dir.X * Width * 0.5f);
		AddQuad(Tris, Pos + Dir * Length, Pos + Side, Pos - Dir * Length, Pos - Side, FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), Color, Color, Color, Color);
		DrawTris(Art(TEXT("white")), Tris);
	};
	const FLinearColor Hot(P.Color.R, P.Color.G, P.Color.B, 1.f);
	DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(Size, Size) * 1.7f, Mid, false, 0.f, FLinearColor(P.Color.R, P.Color.G, P.Color.B, 0.75f * Close), SE_BLEND_Additive);
	Spike(Way, Size * (0.45f + 0.75f * Open), Size * 0.26f * Close, Hot);
	Spike(Cross, Size * (0.25f + 0.3f * Open), Size * 0.22f * Close, Hot);
	Spike(Way, Size * (0.35f + 0.6f * Open), Size * 0.13f * Close, FLinearColor::White);
	Spike(Cross, Size * (0.18f + 0.22f * Open), Size * 0.11f * Close, FLinearColor::White);
	for (int32 Ray = 0; Ray < (P.Sprite > 0 ? 9 : 5); ++Ray)
	{
		const float A = Rad + (MoveHash(Ray + FMath::FloorToInt(P.Rotation * 7.f)) - 0.5f) * (P.Sprite > 0 ? 6.28f : 2.4f);
		const FVector2D Dir(FMath::Cos(A), FMath::Sin(A));
		const float Far = Size * (0.4f + 1.1f * T) * (0.7f + 0.6f * MoveHash(Ray + 40));
		DrawLineQuad(Pos + Dir * Far, Pos + Dir * (Far + Size * 0.3f * Close), FMath::Max(1.f, 5.f * Scale * Close), Ray % 2 ? FLinearColor(1.f, 1.f, 1.f, Close) : FLinearColor(P.Color.R, P.Color.G, P.Color.B, Close));
	}
	if (P.Sprite > 0)
	{
		DrawSprite(Art(TEXT("fx_ring")), Pos, FVector2D(Size, Size) * (0.6f + 2.2f * T), Mid, false, 0.f, FLinearColor(P.Color.R, P.Color.G, P.Color.B, Close), SE_BLEND_Additive);
	}
}

// ------------------------------------------------------------------ peleryna jako tkanina

void ATBHUD::DrawCape(const FVector2D& Neck, float Side, const FLinearColor& Color, bool bLong, float K)
{
	// punkty połączone sznurkiem, ciągnięte ruchem postaci, wiatrem i ciężarem; jednostki rysunku 256x256
	const float Dt = FMath::Clamp(GetWorld()->GetDeltaSeconds(), 0.f, 0.05f);
	const float Link = bLong ? 15.f : 12.f;
	const float WalkR = Game->GetWalkRadius();
	FVector2D Moved(ATBTowerGame::AngleDelta(CapeAngle, Game->GetPlayerAngle()) * WalkR * 1.28f, -(Game->GetPlayerHeight() - CapeHeight) * 1.28f);
	CapeAngle = Game->GetPlayerAngle();
	CapeHeight = Game->GetPlayerHeight();
	if (!bCapeReady || Moved.Size() > 400.f)
	{
		bCapeReady = true;
		for (int32 Index = 0; Index < CapeJoints; ++Index)
		{
			CapePoints[Index] = CapeOld[Index] = FVector2D(-Side * Index * 3.f, Index * Link);
		}
	}
	if (CapeSide != Side)
	{
		CapeSide = Side;
		for (int32 Index = 1; Index < CapeJoints; ++Index)
		{
			CapePoints[Index].X *= 0.4f;   // obrót: tkanina przelatuje na drugą stronę
			CapeOld[Index].X = CapePoints[Index].X + Side * 5.f;
		}
	}
	if (Moved.Size() > 26.f)
	{
		Moved = Moved.GetSafeNormal() * 26.f;   // szybki lot tylko prostuje tkaninę
	}
	const float Gust = FMath::Sin(Time * 1.3f) * 90.f + FMath::Sin(Time * 3.7f) * 60.f + (Game->GetZone() == TBData::ZoneIce ? 160.f : 0.f);
	const float Steps = 2.f;
	for (int32 Step = 0; Step < 2 && Dt > 0.f; ++Step)
	{
		const float H = Dt / Steps;
		for (int32 Index = 1; Index < CapeJoints; ++Index)
		{
			const float Share = static_cast<float>(Index) / (CapeJoints - 1);
			CapePoints[Index] -= Moved / Steps * (0.35f + 0.55f * Share) * 0.9f;
			CapeOld[Index] -= Moved / Steps * (0.35f + 0.55f * Share) * 0.9f;
			FVector2D Speed = (CapePoints[Index] - CapeOld[Index]) * FMath::Pow(0.02f, H);
			if (Speed.Size() > 7.f)
			{
				Speed = Speed.GetSafeNormal() * 7.f;
			}
			CapeOld[Index] = CapePoints[Index];
			CapePoints[Index] += Speed + FVector2D(-Side * 640.f + Gust * Share + FMath::Sin(Time * 9.f + Index * 0.9f) * 130.f * Share, 1050.f) * H * H * 2.2f;
		}
		CapePoints[0] = CapeOld[0] = FVector2D::ZeroVector;
		for (int32 Pass = 0; Pass < 3; ++Pass)
		{
			for (int32 Index = 1; Index < CapeJoints; ++Index)
			{
				const FVector2D Delta = CapePoints[Index] - CapePoints[Index - 1];
				const float Length = FMath::Max(0.01f, static_cast<float>(Delta.Size()));
				const FVector2D Fix = Delta * ((Length - Link) / Length);
				if (Index > 1)
				{
					CapePoints[Index - 1] += Fix * 0.5f;
					CapePoints[Index] -= Fix * 0.5f;
				}
				else
				{
					CapePoints[Index] -= Fix;
				}
				// tkanina nie wchodzi przed postać
				const float Behind = -4.f * Index;
				if (CapePoints[Index].X * Side > Behind)
				{
					CapePoints[Index].X = Behind * Side;
				}
			}
		}
	}
	// na koniec każdy odcinek ma dokładnie swoją długość, więc peleryna nigdy się nie rozciąga
	for (int32 Index = 1; Index < CapeJoints; ++Index)
	{
		const FVector2D Way = (CapePoints[Index] - CapePoints[Index - 1]).GetSafeNormal();
		CapePoints[Index] = CapePoints[Index - 1] + (Way.IsNearlyZero() ? FVector2D(0.f, 1.f) : Way) * Link;
	}
	auto Ribbon = [&](float Grow, float From, float To, const FLinearColor& Tone, const FLinearColor& Tip)
	{
		TArray<FCanvasUVTri> Tris;
		FVector2D OldL = FVector2D::ZeroVector;
		FVector2D OldR = FVector2D::ZeroVector;
		for (int32 Index = 0; Index < CapeJoints; ++Index)
		{
			const float Share = static_cast<float>(Index) / (CapeJoints - 1);
			const FVector2D Way = (CapePoints[FMath::Min(CapeJoints - 1, Index + 1)] - CapePoints[FMath::Max(0, Index - 1)]).GetSafeNormal();
			const FVector2D Normal(-Way.Y, Way.X);
			const float Half = (bLong ? 9.f + 14.f * Share : 6.f + 11.f * Share) + FMath::Sin(Time * 6.f - Index * 0.8f) * 1.6f * Share;
			const FVector2D Point = Neck + CapePoints[Index] * K + (Index == CapeJoints - 1 ? Way * Grow : (Index == 0 ? Way * (-Grow) : FVector2D::ZeroVector));
			const FVector2D L = Point + Normal * (Half * K * From + (From > 0.f ? Grow : -Grow));
			const FVector2D R = Point + Normal * (Half * K * To + (To > 0.f ? Grow : -Grow));
			if (Index > 0)
			{
				const FLinearColor Shade = FMath::Lerp(Tone, Tip, Share);
				AddQuad(Tris, OldL, L, R, OldR, FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), Shade, Shade, Shade, Shade);
			}
			OldL = L;
			OldR = R;
		}
		DrawTris(Art(TEXT("white")), Tris);
	};
	const float Outline = bLowRes ? 1.f : 3.f * Scale;
	const FLinearColor Ink = FLinearColor(0.012f, 0.004f, 0.02f, Color.A);
	auto Mul = [&](float M) { return FLinearColor(Color.R * M, Color.G * M, Color.B * M, Color.A); };
	Ribbon(Outline, 1.f, -1.f, Ink, Ink);
	Ribbon(0.f, 1.f, -1.f, Mul(0.62f), Mul(0.46f));
	Ribbon(0.f, 0.25f * Side + 0.05f, 0.95f * Side, Mul(1.f), Mul(0.8f));    // jaśniejsza fałda od strony światła
	Ribbon(0.f, 0.62f * Side, 0.9f * Side, Mul(1.35f), Mul(1.05f));
}
