// Tower Brawler – v15: cutscenki, więźniowie, chwała i mrok, moce, sojusznik w finale, ekran zwycięstwa, animacje umiejętności.
#include "TBHUD.h"

#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"

namespace
{
	FLinearColor TaleRgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}

	FLinearColor TaleGray(float Value, float Alpha = 1.f)
	{
		return FLinearColor(Value, Value, Value, Alpha);
	}

	const TCHAR* GloryWord(int32 Glory)
	{
		return Glory >= 75 ? TEXT("Legenda") : (Glory >= 40 ? TEXT("Bohater") : (Glory >= 12 ? TEXT("Szanowany") : (Glory > -12 ? TEXT("Nieznany")
			: (Glory > -30 ? TEXT("Podejrzany") : (Glory > -60 ? TEXT("Wyrzutek") : (Glory > -80 ? TEXT("Potwór") : TEXT("Pan mroku")))))));
	}
}

// ------------------------------------------------------------------ arkusze animacji

void ATBHUD::DrawSheet(FTBArt* Texture, float Progress, const FVector2D& Position, const FVector2D& Size, float RotationDegrees, const FLinearColor& Color)
{
	// arkusz ma 8 klatek obok siebie; brzegi klatki lekko zawężone, żeby sąsiednia nie prześwitywała
	if (!Texture)
	{
		return;
	}
	const int32 Frame = FMath::Clamp(FMath::FloorToInt(Progress * 8.f), 0, 7);
	const float Edge = 0.75f / FMath::Max(1.f, static_cast<float>(Texture->GetSizeX()));
	const float U0 = Frame / 8.f + Edge;
	const float U1 = (Frame + 1) / 8.f - Edge;
	const float Rad = FMath::DegreesToRadians(RotationDegrees);
	const float C = FMath::Cos(Rad);
	const float S = FMath::Sin(Rad);
	auto Corner = [&](float X, float Y)
	{
		const float LX = X * static_cast<float>(Size.X) * 0.5f;
		const float LY = Y * static_cast<float>(Size.Y) * 0.5f;
		return Position + FVector2D(LX * C - LY * S, LX * S + LY * C);
	};
	TArray<FCanvasUVTri> Tris;
	AddQuad(Tris, Corner(-1.f, -1.f), Corner(1.f, -1.f), Corner(1.f, 1.f), Corner(-1.f, 1.f), FVector2D(U0, 0.01f), FVector2D(U1, 0.01f), FVector2D(U1, 0.99f), FVector2D(U0, 0.99f), Color, Color, Color, Color);
	DrawTris(Texture, Tris);
}

FTBArt* ATBHUD::AnimArt(int32 Anim) const
{
	return Art(*FString::Printf(TEXT("anim_%d"), Anim));
}

FString ATBHUD::NpcArtName(int32 Look, int32 Frame) const
{
	static const TCHAR* Names[9] = { TEXT("npc_wanderer"), TEXT("npc_vendor"), TEXT("npc_wizard"), TEXT("npc_gambler"), TEXT(""), TEXT("npc_weaponsmith"), TEXT("npc_armorer"), TEXT("npc_spellmerchant"), TEXT("npc_keeper") };
	if (Look >= 20)
	{
		return FString::Printf(TEXT("hunter_%d"), Frame);
	}
	const int32 Safe = FMath::Clamp(Look, 0, 8);
	return FString::Printf(TEXT("%s_%d"), Safe == 4 ? TBData::MasterArt[Game->GetNearbyMasterKind()] : Names[Safe], Frame % 2);
}

// ------------------------------------------------------------------ postać: mrok i światło

void ATBHUD::DrawMoralAura(const FVector2D& Feet, const FVector2D& BodySize)
{
	const int32 Glory = Game->GetGlory();
	const FVector2D Chest = Feet - FVector2D(0.f, BodySize.Y * 0.46f);
	const float Flap = FMath::Sin(Time * 5.f);
	if (Glory <= -30)
	{
		const float Dark = FMath::Clamp((-Glory - 30) / 50.f, 0.f, 1.f);
		for (int32 Smoke = 0; Smoke < 7; ++Smoke)
		{
			const float Rise = FMath::Frac(Time * 0.7f + Smoke / 7.f);
			const FVector2D Pos = Feet + FVector2D(FMath::Sin(Smoke * 2.4f + Time) * BodySize.X * 0.3f, -Rise * BodySize.Y * 1.1f);
			DrawSprite(Art(TEXT("fx_blob")), Pos, FVector2D(60.f, 60.f) * (1.f - Rise * 0.6f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(0.09f, 0.f, 0.06f, (0.35f + 0.35f * Dark) * (1.f - Rise)));
		}
		if (Glory <= -60)
		{
			DrawSprite(Art(TEXT("wings_dark")), Chest, FVector2D(BodySize.X * (1.5f + 0.12f * Flap), BodySize.Y * 1.05f), FVector2D(0.5f, 0.55f), false, 0.f, TaleGray(1.f));
		}
	}
	else if (Glory >= 40)
	{
		DrawSprite(Art(TEXT("fx_glow")), Chest, BodySize * 1.7f, FVector2D(0.5f, 0.5f), false, 0.f, TaleRgb(255, 235, 150, 0.12f + 0.004f * (Glory - 40)), SE_BLEND_Additive);
		if (Glory >= 75)
		{
			DrawSprite(Art(TEXT("wings_light")), Chest, FVector2D(BodySize.X * (1.5f + 0.1f * Flap), BodySize.Y * 1.05f), FVector2D(0.5f, 0.55f), false, 0.f, TaleGray(1.f, 0.92f));
		}
	}
}

void ATBHUD::DrawMoralMarks(const FVector2D& Feet, const FVector2D& BodySize)
{
	const int32 Glory = Game->GetGlory();
	const FVector2D Head = Feet - FVector2D(0.f, BodySize.Y * 0.79f);
	if (Glory <= -45)
	{
		DrawSprite(Art(TEXT("mark_horns")), Head, FVector2D(BodySize.X * 0.42f, BodySize.X * 0.21f), FVector2D(0.5f, 0.75f));
	}
	if (Glory <= -30)
	{
		const float Side = Game->IsFacingRight() ? 1.f : -1.f;
		DrawSprite(Art(TEXT("fx_glow")), Head + FVector2D(Side * BodySize.X * 0.13f, BodySize.Y * 0.2f), FVector2D(60.f, 30.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, TaleRgb(255, 30, 40, 0.7f + 0.3f * FMath::Sin(Time * 6.f)), SE_BLEND_Additive);
	}
	else if (Glory >= 55)
	{
		DrawSprite(Art(TEXT("mark_halo")), Head - FVector2D(0.f, (20.f + 4.f * FMath::Sin(Time * 3.f)) * Scale), FVector2D(BodySize.X * 0.42f, BodySize.X * 0.17f), FVector2D(0.5f, 0.5f));
	}
}

bool ATBHUD::DrawBeastForm(const FVector2D& Feet, const FVector2D& BodySize)
{
	if (Game->GetBeastTime() <= 0.f || Mode->IsGameOver())
	{
		return false;
	}
	const bool bRight = Game->IsFacingRight();
	const float Attack = Game->GetAttackAnimTime() / FMath::Max(0.05f, Game->GetAttackAnimMax());
	const bool bMoving = FMath::Abs(Game->GetPlayerSpeed()) > 60.f;
	const TCHAR* Frame = Attack > 0.f ? TEXT("beast_2") : (bMoving && FMath::Fmod(Time, 0.24f) < 0.12f ? TEXT("beast_1") : TEXT("beast_0"));
	const FVector2D Size = BodySize * 1.35f;
	DrawSprite(Art(TEXT("fx_glow")), Feet - FVector2D(0.f, Size.Y * 0.45f), Size * 1.5f, FVector2D(0.5f, 0.5f), false, 0.f, TaleRgb(255, 30, 50, 0.3f), SE_BLEND_Additive);
	DrawSprite(Art(Frame), Feet, Size, FVector2D(0.5f, 61.f / 64.f), !bRight, 0.f, Game->GetHurtFlash() > 0.f ? FLinearColor(1.f, 0.6f, 0.6f, 1.f) : TaleGray(1.f));
	if (Attack > 0.f)
	{
		// trzy szramy po pazurach w stronę ciosu
		const FVector2D Aim = Game->GetAimDirection();
		const FVector2D Dir(Aim.X, -Aim.Y);
		const FVector2D Across(-Dir.Y, Dir.X);
		const FVector2D From = Feet - FVector2D(0.f, Size.Y * 0.45f) + Dir * 90.f * Scale;
		for (int32 Claw = -1; Claw <= 1; ++Claw)
		{
			const FVector2D A = From + Across * (Claw * 26.f - 60.f * (1.f - Attack)) * Scale;
			DrawLineQuad(A - Across * 46.f * Scale, A + Across * 46.f * Scale + Dir * 34.f * Scale, 7.f * Scale, TaleRgb(255, 60, 70, Attack));
			DrawLineQuad(A - Across * 36.f * Scale, A + Across * 36.f * Scale + Dir * 28.f * Scale, 3.f * Scale, TaleRgb(255, 220, 210, Attack));
		}
	}
	return true;
}

// ------------------------------------------------------------------ świat: więźniowie, sojusznik, wstęgi życia

void ATBHUD::DrawStoryWorld()
{
	const float WalkR = Game->GetWalkRadius();
	for (const FTBVillager& Villager : Game->GetVillagers())
	{
		const float Top = Villager.Floor * Game->FloorSpacing;
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Villager.Angle);
		const float Facing = FMath::Cos(Phi);
		if (Facing < 0.12f || FMath::Abs(Top - CameraHeight) > ATBTowerGame::ViewHalfHeight + 300.f || Game->IsInRoom() || (Villager.State >= 2 && Villager.Timer <= 0.f))
		{
			continue;
		}
		const FVector2D Feet = Project(WalkR - 6.f, Phi, Top);
		const int32 Pose = Villager.State == 2 ? 1 : (Villager.State == 1 || Villager.State == 3 ? 2 : 0);
		const float Hop = Villager.State == 2 ? FMath::Abs(FMath::Sin(Time * 9.f)) * 34.f : (Villager.State == 0 ? 0.f : FMath::Sin(Time * 40.f) * 2.f);
		const float Alpha = Villager.State == 3 ? FMath::Clamp(Villager.Timer - 0.3f, 0.f, 1.f) : (Villager.State == 2 ? FMath::Clamp(Villager.Timer, 0.f, 1.f) : 1.f);
		const float Lift = Villager.State == 3 ? (1.1f - Villager.Timer) * 90.f : Hop;
		DrawSprite(Art(TEXT("fx_glow")), Feet - FVector2D(0.f, 80.f * Scale), FVector2D(260.f, 260.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Villager.State == 3 ? TaleRgb(210, 40, 255, 0.5f) : TaleRgb(255, 235, 170, 0.25f * Facing), SE_BLEND_Additive);
		const int32 Crowd = FMath::Max(1, static_cast<int32>(Villager.Count));
		for (int32 Who = 0; Who < Crowd; ++Who)
		{
			// w klatkach siedzi kilka osób; po uwolnieniu zostają tylko ludzie
			if (Villager.State == 2 && ((Villager.Monsters >> Who) & 1))
			{
				continue;
			}
			const FVector2D Spot = Feet + FVector2D((Who - (Crowd - 1) * 0.5f) * 104.f * Facing, 0.f) * Scale;
			DrawSprite(Art(*FString::Printf(TEXT("villager_%d_%d"), static_cast<int32>(Villager.Looks[Who % 4]), Pose)), Spot - FVector2D(0.f, Lift * Scale), FVector2D(110.f, 143.f) * Scale, FVector2D(0.5f, 50.f / 52.f), false, 0.f,
				Villager.State == 3 ? FLinearColor(0.8f, 0.4f, 1.f, Alpha) : FLinearColor(0.6f + 0.4f * Facing, 0.6f + 0.4f * Facing, 0.6f + 0.4f * Facing, Alpha));
			if (Villager.State == 0)
			{
				DrawSprite(Art(TEXT("prop_cage")), Spot + FVector2D(0.f, 4.f * Scale), FVector2D(112.f, 168.f) * Scale, FVector2D(0.5f, 1.f));
			}
		}
		if (Villager.State == 0)
		{
			const bool bNear = Game->GetNearbyNpc() == 13;
			DrawTextShadowed(bNear ? TEXT("[E] Kto z nich jest człowiekiem?") : TEXT("Wypuść nas! Ja jestem człowiekiem!"), Feet.X, Feet.Y - 235.f * Scale + FMath::Sin(RealTime * 5.f) * 4.f * Scale, bNear ? 1.f : 0.9f, TaleRgb(255, 240, 190, Facing), true);
		}
		else if (Villager.State == 1)
		{
			DrawTextShadowed(TEXT("Uważaj, są za tobą!"), Feet.X, Feet.Y - 235.f * Scale, 0.8f, TaleRgb(255, 170, 150, Facing), true);
		}
		else if (Villager.State == 2)
		{
			DrawTextShadowed(TEXT("Dziękuję!"), Feet.X, Feet.Y - 270.f * Scale, 1.f, TaleRgb(170, 255, 170, Alpha), true);
		}
	}

	// sojusznik w finale
	if (Game->GetAllyType() >= 0)
	{
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Game->GetAllyAngle());
		if (FMath::Cos(Phi) > 0.08f)
		{
			const bool bFrost = Game->GetAllyType() == 0;
			const float Pulse = Game->GetAllyPulse();
			const FVector2D Feet = Project(WalkR + 4.f, Phi, Game->GetBoss().Floor * Game->FloorSpacing);
			const TCHAR* Frame = bFrost ? (Pulse > 0.f ? TEXT("boss_frost_2") : (FMath::Fmod(Time, 0.6f) < 0.3f ? TEXT("boss_frost_0") : TEXT("boss_frost_1"))) : (Pulse > 0.f ? TEXT("boss_lock_1") : TEXT("boss_lock_0"));
			DrawSprite(Art(TEXT("fx_glow")), Feet - FVector2D(0.f, 130.f * Scale), FVector2D(420.f, 420.f) * (1.f + Pulse) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
				bFrost ? TaleRgb(120, 210, 255, 0.35f) : TaleRgb(200, 70, 255, 0.35f), SE_BLEND_Additive);
			DrawSprite(Art(Frame), Feet, FVector2D(250.f, 264.f) * Scale, FVector2D(0.5f, 74.f / 76.f), ATBTowerGame::AngleDelta(Game->GetAllyAngle(), Game->GetBoss().Angle) < 0.f);
			DrawTextShadowed(bFrost ? TEXT("Borzymir (sojusznik)") : TEXT("Morwid (sojusznik)"), Feet.X, Feet.Y - 305.f * Scale, 0.85f, bFrost ? TaleRgb(190, 235, 255) : TaleRgb(230, 170, 255), true);
		}
	}
}

void ATBHUD::DrawDrain()
{
	const TArray<FVector2D>& Targets = Game->GetDrainTargets();
	if (Targets.Num() == 0)
	{
		return;
	}
	const float WalkR = Game->GetWalkRadius();
	const FVector2D From = Project(WalkR + 10.f, ATBTowerGame::AngleDelta(CameraAngle, Game->GetPlayerAngle()), Game->GetPlayerHeight() + 88.f);
	for (int32 Index = 0; Index < Targets.Num(); ++Index)
	{
		const FVector2D To = Project(WalkR + 10.f, ATBTowerGame::AngleDelta(CameraAngle, static_cast<float>(Targets[Index].X)), static_cast<float>(Targets[Index].Y));
		const FVector2D Along = To - From;
		const FVector2D Across = FVector2D(-Along.Y, Along.X).GetSafeNormal();
		for (int32 Strand = 0; Strand < 2; ++Strand)
		{
			FVector2D Last = From;
			for (int32 Step = 1; Step <= 16; ++Step)
			{
				const float T = Step / 16.f;
				const float Wave = FMath::Sin(T * 11.f + Time * 16.f + Strand * PI + Index) * 24.f * FMath::Sin(T * PI);
				const FVector2D Next = From + Along * T + Across * Wave * Scale;
				DrawLineQuad(Last, Next, (Strand == 0 ? 9.f : 5.f) * Scale, Strand == 0 ? TaleRgb(150, 8, 40, 0.9f) : TaleRgb(255, 90, 110));
				Last = Next;
			}
		}
		for (int32 Drop = 0; Drop < 4; ++Drop)   // krople życia płyną do gracza
		{
			const float T = 1.f - FMath::Frac(Time * 1.6f + Drop * 0.25f);
			DrawSprite(Art(TEXT("ui_heart")), From + Along * T, FVector2D(26.f, 26.f) * Scale, FVector2D(0.5f, 0.5f));
		}
		DrawSheet(AnimArt(TBData::Drain), FMath::Frac(Time * 1.8f), To, FVector2D(170.f, 170.f) * Scale, 0.f, TaleGray(1.f, 0.9f));
	}
}

// ------------------------------------------------------------------ interfejs: chwała, moce, komunikaty

void ATBHUD::DrawGloryRow(float X, float Y, float W, float H)
{
	const int32 Glory = Game->GetGlory();
	const FLinearColor Color = Glory >= 0 ? TaleRgb(255, 215, 90) : TaleRgb(220, 50, 90);
	const float LabelW = 170.f * Scale * TextMul;
	DrawTextShadowed(GloryWord(Glory), X, Y, 0.65f, Color, false);
	const float BarX = X + LabelW;
	const float BarW = W - LabelW;
	const float BarH = H * 0.5f;
	const float BarY = Y + H * 0.2f;
	DrawPixelBar(BarX, BarY, BarW, BarH, 0.f, 0.f, Color, Color);
	const float Mid = BarX + BarW * 0.5f;
	const float Part = BarW * 0.5f * FMath::Abs(Glory) / 100.f;
	DrawRectColor(Glory >= 0 ? Mid : Mid - Part, BarY, Part, BarH, Color, Color * 0.65f);
	DrawRectColor(Mid - 2.f * Scale, BarY - 3.f * Scale, 4.f * Scale, BarH + 6.f * Scale, TaleGray(1.f), TaleGray(1.f));
	if (IsMouseOver(X, Y, W, H))
	{
		Tooltip.bShow = true;
		Tooltip.Title = FString::Printf(TEXT("Chwała: %d   Dusze: %d"), Glory, Game->GetSouls());
		Tooltip.TitleColor = Color;
		Tooltip.Add(FString::Printf(TEXT("Uratowani: %d   Poświęceni: %d"), Game->GetSavedCount(), Game->GetSacrificedCount()), TaleGray(1.f));
		Tooltip.Add(TEXT("Wysoka chwała: zniżki i łaski światła. Niska: postacie tobą gardzą, a potem atakują."), TaleRgb(210, 220, 255));
		Tooltip.Add(TEXT("Dusze odblokowują zakazane moce. Przy -80 przechodzisz na stronę mroku."), TaleRgb(255, 170, 190));
	}
}

void ATBHUD::DrawPowerSlot(float X, float Y, float Slot)
{
	const int32 Power = Game->GetSelectedPower();
	const TBData::FPowerDef& Def = TBData::Powers[Power];
	const bool bOpen = Game->IsPowerUnlocked(Power);
	const bool bLight = Def.Glory > 0;
	DrawRectColor(X, Y, Slot, Slot, FLinearColor(0.03f, 0.02f, 0.08f, 0.8f), bLight ? FLinearColor(0.12f, 0.1f, 0.03f, 0.85f) : FLinearColor(0.12f, 0.f, 0.05f, 0.85f));
	DrawFrame(X, Y, Slot, Slot, 2.f * Scale, bOpen ? (bLight ? TaleRgb(255, 220, 110) : TaleRgb(235, 60, 90)) : TaleRgb(80, 70, 100));
	DrawSprite(Art(*FString::Printf(TEXT("icon_power_%d"), Power)), FVector2D(X + Slot * 0.5f, Y + Slot * 0.5f), FVector2D(Slot, Slot) * 0.82f, FVector2D(0.5f, 0.5f), false, 0.f, TaleGray(bOpen ? 1.f : 0.3f));
	const float Cooldown = Game->GetPowerCooldown(Power);
	if (bOpen && Cooldown > 0.f)
	{
		const float Fill = Slot * FMath::Clamp(Cooldown / FMath::Max(0.1f, Def.Cooldown), 0.f, 1.f);
		DrawRectColor(X, Y + Slot - Fill, Slot, Fill, FLinearColor(0, 0, 0, 0.6f), FLinearColor(0, 0, 0, 0.6f));
		DrawTextShadowed(FString::Printf(TEXT("%.0f"), FMath::CeilToFloat(Cooldown)), X + Slot * 0.5f, Y + Slot * 0.3f, 1.f, TaleGray(1.f), true);
	}
	DrawTextShadowed(TEXT("B"), X + 5.f * Scale, Y + 1.f * Scale, 0.6f, TaleGray(1.f), false);
	if (IsMouseOver(X, Y, Slot, Slot))
	{
		Tooltip.bShow = true;
		Tooltip.Title = Def.Name;
		Tooltip.TitleColor = bLight ? TaleRgb(255, 225, 130) : TaleRgb(255, 110, 130);
		Tooltip.Add(Def.Description, TaleGray(1.f));
		for (int32 Index = 0; Index < TBData::PowerCount; ++Index)
		{
			const TBData::FPowerDef& Other = TBData::Powers[Index];
			Tooltip.Add(FString::Printf(TEXT("%s: %s %d%s"), Other.Name, Other.Souls > 0 ? TEXT("dusze") : TEXT("chwała"), Other.Souls > 0 ? Other.Souls : Other.Glory, Game->IsPowerUnlocked(Index) ? TEXT("  (masz)") : TEXT("")),
				Game->IsPowerUnlocked(Index) ? TaleRgb(150, 240, 150) : TaleRgb(170, 160, 190));
		}
		Tooltip.Add(TEXT("B - użyj, N - zmień moc."), TaleRgb(170, 220, 255));
	}
}

void ATBHUD::DrawStoryBanners()
{
	const float W = Canvas->ClipX;
	if (Mode->IsGameOver() || Game->IsMenuOpen())
	{
		return;
	}
	const float GloryAge = Game->GetGloryAge();
	if (GloryAge >= 0.f && GloryAge < 2.2f && Game->GetGloryDelta() != 0)
	{
		const int32 Delta = Game->GetGloryDelta();
		const float Alpha = FMath::Clamp((2.2f - GloryAge) * 2.f, 0.f, 1.f);
		const float Y = (610.f - 50.f * GloryAge) * Scale;
		DrawPixelText3D(FString::Printf(TEXT("%s%d CHWAŁY"), Delta > 0 ? TEXT("+") : TEXT(""), Delta), W * 0.5f, Y, 2.f * Scale, TaleRgb(255, 255, 235, Alpha), Delta > 0 ? TaleRgb(255, 205, 70, Alpha) : TaleRgb(225, 40, 80, Alpha),
			Delta > 0 ? TaleRgb(120, 70, 20, Alpha) : TaleRgb(70, 6, 40, Alpha), 5);
	}
	if (!Game->IsStory() || Game->IsStoryDone())
	{
		return;
	}
	const int32 StoryLevel = Game->GetStoryLevel();
	if (StoryLevel > ShownStoryLevel)
	{
		ShownStoryLevel = StoryLevel;
		StoryBannerTime = Time;
	}
	const float Age = Time - StoryBannerTime;
	if (Age < 4.5f)
	{
		const TBData::FStoryLevel& Def = TBData::StoryLevels[StoryLevel];
		const FLinearColor Glow = TaleRgb(TBData::Zones[Def.Zone].Glow[0], TBData::Zones[Def.Zone].Glow[1], TBData::Zones[Def.Zone].Glow[2]);
		const float Alpha = FMath::Clamp(FMath::Min(Age * 3.f, (4.5f - Age) * 2.f), 0.f, 1.f);
		DrawRectColor(0.f, 330.f * Scale, W, 270.f * Scale, FLinearColor(0.f, 0.f, 0.02f, 0.55f * Alpha), FLinearColor(0.f, 0.f, 0.02f, 0.55f * Alpha));
		DrawTextShadowed(FString::Printf(TEXT("POZIOM %d / %d"), StoryLevel + 1, TBData::StoryLevelCount), W * 0.5f, 345.f * Scale, 1.4f, TaleRgb(255, 235, 170, Alpha), true);
		DrawPixelText3D(Def.Name, W * 0.5f, 405.f * Scale, 3.8f * Scale, TaleRgb(255, 255, 240, Alpha), FLinearColor(Glow.R, Glow.G, Glow.B, Alpha), TaleRgb(60, 30, 80, Alpha), 7);
		DrawTextShadowed(Def.Goal, W * 0.5f, 550.f * Scale, 1.05f, TaleGray(1.f, Alpha), true);
	}
}

// ------------------------------------------------------------------ decyzja o losie więźnia

// ------------------------------------------------------------------ cutscenki

void ATBHUD::DrawActor(int32 Who, const FVector2D& Feet, float Height, bool bTalking, const FTBSceneActor& Stage)
{
	const bool bAlt = FMath::Fmod(RealTime, bTalking ? 0.26f : 1.2f) < (bTalking ? 0.13f : 0.6f);
	const FLinearColor Tint = Stage.Hurt > 0.f ? FLinearColor(1.f, 1.f - 0.5f * Stage.Hurt, 1.f - 0.5f * Stage.Hurt, 1.f) : TaleGray(1.f);
	const float Lean = Stage.bFallen ? (Stage.bFacingRight ? -88.f : 88.f) : 0.f;
	const FVector2D Place = Stage.bFallen ? Feet - FVector2D(0.f, Height * 0.12f) : Feet;
	DrawSprite(Art(TEXT("fx_blob")), Feet, FVector2D(Height * 0.7f, Height * 0.1f), FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(0.f, 0.f, 0.f, 0.45f));
	if (Who == TBData::ActorHero)
	{
		const FVector2D Body(Height * 1.35f, Height * 1.35f);
		const bool bWalk = FMath::Abs(Stage.TargetX - Stage.X) > 0.002f;
		if (!Stage.bFallen)
		{
			DrawMoralAura(Place, Body);
		}
		DrawKnightLayers(Stage.bFallen ? TEXT("knight_splat") : (Stage.Jump > 0.f ? TEXT("knight_jump") : (Stage.Lunge > 0.f ? TEXT("knight_dash") : (Stage.Hurt > 0.f ? TEXT("knight_hurt")
			: (bWalk ? HeroRunFrame(RealTime * 12.f) : HeroIdleFrame(RealTime))))), Place, Body, !Stage.bFacingRight, 0.f, Tint);
		if (!Stage.bFallen)
		{
			DrawMoralMarks(Place, Body);
		}
		return;
	}
	FString Name;
	float Aspect = 1.f;            // szerokość / wysokość
	float FootY = 62.f / 64.f;
	float Grow = 1.f;
	bool bFlip = !Stage.bFacingRight;
	switch (Who)
	{
	case TBData::ActorFrost:
		Name = Stage.bFallen ? TEXT("boss_frost_3") : (Stage.Lunge > 0.f ? TEXT("boss_frost_2") : (bAlt ? TEXT("boss_frost_0") : TEXT("boss_frost_1")));
		Aspect = 72.f / 76.f;
		FootY = 74.f / 76.f;
		Grow = 1.3f;
		break;
	case TBData::ActorWarlock:
		Name = (Stage.Lunge > 0.f || bTalking) && bAlt ? TEXT("boss_lock_1") : TEXT("boss_lock_0");
		Aspect = 72.f / 76.f;
		FootY = 74.f / 76.f;
		Grow = 1.25f;
		break;
	case TBData::ActorBeast:
		Name = bAlt ? TEXT("boss_lock_2") : TEXT("boss_lock_3");
		Aspect = 72.f / 76.f;
		FootY = 74.f / 76.f;
		Grow = 1.45f;
		break;
	case TBData::ActorVillager:
		Name = Stage.Hurt > 0.f || Stage.bFallen || Game->GetSceneId() == 0 ? TEXT("villager_0_2") : (bAlt ? TEXT("villager_0_1") : TEXT("villager_0_2"));
		Aspect = 40.f / 52.f;
		FootY = 50.f / 52.f;
		Grow = 0.92f;
		bFlip = false;
		break;
	case TBData::ActorFootballer:
		Name = Stage.Jump > 0.f || Stage.Lunge > 0.f ? TEXT("boss_foot_2") : (bAlt ? TEXT("boss_foot_0") : TEXT("boss_foot_1"));
		Aspect = 64.f / 76.f;
		FootY = 74.f / 76.f;
		Grow = 1.2f;
		break;
	case TBData::ActorRat:
		Name = bAlt ? TEXT("boss_rat_0") : TEXT("boss_rat_1");
		Aspect = 320.f / 256.f;
		FootY = 0.97f;
		Grow = 1.15f;
		break;
	case TBData::ActorGolem:
		Name = Stage.Lunge > 0.f || Stage.Jump > 0.f ? TEXT("boss_golem_2") : (bAlt ? TEXT("boss_golem_0") : TEXT("boss_golem_1"));
		FootY = 0.97f;
		Grow = 1.45f;
		break;
	case TBData::ActorWitch:
		Name = (Stage.Lunge > 0.f || bTalking) && bAlt ? TEXT("boss_witch_1") : TEXT("boss_witch_0");
		FootY = 0.96f;
		Grow = 1.25f;
		break;
	case TBData::ActorSphinx:
		Name = bAlt ? TEXT("sphinx_0") : TEXT("sphinx_1");
		Aspect = 1.2f;
		FootY = 0.99f;
		Grow = 1.35f;
		break;
	case TBData::ActorDragon:
		Name = Stage.Lunge > 0.f || Stage.Jump > 0.f ? TEXT("boss_dragon_2") : (bAlt ? TEXT("boss_dragon_0") : TEXT("boss_dragon_1"));
		Aspect = 112.f / 96.f;
		FootY = 92.f / 96.f;
		Grow = 1.6f;
		break;
	case TBData::ActorBulldozer:
		Name = Stage.Lunge > 0.f || Stage.Jump > 0.f ? TEXT("boss_dozer_2") : (bAlt ? TEXT("boss_dozer_0") : TEXT("boss_dozer_1"));
		Aspect = 112.f / 80.f;
		FootY = 78.f / 80.f;
		Grow = 1.35f;
		break;
	case TBData::ActorClock:
		Name = Stage.Lunge > 0.f || Stage.Jump > 0.f ? TEXT("boss_clock_2") : (bAlt ? TEXT("boss_clock_0") : TEXT("boss_clock_1"));
		Aspect = 64.f / 76.f;
		FootY = 74.f / 76.f;
		Grow = 1.25f;
		break;
	case TBData::ActorCow:
		Name = Stage.Lunge > 0.f || Stage.Jump > 0.f ? TEXT("boss_cow_2") : (bAlt ? TEXT("boss_cow_0") : TEXT("boss_cow_1"));
		Aspect = 112.f / 84.f;
		FootY = 82.f / 84.f;
		Grow = 1.35f;
		break;
	case TBData::ActorCatcher:
	case TBData::ActorMagician:
	case TBData::ActorFurrier:
	case TBData::ActorChef:
		Name = FString::Printf(TEXT("guard%d_%d"), Who - TBData::ActorCatcher, Stage.Lunge > 0.f || Stage.Jump > 0.f ? 2 : (bAlt ? 0 : 1));
		FootY = 245.f / 256.f;
		Grow = 1.3f;
		break;
	default:
	{
		const int32 Look = Who == TBData::ActorKeeper ? 8 : (Who == TBData::ActorVendor ? 1 : (Who == TBData::ActorHelga ? 5 : (Who == TBData::ActorZenon ? 6 : 0)));
		Name = NpcArtName(Look, bAlt ? 1 : 0);
		Grow = 1.1f;
		bFlip = false;
		break;
	}
	}
	const float H = Height * Grow;
	DrawSprite(Art(*Name), Place, FVector2D(H * Aspect, H), FVector2D(0.5f, FootY), bFlip, Lean, Tint);
}

void ATBHUD::DrawSceneMenu()
{
	const int32 Id = Game->GetSceneId();
	if (Id < 0 || Id >= TBData::SceneCount)
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float ShakePower = Game->GetSceneShake() * 16.f * Scale;
	const FVector2D Shake(FMath::Sin(RealTime * 71.f) * ShakePower, FMath::Cos(RealTime * 57.f) * ShakePower);
	int32 Speaker = 0;
	const FString Text = Game->GetSceneText(Speaker);
	const int32 Typed = FMath::FloorToInt(Game->GetSceneAge() * ATBTowerGame::SceneTextSpeed);
	const bool bTalking = Typed < Text.Len();

	// tło z wolnym najazdem kamery
	DrawRectColor(0.f, 0.f, W, H, TaleRgb(6, 3, 12), TaleRgb(6, 3, 12));
	const int32 Back = TBData::SceneBackgrounds[Id];
	const bool bLair = Back >= 8;   // kryjówki bossów: szeroki plan, na którym widać całą scenografię
	const float Zoom = (bLair ? 1.05f : 1.12f) + 0.02f * FMath::Sin(RealTime * 0.25f);
	const FVector2D BackSize((bLair ? FMath::Max(W * 1.03f, H * 450.f / 240.f) : FMath::Max(W, H * 16.f / 9.f)) * Zoom, H * Zoom);
	FVector2D BackPos(W * 0.5f + FMath::Sin(RealTime * 0.17f) * 22.f * Scale, H * 0.66f - BackSize.Y * (bLair ? 158.f / 240.f : 0.8f));
	const float PanY = -static_cast<float>(BackPos.Y) * 0.96f * Game->GetScenePan();   // kamera zadziera głowę do góry
	BackPos.Y += PanY;
	DrawSprite(Art(*FString::Printf(TEXT("scene_%d"), Back)), BackPos + Shake, BackSize, FVector2D(0.5f, 0.f));
	if (Back == 0)
	{
		DrawTowerRise(BackPos + Shake, BackSize, Speaker == 0);
	}
	if (Back == 5)
	{
		const float Beat = FMath::Pow(FMath::Abs(FMath::Sin(RealTime * 2.2f)), 6.f);   // Serce Wieży bije
		DrawSprite(Art(TEXT("fx_glow")), FVector2D(BackPos.X, BackPos.Y + BackSize.Y * 0.36f) + Shake, FVector2D(700.f, 700.f) * (0.8f + 0.4f * Beat) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, TaleRgb(255, 70, 190, 0.35f + 0.35f * Beat), SE_BLEND_Additive);
	}
	for (int32 Mote = 0; Mote < 26; ++Mote)   // drobinki w powietrzu
	{
		const float Seed = FMath::Frac(FMath::Abs(FMath::Sin(Mote * 12.99f)) * 4375.8f);
		const float Rise = FMath::Frac(Seed * 7.f + RealTime * (0.02f + 0.05f * Seed));
		const TBData::FZoneDef& Tone = TBData::Zones[Back < TBData::ZoneCount ? (Back == 2 ? TBData::ZoneIce : (Back == 1 ? TBData::ZoneLava : Back)) : 0];
		DrawRectColor(FMath::Frac(Seed * 31.f) * W, (Back == 2 ? Rise : 1.f - Rise) * H * 0.7f, 5.f * Scale, 5.f * Scale, TaleRgb(Tone.Glow[0], Tone.Glow[1], Tone.Glow[2], 0.6f), TaleRgb(Tone.Glow[0], Tone.Glow[1], Tone.Glow[2], 0.6f));
	}

	// aktorzy: mówiący na wierzchu i lekko większy
	const float Ground = H * 0.7f + PanY;
	auto ActorFeet = [&](int32 Who)
	{
		const FTBSceneActor& Stage = Game->GetActorState(Who);
		const bool bWalk = FMath::Abs(Stage.TargetX - Stage.X) > 0.002f;
		const float Bounce = FMath::Abs(FMath::Sin(RealTime * 11.f)) * (bWalk ? 14.f : (bTalking && Who == Speaker ? 7.f : 0.f)) + FMath::Sin(Stage.Jump * PI) * 150.f;
		const float Push = FMath::Sin(Stage.Lunge * PI) * 230.f * (Stage.bFacingRight ? 1.f : -1.f);
		const float Tremble = Stage.Hurt > 0.f ? FMath::Sin(RealTime * 60.f) * 9.f * Stage.Hurt : 0.f;
		return FVector2D(Stage.X * W + (Push + Tremble) * Scale, Ground - Bounce * Scale) + Shake;
	};
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		for (int32 Who = 1; Who < TBData::ActorCount; ++Who)
		{
			const FTBSceneActor& Stage = Game->GetActorState(Who);
			if (Stage.bVisible && (Who == Speaker) == (Pass == 1))
			{
				DrawActor(Who, ActorFeet(Who), (Who == Speaker ? 385.f : 360.f) * Scale, bTalking && Who == Speaker, Stage);
			}
		}
	}
	// przedmiot rzucony w aktora: łuk, trafienie w nos i odbicie na podłogę
	const float Toss = Game->GetSceneThrowAge();
	if (Toss >= 0.f && Toss < 1.5f)
	{
		const FVector2D Hand = ActorFeet(Game->GetSceneThrowFrom()) - FVector2D(0.f, 230.f * Scale);
		const FVector2D Nose = ActorFeet(Game->GetSceneThrowTo()) - FVector2D(0.f, 230.f * Scale);
		const float Away = Hand.X > Nose.X ? -1.f : 1.f;
		FVector2D Spot;
		if (Toss < 0.5f)
		{
			const float T = Toss / 0.5f;
			Spot = FMath::Lerp(Hand, Nose, T);
			Spot.Y -= FMath::Sin(T * PI) * 170.f * Scale;
		}
		else
		{
			const float T = Toss - 0.5f;
			Spot = Nose + FVector2D(Away * -190.f * T, -420.f * T + 900.f * T * T) * Scale;
			Spot.Y = FMath::Min(static_cast<float>(Spot.Y), Ground - 36.f * Scale);
		}
		DrawSprite(Art(*FString::Printf(TEXT("prop_throw_%d"), Game->GetSceneThrowArt())), Spot, FVector2D(120.f, 120.f) * Scale, FVector2D(0.5f, 0.5f), false,
			Spot.Y >= Ground - 37.f * Scale ? 0.f : Toss * 700.f * Away, TaleGray(1.f, FMath::Clamp((1.5f - Toss) * 4.f, 0.f, 1.f)));
		if (Toss > 0.5f && Toss < 1.f)
		{
			const float Pop = (Toss - 0.5f) / 0.5f;
			DrawPixelText3D(TEXT("BONK!"), Nose.X, Nose.Y - (150.f + 60.f * Pop) * Scale, 2.4f * Scale, TaleRgb(255, 250, 170), TaleRgb(255, 150, 40), TaleRgb(120, 30, 40), 6);
		}
	}
	// animacja mocy na aktorze (albo na środku sceny)
	if (Game->GetSceneAnim() >= 0 && Game->GetSceneAnimAge() < 1.1f)
	{
		const int32 Who = Game->GetSceneAnimActor();
		const FVector2D Spot = Who > 0 ? ActorFeet(Who) - FVector2D(0.f, 190.f * Scale) : FVector2D(W * 0.5f, H * 0.42f);
		const float T = Game->GetSceneAnimAge() / 1.1f;
		DrawSprite(Art(TEXT("fx_glow")), Spot, FVector2D(900.f, 700.f) * (1.f - T) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, TaleRgb(255, 240, 220, 0.4f * (1.f - T)), SE_BLEND_Additive);
		DrawSheet(AnimArt(Game->GetSceneAnim()), T, Spot, FVector2D(580.f, 580.f) * Scale, 0.f, TaleGray(1.f, FMath::Clamp((1.f - T) * 5.f, 0.f, 1.f)));
	}

	// kinowe pasy i okno dialogu
	DrawRectColor(0.f, 0.f, W, 76.f * Scale, TaleRgb(4, 2, 8), TaleRgb(4, 2, 8));
	const float BoxY = H * 0.75f;
	DrawRectColor(0.f, BoxY, W, H - BoxY, TaleRgb(4, 2, 8), TaleRgb(4, 2, 8));
	const float BoxX = 120.f * Scale;
	const float BoxW = W - 240.f * Scale;
	const float BoxH = H - BoxY - 58.f * Scale;
	const FLinearColor Accent = Speaker == TBData::ActorFrost ? TaleRgb(140, 215, 255) : (Speaker == TBData::ActorWarlock || Speaker == TBData::ActorBeast ? TaleRgb(210, 90, 255) : (Speaker == TBData::ActorHero ? TaleRgb(255, 205, 90)
		: (Speaker == 0 ? TaleRgb(150, 140, 175) : ((Speaker >= TBData::ActorFootballer && Speaker <= TBData::ActorSphinx) || Speaker >= TBData::ActorCatcher ? TaleRgb(255, 120, 90) : TaleRgb(140, 230, 160)))));
	DrawRectColor(BoxX - 6.f * Scale, BoxY + 8.f * Scale, BoxW + 12.f * Scale, BoxH + 12.f * Scale, Accent, Accent * 0.6f);
	DrawRectColor(BoxX, BoxY + 14.f * Scale, BoxW, BoxH, TaleRgb(34, 25, 60), TaleRgb(18, 12, 36));
	if (Speaker > 0)
	{
		float NameW = 0.f;
		float NameH = 0.f;
		MeasureText(TBData::ActorNames[Speaker], NameW, NameH, 1.05f * Scale * TextMul);
		const float TagX = Game->GetActorState(Speaker).X > 0.5f ? BoxX + BoxW - NameW - 80.f * Scale : BoxX + 40.f * Scale;
		const float TagH = TextHeight(1.05f) + 12.f * Scale;
		DrawRectColor(TagX - 24.f * Scale, BoxY - TagH * 0.6f, NameW + 48.f * Scale, TagH, TaleRgb(6, 3, 12), TaleRgb(6, 3, 12));
		DrawRectColor(TagX - 20.f * Scale, BoxY - TagH * 0.6f + 4.f * Scale, NameW + 40.f * Scale, TagH - 8.f * Scale, Accent * 0.55f, Accent * 0.35f);
		DrawTextShadowed(TBData::ActorNames[Speaker], TagX, BoxY - TagH * 0.6f + 6.f * Scale, 1.05f, TaleGray(1.f), false);
	}
	if (Game->IsSceneChoosing() && Game->GetSceneReply() < 0 && !bTalking)
	{
		int32 Seen = 0;
		const float BH = (BoxH - 34.f * Scale) * 0.5f;
		const bool bFinale = Id == TBData::SceneFinale;
		for (const TBData::FSceneChoice& Choice : TBData::SceneChoices)
		{
			if (Choice.Scene == Id)
			{
				MenuButton(FString::Printf(TEXT("%d.  %s"), Seen + 1, Choice.Text), BoxX + 40.f * Scale, BoxY + 24.f * Scale + Seen * (BH + 8.f * Scale), BoxW - 80.f * Scale, BH, ETBUiAction::SceneChoice, Seen,
					Seen == 0 ? (bFinale ? TaleRgb(50, 130, 210) : TaleRgb(64, 130, 90)) : (bFinale ? TaleRgb(130, 24, 110) : TaleRgb(130, 40, 70)));
				++Seen;
			}
		}
		DrawTextShadowed(TEXT("Klawisz 1 albo 2. Tego wyboru nie da się cofnąć."), W * 0.5f, H - 36.f * Scale, 0.7f, TaleRgb(190, 180, 215), true);
		return;
	}
	const float TextScale = Speaker == 0 ? 1.15f : 1.3f;
	DrawWrapped(bTalking ? Text.Left(FMath::Max(1, Typed)) : Text, W * 0.5f, BoxY + (Speaker == 0 ? 34.f : 46.f) * Scale, BoxW - 110.f * Scale, TextScale, Speaker == 0 ? TaleRgb(225, 215, 245) : TaleGray(1.f));
	if (!bTalking && FMath::Fmod(RealTime, 0.8f) < 0.5f)
	{
		DrawTextShadowed(TEXT(">"), BoxX + BoxW - 44.f * Scale, BoxY + BoxH - 34.f * Scale, 1.2f, Accent, false);
	}
	DrawTextShadowed(TEXT("SPACJA / E / klik - dalej        Esc - pomiń scenę"), W * 0.5f, H - 36.f * Scale, 0.7f, TaleRgb(170, 160, 195), true);
	Buttons.Add({ FVector2D(0.f, 0.f), FVector2D(W, H), ETBUiAction::SceneNext, 0 });
}

void ATBHUD::DrawTowerRise(const FVector2D& BackPos, const FVector2D& BackSize, bool bNarrator)
{
	// spokojna wieś, w której spod wychodka wyrasta wieża; krowa jedzie na dachu
	const float T = Game->GetTowerTime();
	const float Rise = ATBTowerGame::TowerRiseAt(T);
	const float Cell = BackSize.Y / 90.f;                       // jeden piksel tła na ekranie
	const float GroundY = BackPos.Y + BackSize.Y * 0.8f;
	const float MidX = BackPos.X;
	const float Brick = Cell * 0.88f;                           // piksel wieży: cała z krową mieści się w kadrze
	const float Top = GroundY - FMath::Lerp(-9.f, 66.f, Rise) * Brick;
	const float CowY = FMath::Min(GroundY + 0.5f * Cell, Top + 12.f * Brick);   // stoi na łące, póki dach jej nie podniesie
	const bool bGrowing = T >= 0.f && Rise < 1.f;
	const float Rattle = bGrowing ? FMath::Sin(RealTime * 83.f) * 0.45f * Cell : 0.f;
	if (T >= 0.f)
	{
		const bool bAwake = Rise >= 1.f && !(FMath::Fmod(RealTime, 3.7f) < 0.14f);
		if (bAwake)
		{
			const float Beat = 0.6f + 0.4f * FMath::Sin(RealTime * 3.f);
			DrawSprite(Art(TEXT("fx_glow")), FVector2D(MidX, Top + 30.f * Brick), FVector2D(74.f, 60.f) * Cell, FVector2D(0.5f, 0.5f), false, 0.f, TaleRgb(255, 40, 100, 0.35f * Beat), SE_BLEND_Additive);
		}
		DrawSprite(Art(bAwake ? TEXT("tower_1") : TEXT("tower_0")), FVector2D(MidX + Rattle, Top), FVector2D(60.f, 76.f) * Brick, FVector2D(0.5f, 0.f));
	}
	// krowa: najpierw na łące, potem na dachu
	DrawSprite(Art(FMath::Fmod(RealTime, 2.6f) < 0.3f ? TEXT("prop_cow_1") : TEXT("prop_cow_0")), FVector2D(MidX - 4.f * Cell + (CowY < GroundY ? Rattle : 0.f), CowY), FVector2D(26.f, 18.f) * Cell, FVector2D(0.5f, 17.f / 18.f));
	DrawSprite(Art(TEXT("scene_ground")), FVector2D(BackPos.X, GroundY), FVector2D(BackSize.X, BackSize.Y * 0.2f), FVector2D(0.5f, 0.f));

	// wychodek: trzęsie się, a potem startuje w kosmos
	const float Fly = T - 0.9f;
	if (Fly < 3.2f)
	{
		FVector2D Spot(MidX + 15.f * Cell, GroundY + Cell);
		float Spin = T > 0.f ? FMath::Sin(RealTime * 47.f) * 5.f : 0.f;
		if (Fly > 0.f)
		{
			Spot += FVector2D(Fly * 13.f * Cell, (-78.f * Fly + 19.f * Fly * Fly) * Cell);
			Spin = Fly * 300.f;
		}
		DrawSprite(Art(TEXT("prop_outhouse")), Spot - FVector2D(0.f, 11.f * Cell), FVector2D(16.f, 24.f) * Cell, FVector2D(0.5f, 0.5f), false, Spin);
		if (Fly > 0.1f && Fly < 2.4f)
		{
			DrawTextShadowed(TEXT("ZAJĘTEEE!"), Spot.X, Spot.Y - 30.f * Cell, 1.3f, TaleRgb(255, 240, 150), true);
		}
	}
	if (T < 0.f)
	{
		return;
	}
	// kwadratowy kurz i kamienie przy każdym szarpnięciu
	for (int32 Bit = 0; Bit < 48; ++Bit)
	{
		const float Birth = 0.9f + 0.55f * (Bit % 6);
		const float Age = T - Birth;
		if (Age < 0.f || Age > 1.3f)
		{
			continue;
		}
		const float Seed = FMath::Frac(FMath::Abs(FMath::Sin(Bit * 78.23f)) * 9631.7f);
		const float Seed2 = FMath::Frac(Seed * 37.f);
		const bool bRock = Bit % 3 == 0;
		const float Side = Bit % 2 ? 1.f : -1.f;
		const float X = MidX + Side * ((14.f + 14.f * Seed) + Age * (10.f + 34.f * Seed2)) * Cell;
		const float Y = GroundY - (bRock ? (70.f * (0.5f + Seed) * Age - 62.f * Age * Age) : Age * (6.f + 12.f * Seed2)) * Cell;
		const float Edge = (bRock ? 2.f + 2.f * Seed : 4.f + 6.f * Age) * Cell;
		const float Fade = FMath::Clamp((1.3f - Age) * 2.f, 0.f, 1.f);
		const FLinearColor Color = bRock ? TaleRgb(88, 68, 104, Fade) : TaleRgb(196, 168, 150, 0.6f * Fade);
		DrawRectColor(X - Edge * 0.5f, FMath::Min(Y, GroundY + 3.f * Cell) - Edge, Edge, Edge, Color, Color);
	}
	// błyskawice w chwili, gdy wieża staje i otwiera oczy
	const float Zap = T - 4.35f;
	if (Zap > 0.f && Zap < 0.9f)
	{
		const float Flash = FMath::Max(0.f, 1.f - Zap / 0.35f);
		DrawRectColor(0.f, 0.f, Canvas->ClipX, Canvas->ClipY, TaleRgb(255, 235, 255, 0.75f * Flash), TaleRgb(255, 200, 255, 0.55f * Flash));
		if (FMath::Fmod(Zap, 0.24f) < 0.14f)
		{
			for (int32 Bolt = -1; Bolt <= 1; Bolt += 2)
			{
				FVector2D From(MidX + Bolt * 34.f * Cell, 0.f);
				for (int32 Joint = 1; Joint <= 6; ++Joint)
				{
					const FVector2D To(MidX + Bolt * (34.f - Joint * 2.4f + (Joint % 2 ? 6.f : -3.f)) * Cell, Top + 14.f * Cell * (Joint / 6.f) + (Joint - 6) * 5.f * Cell);
					DrawLineQuad(From, To, 1.6f * Cell, TaleRgb(214, 120, 255));
					DrawLineQuad(From, To, 0.7f * Cell, TaleRgb(255, 250, 255));
					From = To;
				}
			}
		}
	}
	if (Zap > 0.1f && Zap < 3.6f && bNarrator)
	{
		const float Pop = FMath::Min(1.f, (Zap - 0.1f) / 0.18f);
		const float Slam = 1.f + 1.6f * (1.f - Pop);
		DrawPixelText3D(TEXT("WIEŻA!"), MidX, Canvas->ClipY * 0.55f, 5.f * Slam * Scale, TaleRgb(255, 240, 250), TaleRgb(255, 70, 130), TaleRgb(80, 6, 50), 10);
	}
}

void ATBHUD::DrawVictoryMenu()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const int32 Ending = FMath::Clamp(Game->GetSceneId() - TBData::EndingHero, 0, 3);
	static const TCHAR* Names[4] = { TEXT("BOHATER WIEŻY"), TEXT("ODKUPIENIE"), TEXT("WŁADCA MROKU"), TEXT("ZDRAJCA") };
	const bool bGood = Ending < 2;
	const FLinearColor Color = bGood ? TaleRgb(255, 205, 80) : TaleRgb(230, 40, 100);
	DrawSprite(Art(bGood ? TEXT("scene_7") : TEXT("scene_6")), FVector2D(W * 0.5f, H * 0.5f), FVector2D(FMath::Max(W, H * 16.f / 9.f), H), FVector2D(0.5f, 0.5f), false, 0.f, TaleGray(0.65f));
	for (int32 Ray = 0; Ray < 10; ++Ray)
	{
		DrawSprite(Art(TEXT("fx_ray")), FVector2D(W * 0.5f, 250.f * Scale), FVector2D(160.f, 1300.f) * Scale, FVector2D(0.5f, 1.f), false, Ray * 36.f + RealTime * 8.f, FLinearColor(Color.R, Color.G, Color.B, 0.14f), SE_BLEND_Additive);
	}
	DrawTextShadowed(TEXT("KONIEC FABUŁY"), W * 0.5f, 90.f * Scale, 1.5f, TaleRgb(255, 245, 220), true);
	DrawPixelText3D(Names[Ending], W * 0.5f, 160.f * Scale + FMath::Sin(RealTime * 2.f) * 8.f * Scale, 5.2f * Scale, TaleRgb(255, 255, 235), Color, bGood ? TaleRgb(120, 60, 20) : TaleRgb(60, 4, 40), 10);
	DrawKnightLayers(FMath::Fmod(RealTime, 1.f) < 0.5f ? TEXT("knight_cheer") : TEXT("knight_idle_0"), FVector2D(W * 0.2f, H * 0.86f), FVector2D(420.f, 420.f) * Scale, false, 0.f, TaleGray(1.f));
	DrawSprite(Art(bGood ? TEXT("boss_frost_0") : TEXT("boss_lock_0")), FVector2D(W * 0.8f, H * 0.86f), FVector2D(420.f, 443.f) * Scale, FVector2D(0.5f, 74.f / 76.f), true);

	const float BoxW = 760.f * Scale;
	const float BoxX = (W - BoxW) * 0.5f;
	float Y = 400.f * Scale;
	const float RowH = TextHeight(1.05f) + 10.f * Scale;
	int32 Seen = 0;
	for (int32 Bit = 0; Bit < 4; ++Bit)
	{
		Seen += (Mode->GetEndingsSeen() >> Bit) & 1;
	}
	const FString Labels[6] = { TEXT("Chwała"), TEXT("Uratowani"), TEXT("Poświęceni"), TEXT("Pokonani wrogowie"), TEXT("Upadki"), TEXT("Odkryte zakończenia") };
	const FString Values[6] = { FString::FromInt(Game->GetGlory()), FString::FromInt(Game->GetSavedCount()), FString::FromInt(Game->GetSacrificedCount()), FString::FromInt(Game->GetKillCount()), FString::FromInt(Game->GetStoryDeaths()),
		FString::Printf(TEXT("%d / 4"), Seen) };
	DrawRectColor(BoxX - 6.f * Scale, Y - 16.f * Scale, BoxW + 12.f * Scale, RowH * 6.f + 32.f * Scale, Color, Color * 0.5f);
	DrawRectColor(BoxX, Y - 10.f * Scale, BoxW, RowH * 6.f + 20.f * Scale, TaleRgb(30, 20, 50), TaleRgb(16, 10, 30));
	for (int32 Row = 0; Row < 6; ++Row)
	{
		float VW = 0.f;
		float VH = 0.f;
		MeasureText(Values[Row], VW, VH, 1.05f * Scale * TextMul);
		DrawTextShadowed(Labels[Row], BoxX + 40.f * Scale, Y, 1.05f, TaleRgb(215, 205, 240), false);
		DrawTextShadowed(Values[Row], BoxX + BoxW - 40.f * Scale - VW, Y, 1.05f, TaleRgb(255, 225, 140), false);
		Y += RowH;
	}
	Y += 36.f * Scale;
	const float BH = (52.f + 14.f * TextMul) * Scale;
	MenuButton(TEXT("GRAJ DALEJ (bez końca)"), BoxX, Y, BoxW, BH, ETBUiAction::StoryEnd, 0, TaleRgb(70, 160, 80));
	MenuButton(TEXT("MENU GŁÓWNE"), BoxX, Y + BH + 14.f * Scale, BoxW, BH, ETBUiAction::Command, ETBUiCommand::MainMenu, TaleRgb(90, 80, 150));
	DrawTextShadowed(TEXT("Inne wybory prowadzą do innych zakończeń."), W * 0.5f, H - 50.f * Scale, 0.8f, TaleRgb(210, 200, 230), true);
}

// ------------------------------------------------------------------ wybór trybu w menu głównym

float ATBHUD::DrawModeButtons(float CenterX, float Y)
{
	const float Pump = 1.f + 0.02f * FMath::Sin(RealTime * 5.f);
	const float BW = 440.f * Scale;
	const float BH = (54.f + 14.f * TextMul) * Scale;
	const float Gap = 22.f * Scale;
	const bool bSaved = Mode->HasStorySave();
	const auto StoryTip = [this](const TCHAR* Extra)
	{
		Tooltip.bShow = true;
		Tooltip.Title = TEXT("Tryb fabularny: Serce Wieży");
		Tooltip.TitleColor = TaleRgb(255, 150, 200);
		Tooltip.Add(TEXT("15 długich poziomów po 75 pięter, sceny, wybory i 4 zakończenia. Gra zapisuje się sama co kilka pięter. Po śmierci wybierasz: wracasz na najwyższe zdobyte piętro, ale bez plecaka i części złota, albo zaczynasz od nowa."), TaleGray(1.f));
		Tooltip.Add(Extra, TaleRgb(255, 225, 140));
	};
	if (bSaved)
	{
		// najważniejszy przycisk: wielki i od razu mówi, dokąd wracasz
		const int32 SavedFloor = Mode->GetStoryFloor();
		const int32 SavedLevel = FMath::Clamp(SavedFloor / TBData::FloorsPerLevel, 0, TBData::StoryLevelCount - 1);
		const float Wide = (2.f * BW + Gap) * Pump;
		if (MenuButton(TEXT("KONTYNUUJ FABUŁĘ"), CenterX - Wide * 0.5f, Y, Wide, BH, ETBUiAction::RunMode, 1, TaleRgb(200, 60, 130)))
		{
			StoryTip(TEXT("Wracasz dokładnie na to piętro, na którym skończyłeś, z całym ekwipunkiem."));
		}
		Y += BH + 6.f * Scale;
		DrawTextShadowed(FString::Printf(TEXT("Poziom %d: %s, piętro %d"), SavedLevel + 1, TBData::StoryLevels[SavedLevel].Name, SavedFloor), CenterX, Y, 0.85f, TaleRgb(255, 205, 230), true);
		Y += TextHeight(0.85f) + 8.f * Scale;
	}
	const FString NewLabel = !bSaved ? FString(TEXT("FABUŁA")) : (bConfirmNewStory ? FString(TEXT("KASUJE ZAPIS! NA PEWNO?")) : FString(TEXT("NOWA FABUŁA")));
	if (MenuButton(NewLabel, CenterX - BW - Gap * 0.5f, Y, BW, BH, ETBUiAction::RunMode, bSaved ? 2 : 1, bConfirmNewStory ? TaleRgb(190, 40, 40) : TaleRgb(130, 70, 150)))
	{
		StoryTip(bSaved ? TEXT("Zaczynasz od zera. Stary zapis zniknie, dlatego gra zapyta drugi raz.") : TEXT("Zaczynasz od samego dołu wieży."));
	}
	if (MenuButton(TEXT("BEZ KOŃCA"), CenterX + Gap * 0.5f, Y, BW, BH, ETBUiAction::RunMode, 0, TaleRgb(70, 170, 80)))
	{
		Tooltip.bShow = true;
		Tooltip.Title = TEXT("Tryb bez końca");
		Tooltip.TitleColor = TaleRgb(150, 240, 160);
		Tooltip.Add(TEXT("Wieża bez szczytu i bicie rekordów. Po śmierci wracasz do ostatniego obozu bez plecaka albo zaczynasz od nowa. Nie rusza zapisu fabuły."), TaleGray(1.f));
	}
	return Y + BH + 12.f * Scale;
}
