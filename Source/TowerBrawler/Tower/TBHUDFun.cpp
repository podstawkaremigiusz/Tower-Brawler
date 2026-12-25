// Tower Brawler – v14: strefy, syreny i QTE, towarzysze, rozmowy, schronisko, zdarzenia, energetyki, stary monitor.
#include "TBHUD.h"

#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"

namespace
{
	FLinearColor FunRgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}

	FLinearColor FunGray(float Value, float Alpha = 1.f)
	{
		return FLinearColor(Value, Value, Value, Alpha);
	}

	// tęcza: T 0..1 = pełne koło barw
	FLinearColor Rainbow(float T, float Alpha = 1.f)
	{
		auto Wave = [T](float Shift) { return 0.5f + 0.5f * FMath::Cos(6.2832f * (T + Shift)); };
		return FLinearColor(Wave(0.f), Wave(0.33f), Wave(0.67f), Alpha);
	}

	// stała "losowość" z numeru (te same drobinki w każdej klatce)
	float Hash01(int32 Seed)
	{
		return FMath::Frac(FMath::Abs(FMath::Sin(Seed * 12.9898f + 4.1414f)) * 43758.55f);
	}

	const TCHAR* RelationWord(int32 Value)
	{
		return Value >= 50 ? TEXT("Przyjaciel") : (Value >= 18 ? TEXT("Lubi cię") : (Value > -12 ? TEXT("Obojętność") : (Value > -45 ? TEXT("Niechęć") : TEXT("Wróg"))));
	}

	FLinearColor RelationColor(int32 Value)
	{
		return Value >= 18 ? FunRgb(130, 240, 140) : (Value > -12 ? FunRgb(220, 215, 235) : FunRgb(255, 120, 110));
	}
}

// ------------------------------------------------------------------ strefy

FString ATBHUD::ZoneArt(const TCHAR* Prefix, int32 Zone, const TCHAR* Suffix) const
{
	return FString::Printf(TEXT("%s%d%s"), Prefix, Zone, Suffix);
}

void ATBHUD::UpdateZoneColors()
{
	const TBData::FZoneDef& Def = TBData::Zones[Game->GetZone()];
	const FLinearColor Top = FunRgb(Def.SkyTop[0], Def.SkyTop[1], Def.SkyTop[2]);
	const FLinearColor Bottom = FunRgb(Def.SkyBottom[0], Def.SkyBottom[1], Def.SkyBottom[2]);
	const float Blend = bZoneColorsReady ? FMath::Min(1.f, GetWorld()->GetDeltaSeconds() * 1.2f) : 1.f;
	bZoneColorsReady = true;
	SkyTopNow = FMath::Lerp(SkyTopNow, Top, Blend);
	SkyBottomNow = FMath::Lerp(SkyBottomNow, Bottom, Blend);
	if (Game->GetEventTime(TBData::EventDisco) > 0.f)
	{
		SkyTopNow = FMath::Lerp(SkyTopNow, Rainbow(RealTime * 0.5f) * 0.35f, 0.2f);
		SkyBottomNow = FMath::Lerp(SkyBottomNow, Rainbow(RealTime * 0.5f + 0.4f) * 0.8f, 0.2f);
	}
	SkyTopNow.A = 1.f;
	SkyBottomNow.A = 1.f;
}

void ATBHUD::DrawZoneAmbient()
{
	// drobinki zależne od strefy: żar w górę, śnieg w dół, zarodniki, neonowy deszcz, spadające gwiazdy
	const int32 Zone = Game->GetZone();
	if (Zone == TBData::ZoneStone || Game->IsInRoom())
	{
		return;
	}
	const TBData::FZoneDef& Def = TBData::Zones[Zone];
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float Px = bLowRes ? 1.f : FMath::Max(2.f, 4.f * Scale);
	const int32 Count = Zone == TBData::ZoneIce ? 70 : 46;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float A = Hash01(Index);
		const float B = Hash01(Index + 500);
		const float Speed = 0.05f + 0.12f * B;
		float U = A - CameraAngle * (0.25f + 0.35f * B);
		float V = Time * Speed + A * 7.f;
		float SizeX = Px;
		float SizeY = Px;
		float Alpha = 0.75f;
		switch (Zone)
		{
		case TBData::ZoneLava:
			V = -V + CameraHeight * Scale / H * 0.5f;
			U += 0.02f * FMath::Sin(Time * 2.f + Index);
			Alpha = 0.5f + 0.5f * FMath::Sin(Time * 9.f + Index);
			break;
		case TBData::ZoneIce:
			V += CameraHeight * Scale / H * 0.5f;
			U += 0.03f * FMath::Sin(Time * 0.9f + Index);
			SizeX = SizeY = Px * (B > 0.7f ? 2.f : 1.f);
			break;
		case TBData::ZoneShroom:
			V = -V * 0.4f + CameraHeight * Scale / H * 0.5f;
			U += 0.05f * FMath::Sin(Time * 0.6f + Index * 1.7f);
			SizeX = SizeY = Px * (1.f + FMath::FloorToFloat(B * 2.f));
			break;
		case TBData::ZoneNeon:
			V = V * 5.f + CameraHeight * Scale / H * 0.5f;
			SizeY = Px * 7.f;
			Alpha = 0.4f;
			break;
		default:
			V = V * 2.f + CameraHeight * Scale / H * 0.5f;
			U += V * 0.2f;
			SizeX = Px * (B > 0.8f ? 4.f : 1.f);
			break;
		}
		const float X = FMath::FloorToFloat(FMath::Frac(FMath::Frac(U) + 1.f) * W / Px) * Px;
		const float Y = FMath::FloorToFloat(FMath::Frac(FMath::Frac(V) + 1.f) * H / Px) * Px;
		const FLinearColor Color = Zone == TBData::ZoneNeon && B > 0.5f ? FunRgb(255, 70, 200, Alpha) : FunRgb(Def.Glow[0], Def.Glow[1], Def.Glow[2], FMath::Clamp(Alpha, 0.f, 1.f));
		DrawRectColor(X, Y, SizeX, SizeY, Color, Color);
	}
}

// ------------------------------------------------------------------ świat: syreny, klatki, towarzysze, opiekunka

void ATBHUD::DrawFunWorld()
{
	const float WalkR = Game->GetWalkRadius();
	auto Place = [this, WalkR](float Angle, int32 Floor, FVector2D& OutFeet, float& OutFacing)
	{
		const float Top = Floor * Game->FloorSpacing;
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Angle);
		OutFacing = FMath::Cos(Phi);
		OutFeet = Project(WalkR + 6.f, Phi, Top);
		return OutFacing > 0.12f && FMath::Abs(Top - CameraHeight) < ATBTowerGame::ViewHalfHeight + 300.f && !Game->IsInRoom();
	};
	FVector2D Feet;
	float Facing = 0.f;
	for (const FTBSiren& Siren : Game->GetSirens())
	{
		if (Siren.bDone || !Place(Siren.Angle, Siren.Floor, Feet, Facing))
		{
			continue;
		}
		const bool bAlt = FMath::Fmod(Time, 1.f) < 0.5f;
		DrawSprite(Art(TEXT("fx_glow")), Feet - FVector2D(0.f, 90.f * Scale), FVector2D(380.f, 340.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FunRgb(255, 90, 190, 0.35f * Facing), SE_BLEND_Additive);
		DrawSprite(Art(bAlt ? TEXT("siren_0") : TEXT("siren_1")), Feet, FVector2D(210.f, 210.f) * Scale, FVector2D(0.5f, 62.f / 64.f), false, 0.f, FunGray(0.6f + 0.4f * Facing));
		for (int32 Note = 0; Note < 4; ++Note)
		{
			const float Rise = FMath::Frac(Time * 0.45f + Note * 0.25f);
			DrawSprite(Art(TEXT("fx_note")), Feet + FVector2D(FMath::Sin(Time * 2.f + Note * 2.f) * 90.f, -170.f - Rise * 170.f) * Scale, FVector2D(40.f, 40.f) * Scale, FVector2D(0.5f, 0.5f), false,
				FMath::Sin(Time * 3.f + Note) * 15.f, Rainbow(Rise + Note * 0.25f, (1.f - Rise) * Facing));
		}
		DrawTextShadowed(TEXT("Syrena"), Feet.X, Feet.Y - 250.f * Scale, 0.9f, FunRgb(255, 150, 210, Facing), true);
	}
	for (const FTBFoundCompanion& Found : Game->GetFoundCompanions())
	{
		if (!Place(Found.Angle, Found.Floor, Feet, Facing))
		{
			continue;
		}
		if (!Found.bTaken)
		{
			const FString Frame = FString::Printf(TEXT("comp_%d_%d"), static_cast<int32>(Found.Type), FMath::Fmod(Time, 0.6f) < 0.3f ? 0 : 1);
			DrawSprite(Art(TEXT("fx_glow")), Feet - FVector2D(0.f, 80.f * Scale), FVector2D(260.f, 260.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FunRgb(255, 230, 130, 0.35f * Facing), SE_BLEND_Additive);
			DrawSprite(Art(*Frame), Feet - FVector2D(0.f, 20.f * Scale), FVector2D(128.f, 128.f) * Scale, FVector2D(0.5f, 1.f), false, 0.f, FunGray(0.6f + 0.4f * Facing));
			DrawTextShadowed(Game->GetNearbyNpc() == 12 ? FString::Printf(TEXT("[E] Uwolnij: %s"), TBData::Companions[Found.Type].Name) : FString(TEXT("Ktoś tu siedzi!")), Feet.X,
				Feet.Y - 215.f * Scale + FMath::Sin(RealTime * 5.f) * 4.f * Scale, 0.9f, FunRgb(255, 245, 190, Facing), true);
		}
		DrawSprite(Art(Found.bTaken ? TEXT("cage_1") : TEXT("cage_0")), Feet, FVector2D(160.f, 160.f) * Scale, FVector2D(0.5f, 1.f), false, 0.f, FunGray(0.6f + 0.4f * Facing));
	}
	// opiekunka schroniska i uratowane zwierzaki przy niej
	for (const TPair<int32, FTBCheckpoint>& Pair : Game->GetCheckpoints())
	{
		const FTBCheckpoint& Checkpoint = Pair.Value;
		if ((Checkpoint.bBoss && !Checkpoint.bBossDefeated) || (Checkpoint.GoneMask & (1u << 8)) || !Place(Checkpoint.KeeperAngle, Checkpoint.Floor, Feet, Facing))
		{
			continue;
		}
		const TArray<uint8>& Pets = Game->GetRescuedPets();
		for (int32 Index = 0; Index < FMath::Min(4, Pets.Num()); ++Index)
		{
			// biegają wokół opiekunki, co chwilę podskakując z radości
			const float Beat = FMath::Frac(Time * 0.22f + Index * 0.27f);
			const bool bJump = Beat > 0.72f;
			const float Hop = bJump ? FMath::Abs(FMath::Sin((Beat - 0.72f) / 0.28f * PI * 2.f)) * 30.f : 0.f;
			const FString Frame = FString::Printf(TEXT("%s_%d"), TBData::PetArt[Pets[Pets.Num() - 1 - Index] % TBData::PetCount], bJump ? 1 : (FMath::Fmod(Time * 7.f + Index, 2.f) < 1.f ? 2 : 3));
			const float Stroll = FMath::Sin(Time * 0.7f + Index * 1.9f) * 34.f;
			DrawSprite(Art(*Frame), Feet + FVector2D((Index - 1.5f) * 150.f + Stroll, 8.f - Hop) * Scale, FVector2D(192.f, 144.f) * Scale, FVector2D(0.5f, 1.f), FMath::Cos(Time * 0.7f + Index * 1.9f) < 0.f, 0.f, FunGray(0.6f + 0.4f * Facing));
		}
		DrawSprite(Art(FMath::Fmod(Time, 1.3f) < 0.65f ? TEXT("npc_keeper_0") : TEXT("npc_keeper_1")), Feet, FVector2D(230.f, 230.f) * Scale, FVector2D(0.5f, 62.f / 64.f), false, 0.f, FunGray(0.55f + 0.45f * Facing));
		DrawTextShadowed(TEXT("Opiekunka schroniska"), Feet.X, Feet.Y - 250.f * Scale, 0.95f, FunRgb(150, 240, 180, Facing), true);
		if (Game->GetNearbyNpc() == 11 && !Game->IsMenuOpen())
		{
			DrawTextShadowed(TEXT("[E] Towarzysze"), Feet.X, Feet.Y - 290.f * Scale + FMath::Sin(RealTime * 5.f) * 4.f * Scale, 1.2f, FunGray(1.f), true);
		}
		if (Game->IsResting() && Game->GetGlory() > -30 && Game->HasNewTalk(8))
		{
			DrawTalkMark(Feet);
		}
	}
}

void ATBHUD::DrawTalkMark(const FVector2D& Feet)
{
	// postać ma coś do powiedzenia
	const float Bob = FMath::Abs(FMath::Sin(RealTime * 4.f)) * 12.f * Scale;
	DrawPixelText3D(TEXT("!"), Feet.X + 86.f * Scale, Feet.Y - 215.f * Scale - Bob, 1.9f * Scale * TextMul, FunRgb(255, 245, 140), FunRgb(255, 170, 40), FunRgb(150, 60, 20), 4);
}

void ATBHUD::DrawCompanions()
{
	if (Mode->IsGameOver())
	{
		return;
	}
	for (int32 Slot = 0; Slot < 2; ++Slot)
	{
		const int32 Type = Game->GetActiveCompanion(Slot);
		if (Type < 0)
		{
			continue;
		}
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Game->GetCompanionAngle(Slot));
		if (FMath::Cos(Phi) < 0.1f)
		{
			continue;
		}
		const TBData::FCompanionDef& Def = TBData::Companions[Type];
		const FVector2D Pos = Project(Game->GetWalkRadius() + 12.f, Phi, Game->GetCompanionHeight(Slot));
		const float Pulse = Game->GetCompanionPulse(Slot);
		DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(150.f, 150.f) * (1.f + Pulse * 2.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FunRgb(Def.R, Def.G, Def.B, 0.35f + Pulse), SE_BLEND_Additive);
		const FString Frame = FString::Printf(TEXT("comp_%d_%d"), Type, FMath::Fmod(Time + Slot * 0.1f, 0.36f) < 0.18f ? 0 : 1);
		DrawSprite(Art(*Frame), Pos, FVector2D(128.f, 128.f) * (1.f + Pulse * 0.6f) * Scale, FVector2D(0.5f, 0.5f), !Game->IsFacingRight());
	}
}

// ------------------------------------------------------------------ banery: strefa, zdarzenie, seria, gol

void ATBHUD::DrawFunBanners()
{
	const float W = Canvas->ClipX;
	if (Mode->IsGameOver() || Game->IsMenuOpen())
	{
		return;
	}
	const int32 Zone = Game->GetZone();
	if (Zone != ShownZone)
	{
		ShownZone = Zone;
		ZoneBannerTime = Time;
		if (Time > 1.f)
		{
			PlayUiSound(TEXT("checkpoint"));
		}
	}
	const float ZoneAge = Game->IsStory() ? 100.f : Time - ZoneBannerTime;   // w fabule zamiast tego jest baner poziomu
	const TBData::FZoneDef& ZoneDef = TBData::Zones[Zone];
	if (ZoneAge < 4.f && Zone != TBData::ZoneStone)
	{
		const float Alpha = FMath::Clamp(FMath::Min(ZoneAge * 4.f, (4.f - ZoneAge) * 2.f), 0.f, 1.f);
		const float ZoneY = (Game->GetEventAge() < 2.6f ? 560.f : 400.f) * Scale;   // nie nakłada się na napis zdarzenia
		const float Slide = FMath::Pow(FMath::Clamp(1.f - ZoneAge * 3.f, 0.f, 1.f), 2.f) * W * 0.6f;
		DrawPixelText3D(ZoneDef.Name, W * 0.5f - Slide, ZoneY, 4.2f * Scale, FunRgb(255, 255, 240, Alpha), FunRgb(ZoneDef.Glow[0], ZoneDef.Glow[1], ZoneDef.Glow[2], Alpha),
			FunRgb(60, 30, 80, Alpha), 8);
		DrawTextShadowed(ZoneDef.Hint, W * 0.5f + Slide, ZoneY + 180.f * Scale, 1.1f, FunGray(1.f, Alpha), true);
	}

	// nowe zdarzenie: tęczowy napis wpada i wibruje
	const float EventAge = Game->GetEventAge();
	if (Game->GetLastEvent() >= 0 && EventAge < 2.6f)
	{
		const TBData::FEventDef& Def = TBData::Events[Game->GetLastEvent()];
		const float Alpha = FMath::Clamp((2.6f - EventAge) * 2.f, 0.f, 1.f);
		const float Pop = 1.f + 1.4f * FMath::Pow(FMath::Clamp(1.f - EventAge * 4.f, 0.f, 1.f), 2.f);
		const FVector2D Jitter(FMath::Sin(RealTime * 61.f) * 4.f * Scale, FMath::Cos(RealTime * 47.f) * 3.f * Scale);
		DrawPixelText3D(Def.Name, W * 0.5f + static_cast<float>(Jitter.X), 300.f * Scale + static_cast<float>(Jitter.Y), 4.4f * Pop * Scale, FunRgb(255, 255, 240, Alpha), Rainbow(RealTime * 1.5f, Alpha),
			FunRgb(Def.R / 3, Def.G / 3, Def.B / 3, Alpha), 8);
		DrawTextShadowed(Def.Hint, W * 0.5f, 470.f * Scale, 1.2f, FunRgb(255, 245, 200, Alpha), true);
	}

	// seria zabójstw
	const int32 Streak = Game->GetKillStreak();
	const float StreakAge = Game->GetStreakAge();
	if (Streak >= 2 && StreakAge < 1.4f)
	{
		static const TCHAR* Names[] = { TEXT("PODWÓJNIE!"), TEXT("POTRÓJNIE!"), TEXT("MASAKRA!"), TEXT("RZEŹ!"), TEXT("SZALEŃSTWO!"), TEXT("OBŁĘD!") };
		const float Pop = 1.f + 0.7f * FMath::Clamp(1.f - StreakAge * 6.f, 0.f, 1.f);
		const float Alpha = FMath::Clamp((1.4f - StreakAge) * 2.f, 0.f, 1.f);
		const FLinearColor Hot = FMath::Lerp(FunRgb(255, 210, 80), FunRgb(255, 50, 60), FMath::Clamp((Streak - 2) / 5.f, 0.f, 1.f));
		DrawPixelText3D(Names[FMath::Min(Streak - 2, 5)], W * 0.79f, 420.f * Scale, FMath::Min(2.6f, 1.9f + 0.12f * Streak) * Pop * Scale, FunRgb(255, 255, 230, Alpha), FLinearColor(Hot.R, Hot.G, Hot.B, Alpha),
			FunRgb(90, 20, 40, Alpha), 6);
		DrawTextShadowed(FString::Printf(TEXT("seria x%d   +%d XP"), Streak, Streak * 4), W * 0.79f, 540.f * Scale, 1.f, FunRgb(255, 235, 170, Alpha), true);
	}

	// gol
	const float GoalAge = Time - Game->GetGoalTime();
	if (GoalAge < 1.8f)
	{
		const float Alpha = FMath::Clamp((1.8f - GoalAge) * 2.f, 0.f, 1.f);
		const float Pop = 1.f + 0.12f * FMath::Sin(RealTime * 22.f);
		DrawPixelText3D(TEXT("GOOOL!"), W * 0.5f, 300.f * Scale, 6.f * Pop * Scale, FunRgb(255, 255, 255, Alpha), Rainbow(RealTime * 2.f, Alpha), FunRgb(30, 80, 40, Alpha), 10);
		DrawTextShadowed(FString::Printf(TEXT("TY %d : 0 KRÓL STRZELCÓW   -   leży, bij go!"), Game->GetGoals()), W * 0.5f, 510.f * Scale, 1.2f, FunRgb(210, 255, 210, Alpha), true);
	}
}

void ATBHUD::DrawBuffColumn()
{
	// prawy górny róg: trwające zdarzenia i energetyki z paskiem czasu
	if (Mode->IsGameOver())
	{
		return;
	}
	const float RowH = FMath::Max(44.f * Scale, TextHeight(0.65f) + 24.f * Scale);
	const float RowW = (160.f + 80.f * TextMul) * Scale;
	const float X = Canvas->ClipX - RowW - 24.f * Scale;
	float Y = 24.f * Scale;
	auto Row = [&](const TCHAR* Icon, const FString& Name, float Left, float Full, const FLinearColor& Color)
	{
		const float Blink = Left < 3.f ? 0.6f + 0.4f * FMath::Sin(RealTime * 14.f) : 1.f;
		DrawRectColor(X, Y, RowW, RowH - 8.f * Scale, FLinearColor(0.02f, 0.01f, 0.05f, 0.7f), FLinearColor(0.02f, 0.01f, 0.05f, 0.5f));
		DrawRectColor(X, Y, 6.f * Scale, RowH - 8.f * Scale, Color, Color);
		DrawSprite(Art(Icon), FVector2D(X + 28.f * Scale, Y + RowH * 0.43f), FVector2D(34.f, 34.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FunGray(1.f, Blink));
		DrawTextShadowed(Name, X + 52.f * Scale, Y + 3.f * Scale, 0.65f, FLinearColor(Color.R, Color.G, Color.B, Blink), false);
		DrawPixelBar(X + 54.f * Scale, Y + RowH - 21.f * Scale, RowW - 66.f * Scale, 6.f * Scale, FMath::Clamp(Left / FMath::Max(0.1f, Full), 0.f, 1.f), 0.f, Color, Color * 0.6f);
		Y += RowH;
	};
	static const TCHAR* EventIcons[TBData::EventCount] = { TEXT("icon_grenade"), TEXT("icon_boots"), TEXT("fx_coin"), TEXT("fx_note"), TEXT("icon_chicken"), TEXT("icon_armor"), TEXT("enemy_bat_0") };
	for (int32 Event = 0; Event < TBData::EventCount; ++Event)
	{
		if (Game->GetEventTime(Event) > 0.f)
		{
			const TBData::FEventDef& Def = TBData::Events[Event];
			Row(EventIcons[Event], Def.Name, Game->GetEventTime(Event), Def.Duration, FunRgb(Def.R, Def.G, Def.B));
		}
	}
	for (int32 Type = 0; Type < TBData::EnergyTypes; ++Type)
	{
		if (Game->GetEnergyTime(Type) > 0.f)
		{
			const TBData::FEnergyDef& Def = TBData::Energies[Type];
			Row(Def.Icon, Def.Name, Game->GetEnergyTime(Type), Def.Duration, FunRgb(Def.R, Def.G, Def.B));
		}
	}
	if (Game->GetFuryTime() > 0.f)
	{
		Row(TEXT("icon_warcry"), TEXT("FURIA"), Game->GetFuryTime(), 20.f, FunRgb(255, 110, 60));
	}
	if (Game->GetBeastTime() > 0.f)
	{
		Row(TEXT("icon_power_3"), TEXT("BESTIA"), Game->GetBeastTime(), 12.f, FunRgb(235, 60, 90));
	}
	if (Game->IsOverdosed())
	{
		DrawTextShadowed(TEXT("SERCE WALI! -2,5 HP/s"), X + RowW * 0.5f, Y + 4.f * Scale, 0.9f, FunRgb(255, 80, 80, 0.6f + 0.4f * FMath::Sin(RealTime * 12.f)), true);
	}
}

void ATBHUD::DrawEnergySlot(float X, float Y, float Slot)
{
	const int32 Type = Game->GetSelectedEnergy();
	const TBData::FEnergyDef& Def = TBData::Energies[Type];
	const int32 Cans = Game->GetCans(Type);
	int32 Others = 0;
	for (int32 Index = 0; Index < TBData::EnergyTypes; ++Index)
	{
		Others += Index != Type ? Game->GetCans(Index) : 0;
	}
	DrawRectColor(X, Y, Slot, Slot, FLinearColor(0.03f, 0.02f, 0.08f, 0.8f), FLinearColor(0.03f, 0.08f, 0.1f, 0.85f));
	DrawFrame(X, Y, Slot, Slot, 2.f * Scale, Cans > 0 ? FunRgb(Def.R, Def.G, Def.B) : FunRgb(80, 70, 100));
	DrawSprite(Art(Def.Icon), FVector2D(X + Slot * 0.5f, Y + Slot * 0.5f), FVector2D(Slot, Slot) * 0.8f, FVector2D(0.5f, 0.5f), false, 0.f, FunGray(Cans > 0 ? 1.f : 0.35f));
	DrawTextShadowed(TEXT("X"), X + 5.f * Scale, Y + 1.f * Scale, 0.6f, FunGray(1.f), false);
	DrawTextShadowed(FString::Printf(TEXT("x%d"), Cans), X + Slot - 13.f * Scale, Y + Slot - TextHeight(0.6f), 0.6f, FunGray(1.f), true);
	if (Others > 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("Z +%d"), Others), X + Slot * 0.5f, Y - TextHeight(0.55f) - 2.f * Scale, 0.55f, FunRgb(190, 230, 255), true);
	}
	if (IsMouseOver(X, Y, Slot, Slot))
	{
		Tooltip.bShow = true;
		Tooltip.Title = FString::Printf(TEXT("Energetyk: %s"), Def.Name);
		Tooltip.TitleColor = FunRgb(Def.R, Def.G, Def.B);
		Tooltip.Add(Def.Description, FunGray(1.f));
		Tooltip.Add(TEXT("X - wypij, Z - zmień puszkę. Trzy różne naraz to przedawkowanie: tracisz zdrowie!"), FunRgb(255, 200, 150));
	}
}

// ------------------------------------------------------------------ QTE

void ATBHUD::DrawQte()
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const int32 State = Game->GetQteState();
	const float Flash = Game->GetQteFlash();
	if (Game->GetQteKind() != TBData::QteSong)
	{
		DrawQteKind();
		return;
	}
	DrawRectColor(0.f, 0.f, W, H, FunRgb(70, 10, 80, 0.72f), FunRgb(10, 40, 70, 0.85f));
	// falujące morze z tyłu
	const float Px = 8.f * Scale;
	for (int32 Row = 0; Row < 6; ++Row)
	{
		const float BaseY = H * (0.72f + Row * 0.05f);
		for (float X = 0.f; X < W; X += Px * 4.f)
		{
			const float Wave = FMath::FloorToFloat(FMath::Sin(X * 0.006f / Scale + RealTime * (1.f + Row * 0.2f) + Row) * 3.f) * Px * 0.5f;
			DrawRectColor(X, BaseY + Wave, Px * 4.f, H * 0.06f, FunRgb(30, 100 + Row * 12, 170, 0.35f), FunRgb(20, 60, 130, 0.35f));
		}
	}
	// pasy jak w filmie
	const float Letterbox = 86.f * Scale;
	DrawRectColor(0.f, 0.f, W, Letterbox, FunRgb(8, 4, 14), FunRgb(8, 4, 14));
	DrawRectColor(0.f, H - Letterbox, W, Letterbox, FunRgb(8, 4, 14), FunRgb(8, 4, 14));

	const bool bHurt = Flash > 0.f || (State == 2 && Game->IsQteWon());
	const FVector2D SirenPos(W * 0.76f + (bHurt ? FMath::Sin(RealTime * 70.f) * 10.f * Scale : 0.f), H * 0.86f);
	DrawSprite(Art(TEXT("fx_glow")), SirenPos - FVector2D(0.f, 280.f * Scale), FVector2D(900.f, 800.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Rainbow(RealTime * 0.2f, 0.4f), SE_BLEND_Additive);
	DrawSprite(Art(FMath::Fmod(RealTime, 0.7f) < 0.35f && !bHurt ? TEXT("siren_1") : TEXT("siren_0")), SirenPos, FVector2D(640.f, 640.f) * Scale, FVector2D(0.5f, 62.f / 64.f), false,
		State == 2 && Game->IsQteWon() ? 25.f : FMath::Sin(RealTime * 2.f) * 3.f, bHurt ? FLinearColor(1.f, 0.6f, 0.6f, 1.f) : FunGray(1.f));
	for (int32 Note = 0; Note < 9; ++Note)
	{
		const float Move = FMath::Frac(RealTime * 0.35f + Note / 9.f);
		DrawSprite(Art(TEXT("fx_note")), FVector2D(FMath::Lerp(W * 0.68f, W * 0.12f, Move), H * (0.42f + 0.12f * FMath::Sin(Move * 9.f + Note))), FVector2D(64.f, 64.f) * Scale, FVector2D(0.5f, 0.5f), false,
			FMath::Sin(RealTime * 4.f + Note) * 20.f, Rainbow(Move + Note * 0.1f, 0.7f * (1.f - Move)));
	}
	DrawKnightLayers(State == 2 && !Game->IsQteWon() ? TEXT("knight_splat") : (Flash < 0.f ? TEXT("knight_hurt") : TEXT("knight_brace")), FVector2D(W * 0.2f, H * 0.86f), FVector2D(480.f, 480.f) * Scale, false, 0.f, FunGray(1.f));

	if (State == 0)
	{
		DrawPixelText3D(TEXT("SYRENA!"), W * 0.5f, 150.f * Scale, 5.f * Scale, FunRgb(255, 230, 250), FunRgb(255, 80, 190), FunRgb(90, 20, 90), 9);
		DrawTextShadowed(TEXT("Oprzyj się jej śpiewowi! Wciskaj klawisze W A S D, które się pojawią."), W * 0.5f, 350.f * Scale, 0.95f, FunGray(1.f), true);
		return;
	}
	if (State == 2)
	{
		const bool bWon = Game->IsQteWon();
		DrawPixelText3D(bWon ? (Game->GetQteMisses() == 0 ? TEXT("BEZBŁĘDNIE!") : TEXT("UCISZONA!")) : TEXT("ZAHIPNOTYZOWANY"), W * 0.5f, 180.f * Scale, 4.6f * Scale, FunRgb(255, 255, 230),
			bWon ? FunRgb(110, 230, 120) : FunRgb(255, 70, 90), bWon ? FunRgb(20, 80, 50) : FunRgb(90, 10, 40), 9);
		return;
	}
	// rząd klawiszy: bieżący wielki na środku, następne w kolejce
	static const TCHAR* Letters[4] = { TEXT("W"), TEXT("A"), TEXT("S"), TEXT("D") };
	const TArray<uint8>& Keys = Game->GetQteKeys();
	const int32 Current = Game->GetQteIndex();
	float KeyX = W * 0.5f;
	for (int32 Index = Current; Index < FMath::Min(Keys.Num(), Current + 5); ++Index)
	{
		const bool bNow = Index == Current;
		const float Size = (bNow ? 210.f : 110.f) * Scale;
		const float KX = KeyX - (bNow ? Size * 0.5f : 0.f);
		const float KY = H * 0.36f - Size * 0.5f;
		const float B = Size * 0.05f;
		const FLinearColor Face = bNow ? FMath::Lerp(FunRgb(255, 80, 80), FunRgb(255, 230, 110), Game->GetQteRatio()) : FunRgb(120, 100, 160);
		DrawRectColor(KX - B, KY - B, Size + 2.f * B, Size + 4.f * B, FunRgb(8, 4, 14), FunRgb(8, 4, 14));
		DrawRectColor(KX, KY, Size, Size + 2.f * B, Face * 0.55f, Face * 0.55f);
		DrawRectColor(KX, KY, Size, Size, Face, Face * 0.85f);
		DrawRectColor(KX, KY, Size, B, FMath::Lerp(Face, FLinearColor::White, 0.5f), FMath::Lerp(Face, FLinearColor::White, 0.5f));
		const float LetterScale = bNow ? 4.4f * Scale : 2.2f * Scale;
		float LW = 0.f;
		float LH = 0.f;
		MeasureText(Letters[Keys[Index]], LW, LH, LetterScale);
		DrawPixelText(Letters[Keys[Index]], KX + (Size - LW) * 0.5f, KY + (Size - 36.f * LetterScale) * 0.5f, LetterScale, FunGray(1.f), true);
		KeyX = bNow ? KeyX + Size * 0.5f + 34.f * Scale : KeyX + Size + 22.f * Scale;
		if (bNow)
		{
			DrawPixelBar(KX, KY + Size + 40.f * Scale, Size, 22.f * Scale, Game->GetQteRatio(), 0.f, Face, Face * 0.6f);
		}
	}
	if (Flash != 0.f)
	{
		const float Alpha = FMath::Clamp(FMath::Abs(Flash) / 0.3f, 0.f, 1.f);
		DrawPixelText3D(Flash > 0.f ? TEXT("TAK!") : TEXT("PUDŁO!"), W * 0.5f, 130.f * Scale, 3.f * Scale, FunGray(1.f, Alpha), Flash > 0.f ? FunRgb(100, 240, 120, Alpha) : FunRgb(255, 70, 80, Alpha), FunRgb(40, 20, 60, Alpha), 6);
	}
	DrawTextShadowed(FString::Printf(TEXT("%d / %d      pomyłki: %d / 3"), Current, Keys.Num(), Game->GetQteMisses()), W * 0.5f, H - Letterbox + 20.f * Scale, 1.1f, FunRgb(255, 220, 240), true);
}

// ------------------------------------------------------------------ rozmowa

void ATBHUD::DrawRelationBar(float X, float Y, float W, int32 Value)
{
	const float H = 20.f * Scale;
	DrawPixelBar(X, Y, W, H, 0.f, 0.f, FunGray(1.f), FunGray(1.f));
	const float Mid = X + W * 0.5f;
	const float Part = W * 0.5f * FMath::Clamp(FMath::Abs(Value) / 100.f, 0.f, 1.f);
	const FLinearColor Color = Value >= 0 ? FunRgb(110, 220, 120) : FunRgb(240, 80, 80);
	DrawRectColor(Value >= 0 ? Mid : Mid - Part, Y, Part, H, Color, Color * 0.7f);
	DrawRectColor(Mid - 2.f * Scale, Y - 4.f * Scale, 4.f * Scale, H + 8.f * Scale, FunRgb(255, 240, 180), FunRgb(255, 240, 180));
}

FString ATBHUD::RelationPerk(int32 Npc) const
{
	const int32 Value = Game->GetRelation(Npc);
	switch (Npc)
	{
	case 1: case 5: case 6: case 7: case 8:
	{
		const int32 Percent = FMath::RoundToInt((Game->PriceFactor(Npc) - 1.f) * 100.f);
		return Percent == 0 ? FString(TEXT("Zwykłe ceny")) : FString::Printf(TEXT("Ceny dla ciebie: %s%d%%"), Percent > 0 ? TEXT("+") : TEXT(""), Percent);
	}
	case 2: return FString::Printf(TEXT("Nauki czarodzieja: +%d%% doświadczenia"), FMath::RoundToInt(0.15f * FMath::Max(0, Value)));
	case 3: return FString::Printf(TEXT("Szczęście Lucka: +%d%% złota"), FMath::RoundToInt(0.15f * FMath::Max(0, Value)));
	case 4: return FString::Printf(TEXT("Trening mistrza: +%d%% szans na krytyk"), FMath::RoundToInt(0.08f * FMath::Max(0, Value)));
	default: return FString::Printf(TEXT("Cień wędrowca: +%d%% siły skoku, lepsze nagrody"), FMath::RoundToInt(0.06f * FMath::Max(0, Value)));
	}
}

void ATBHUD::DrawDialogMenu()
{
	const int32 Index = Game->GetCurrentDialog();
	if (Index < 0)
	{
		return;
	}
	const TBData::FDialog& Dialog = TBData::Dialogs[Index];
	const int32 Relation = Game->GetRelation(Dialog.Npc);
	const int32 Reply = Game->GetDialogReply();
	float PX, PY, PW, PH;
	DrawMenuPanel(TBData::RelationNames[Dialog.Npc], PX, PY, PW, PH, 1660.f, 900.f);

	// portret podskakuje, gdy postać mówi
	static const TCHAR* Portraits[TBData::RelationCount] = { TEXT("npc_wanderer"), TEXT("npc_vendor"), TEXT("npc_wizard"), TEXT("npc_gambler"), TEXT(""),
		TEXT("npc_weaponsmith"), TEXT("npc_armorer"), TEXT("npc_spellmerchant"), TEXT("npc_keeper") };
	const FString Base = Dialog.Npc == 4 ? FString(TBData::MasterArt[Game->GetNearbyMasterKind()]) : FString(Portraits[Dialog.Npc]);
	const TCHAR* FullLine = Reply < 0 ? Dialog.Line : Dialog.Choices[Reply].Reply;
	const FString Line(FullLine);
	const int32 Key = Index * 10 + Reply + 1;
	if (Key != TypedDialogKey)
	{
		TypedDialogKey = Key;
		TypedDialogStart = RealTime;
	}
	const int32 Typed = FMath::FloorToInt((RealTime - TypedDialogStart) * 55.f);
	const bool bTalking = Typed < Line.Len();
	const FString Frame = FString::Printf(TEXT("%s_%d"), *Base, bTalking && FMath::Fmod(RealTime, 0.24f) < 0.12f ? 1 : 0);
	const float BoxW = 430.f * Scale;
	const float Left = PX + 50.f * Scale;
	const float TopY = PY + 100.f * Scale;
	const float PortraitH = 470.f * Scale;
	DrawRectColor(Left, TopY, BoxW, PortraitH, FunRgb(70, 56, 120), FunRgb(30, 22, 58));
	DrawFrame(Left, TopY, BoxW, PortraitH, 5.f * Scale, RelationColor(Relation));
	DrawSprite(Art(*Frame), FVector2D(Left + BoxW * 0.5f, TopY + PortraitH - 8.f * Scale - (bTalking ? FMath::Abs(FMath::Sin(RealTime * 14.f)) * 8.f * Scale : 0.f)), FVector2D(430.f, 430.f) * Scale,
		FVector2D(0.5f, 245.f / 256.f));
	float InfoY = TopY + PortraitH + 14.f * Scale;
	DrawTextShadowed(RelationWord(Relation), Left + BoxW * 0.5f, InfoY, 1.1f, RelationColor(Relation), true);
	InfoY += TextHeight(1.1f) + 6.f * Scale;
	DrawRelationBar(Left, InfoY, BoxW, Relation);
	InfoY += 34.f * Scale;
	DrawWrapped(RelationPerk(Dialog.Npc), Left + BoxW * 0.5f, InfoY, BoxW, 0.75f, FunRgb(220, 215, 240));

	// dymek z tekstem, który pisze się literka po literce
	const float RX = Left + BoxW + 44.f * Scale;
	const float RW = PX + PW - 50.f * Scale - RX;
	const float BubbleH = 90.f * Scale + TextHeight(1.15f) * 3.f;
	DrawRectColor(RX - 5.f * Scale, TopY - 5.f * Scale, RW + 10.f * Scale, BubbleH + 10.f * Scale, FunRgb(10, 4, 16), FunRgb(10, 4, 16));
	DrawRectColor(RX, TopY, RW, BubbleH, FunRgb(58, 44, 98), FunRgb(30, 20, 56));
	DrawFrame(RX, TopY, RW, BubbleH, 4.f * Scale, FunRgb(255, 215, 120));
	for (int32 Step = 0; Step < 4; ++Step)   // dziubek dymka
	{
		DrawRectColor(RX - (Step + 1) * 8.f * Scale, TopY + (70.f + Step * 8.f) * Scale, 9.f * Scale, (44.f - Step * 10.f) * Scale, FunRgb(255, 215, 120), FunRgb(255, 215, 120));
	}
	DrawWrapped(bTalking ? Line.Left(FMath::Max(1, Typed)) : Line, RX + RW * 0.5f, TopY + 36.f * Scale, RW - 60.f * Scale, 1.15f, FunRgb(255, 250, 235));

	float Y = TopY + BubbleH + 34.f * Scale;
	const float BH = (54.f + 14.f * TextMul) * Scale;
	if (Reply < 0)
	{
		for (int32 Choice = 0; Choice < 3; ++Choice)
		{
			MenuButton(FString::Printf(TEXT("%d.  %s"), Choice + 1, Dialog.Choices[Choice].Text), RX, Y, RW, BH, ETBUiAction::DialogChoice, Choice, FunRgb(86, 70, 150), Game->CanChoose(Choice));
			Y += BH + 14.f * Scale;
		}
		DrawTextShadowed(TEXT("Postacie zapamiętują, co im mówisz. I plotkują między sobą."), RX + RW * 0.5f, Y + 4.f * Scale, 0.65f, FunRgb(190, 180, 225), true);
		return;
	}
	const TBData::FDialogChoice& Pick = Dialog.Choices[Reply];
	const int32 Delta = Game->GetDialogDelta();
	if (Delta != 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("%s: %s%d"), TBData::RelationNames[Dialog.Npc], Delta > 0 ? TEXT("+") : TEXT(""), Delta), RX + RW * 0.5f, Y, 1.05f, Delta > 0 ? FunRgb(130, 240, 140) : FunRgb(255, 120, 110), true);
		Y += TextHeight(1.05f) + 4.f * Scale;
	}
	if (Pick.OtherNpc >= 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("%s już o tym wie: %s%d"), TBData::RelationNames[Pick.OtherNpc], Pick.OtherRelation > 0 ? TEXT("+") : TEXT(""), Pick.OtherRelation), RX + RW * 0.5f, Y, 0.9f,
			Pick.OtherRelation > 0 ? FunRgb(170, 230, 180) : FunRgb(255, 170, 150), true);
		Y += TextHeight(0.9f) + 4.f * Scale;
	}
	FString Gift;
	switch (Pick.Effect)
	{
	case TBData::FxGold: Gift = FString::Printf(TEXT("%s%d złota"), Pick.Amount > 0 ? TEXT("+") : TEXT(""), Pick.Amount); break;
	case TBData::FxHeal: Gift = TEXT("Odzyskujesz zdrowie"); break;
	case TBData::FxHurt: Gift = FString::Printf(TEXT("-%d HP"), Pick.Amount); break;
	case TBData::FxXp: Gift = TEXT("+ doświadczenie"); break;
	case TBData::FxPotion: Gift = TEXT("+1 mikstura"); break;
	case TBData::FxEnergy: Gift = FString::Printf(TEXT("+1 energetyk: %s"), TBData::Energies[Pick.Amount].Name); break;
	case TBData::FxSkillPoint: Gift = TEXT("+1 punkt umiejętności"); break;
	case TBData::FxItem: Gift = TEXT("Nowy przedmiot w plecaku!"); break;
	case TBData::FxSympathy: Gift = TEXT("+1 punkt sympatii"); break;
	default: break;
	}
	if (!Gift.IsEmpty())
	{
		DrawTextShadowed(Gift, RX + RW * 0.5f, Y, 1.05f, FunRgb(255, 220, 110), true);
		Y += TextHeight(1.05f) + 8.f * Scale;
	}
	MenuButton(TEXT("DALEJ"), RX + RW * 0.25f, Y + 10.f * Scale, RW * 0.5f, BH, ETBUiAction::DialogNext, 0, FunRgb(70, 160, 80));
}

// ------------------------------------------------------------------ schronisko i lada z energetykami

void ATBHUD::DrawShelterMenu()
{
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("SCHRONISKO"), PX, PY, PW, PH, 1660.f, 960.f);
	DrawGoldLine(PX, PY);
	const int32 Slots = Game->GetCompanionSlots();
	DrawTextShadowed(Slots > 1 ? TEXT("Możesz zabrać dwóch towarzyszy naraz.") : TEXT("Możesz zabrać jednego towarzysza. Drugie miejsce: 2 punkty sympatii (ratuj zwierzaki)."),
		PX + PW * 0.5f, PY + 90.f * Scale, 0.8f, FunRgb(200, 240, 210), true);
	const float Gap = 20.f * Scale;
	const float CardW = (PW - 4.f * Gap) / 3.f;
	const float CardH = (PH - 230.f * Scale) * 0.5f;
	for (int32 Type = 0; Type < TBData::CompanionTypes; ++Type)
	{
		const TBData::FCompanionDef& Def = TBData::Companions[Type];
		const float CX = PX + Gap + (Type % 3) * (CardW + Gap);
		const float CY = PY + 136.f * Scale + (Type / 3) * (CardH + Gap);
		const int32 Rank = Game->GetCompanionLevel(Type);
		const bool bActive = Game->IsCompanionActive(Type);
		const FLinearColor Color = FunRgb(Def.R, Def.G, Def.B);
		DrawRectColor(CX, CY, CardW, CardH, IsMouseOver(CX, CY, CardW, CardH) ? FunRgb(80, 64, 130) : FunRgb(56, 44, 96), FunRgb(34, 26, 62));
		DrawFrame(CX, CY, CardW, CardH, (bActive ? 6.f : 3.f) * Scale, bActive ? Color : FunRgb(110, 96, 160));
		const FString Frame = FString::Printf(TEXT("comp_%d_%d"), Type, FMath::Fmod(RealTime + Type * 0.13f, 0.4f) < 0.2f ? 0 : 1);
		const float Bob = FMath::Sin(RealTime * 3.f + Type) * 6.f * Scale;
		DrawSprite(Art(TEXT("fx_glow")), FVector2D(CX + 84.f * Scale, CY + 80.f * Scale), FVector2D(170.f, 170.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(Color.R, Color.G, Color.B, 0.4f), SE_BLEND_Additive);
		DrawSprite(Art(*Frame), FVector2D(CX + 84.f * Scale, CY + 80.f * Scale + Bob), FVector2D(128.f, 128.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Rank > 0 ? FunGray(1.f) : FunGray(0.35f));
		const float TextX = CX + 84.f * Scale + (CardW - 84.f * Scale) * 0.5f + 30.f * Scale;
		const float TextW = CardW - 170.f * Scale;
		float TY = CY + 18.f * Scale;
		TY += DrawWrapped(Def.Name, TextX, TY, TextW, 0.95f, Color);
		DrawTextShadowed(Rank > 0 ? FString::Printf(TEXT("poziom %d/%d"), Rank, TBData::CompanionMaxLevel) : FString(TEXT("jeszcze nie twój")), TextX, TY, 0.75f, FunRgb(200, 190, 230), true);
		const float TextTop = FMath::Max(TY + TextHeight(0.75f), CY + 146.f * Scale) + 4.f * Scale;
		DrawWrapped(Def.Description, CX + CardW * 0.5f, TextTop, CardW - 30.f * Scale, 0.75f, FunRgb(225, 220, 245));
		const float BH = (36.f + 12.f * TextMul) * Scale;
		const float BY = CY + CardH - BH - 14.f * Scale;
		const bool bMax = Rank >= TBData::CompanionMaxLevel;
		const int32 Price = Game->GetCompanionPrice(Type);
		const float Half = (CardW - 44.f * Scale) * 0.5f;
		const FString BuyLabel = bMax ? FString(TEXT("MAKS.")) : (Rank == 0 ? FString::Printf(TEXT("PRZYGARNIJ  %d zł"), Price) : FString::Printf(TEXT("ULEPSZ  %d zł"), Price));
		MenuButton(BuyLabel, CX + 16.f * Scale, BY, Rank > 0 ? Half : CardW - 32.f * Scale, BH, ETBUiAction::CompanionBuy, Type,
			Game->GetGold() >= Price ? FunRgb(70, 160, 80) : FunRgb(150, 60, 60), !bMax);
		if (Rank > 0)
		{
			MenuButton(bActive ? TEXT("ODEŚLIJ") : TEXT("ZABIERZ"), CX + 28.f * Scale + Half, BY, Half, BH, ETBUiAction::CompanionToggle, Type, bActive ? FunRgb(130, 80, 60) : FunRgb(80, 110, 190));
		}
	}
}

void ATBHUD::DrawEnergyShop(float PX, float PY, float PW, float PH)
{
	const float Gap = 18.f * Scale;
	const float CardW = (PW - 6.f * Gap) / TBData::EnergyTypes;
	const float CardH = PH - 330.f * Scale;
	const float CY = PY + 170.f * Scale;
	for (int32 Type = 0; Type < TBData::EnergyTypes; ++Type)
	{
		const TBData::FEnergyDef& Def = TBData::Energies[Type];
		const float CX = PX + Gap + Type * (CardW + Gap);
		const bool bHover = IsMouseOver(CX, CY, CardW, CardH);
		const FLinearColor Color = FunRgb(Def.R, Def.G, Def.B);
		DrawRectColor(CX, CY, CardW, CardH, bHover ? FunRgb(80, 64, 130) : FunRgb(56, 44, 96), Color * 0.22f);
		DrawFrame(CX, CY, CardW, CardH, 4.f * Scale, bHover ? FunRgb(255, 230, 140) : Color);
		const float Shake = bHover ? FMath::Sin(RealTime * 40.f) * 6.f : 0.f;
		DrawSprite(Art(TEXT("fx_glow")), FVector2D(CX + CardW * 0.5f, CY + 110.f * Scale), FVector2D(230.f, 230.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(Color.R, Color.G, Color.B, 0.45f), SE_BLEND_Additive);
		DrawSprite(Art(Def.Icon), FVector2D(CX + CardW * 0.5f, CY + 110.f * Scale), FVector2D(170.f, 170.f) * Scale, FVector2D(0.5f, 0.5f), false, Shake);
		float TY = CY + 210.f * Scale;
		TY += DrawWrapped(Def.Name, CX + CardW * 0.5f, TY, CardW - 16.f * Scale, 1.f, Color);
		DrawTextShadowed(FString::Printf(TEXT("masz %d/%d   %.0f s"), Game->GetCans(Type), TBData::MaxCansPerType, Def.Duration), CX + CardW * 0.5f, TY, 0.72f, FunRgb(210, 200, 235), true);
		TY += TextHeight(0.72f) + 4.f * Scale;
		DrawWrapped(Def.Description, CX + CardW * 0.5f, TY, CardW - 24.f * Scale, 0.75f, FunGray(1.f));
		const float BH = (36.f + 12.f * TextMul) * Scale;
		const int32 Price = Game->GetEnergyPrice(Type);
		MenuButton(FString::Printf(TEXT("KUP  %d zł"), Price), CX + 14.f * Scale, CY + CardH - BH - 14.f * Scale, CardW - 28.f * Scale, BH, ETBUiAction::EnergyBuy, Type,
			Game->GetGold() >= Price ? FunRgb(70, 160, 80) : FunRgb(150, 60, 60));
	}
	DrawTextShadowed(TEXT("X - wypij, Z - zmień puszkę. Dwa naraz: moc. Trzy naraz: serce wali i tracisz zdrowie!"), PX + PW * 0.5f, CY + CardH + 18.f * Scale, 0.85f, FunRgb(255, 215, 150), true);
}

// ------------------------------------------------------------------ poziom trudności (menu główne) i stary monitor

float ATBHUD::DrawDifficultyPicker(float CenterX, float Y)
{
	const int32 Current = FMath::Clamp(Mode->GetSettings().Difficulty, 0, TBData::DifficultyCount - 1);
	DrawTextShadowed(TEXT("POZIOM TRUDNOŚCI"), CenterX, Y, 0.9f, FunRgb(255, 225, 150), true);
	Y += TextHeight(0.9f) + 8.f * Scale;
	const float BW = 236.f * Scale;
	const float BH = (42.f + 12.f * TextMul) * Scale;
	const float Gap = 12.f * Scale;
	const float X0 = CenterX - (TBData::DifficultyCount * BW + (TBData::DifficultyCount - 1) * Gap) * 0.5f;
	for (int32 Index = 0; Index < TBData::DifficultyCount; ++Index)
	{
		const TBData::FDifficultyDef& Def = TBData::Difficulties[Index];
		const bool bPicked = Index == Current;
		const float X = X0 + Index * (BW + Gap);
		const float Wild = bPicked && Index == 3 ? FMath::Sin(RealTime * 50.f) * 2.f * Scale : 0.f;
		const FLinearColor Color = FunRgb(Def.R, Def.G, Def.B);
		if (MenuButton(Def.Name, X + Wild, Y, BW, BH, ETBUiAction::DifficultyPick, Index, bPicked ? Color : FLinearColor(Color.R * 0.3f, Color.G * 0.3f, Color.B * 0.3f, 1.f)))
		{
			Tooltip.bShow = true;
			Tooltip.Title = Def.Name;
			Tooltip.TitleColor = Color;
			Tooltip.Add(Def.Description, FunGray(1.f));
		}
		if (bPicked)
		{
			DrawFrame(X - 5.f * Scale, Y - 5.f * Scale, BW + 10.f * Scale, BH + 14.f * Scale, 4.f * Scale, FunRgb(255, 240, 170));
		}
	}
	Y += BH + 14.f * Scale;
	DrawTextShadowed(TBData::Difficulties[Current].Description, CenterX, Y, 0.72f, FunRgb(225, 215, 245), true);
	return Y + TextHeight(0.72f);
}

void ATBHUD::DrawCrt()
{
	if (Game->GetEventTime(TBData::EventDisco) > 0.f && !Game->IsMenuOpen())
	{
		// kolorowe reflektory
		for (int32 Beam = 0; Beam < 5; ++Beam)
		{
			const float X = Canvas->ClipX * (0.5f + 0.48f * FMath::Sin(RealTime * (0.7f + Beam * 0.13f) + Beam * 1.4f));
			DrawSprite(Art(TEXT("fx_glow")), FVector2D(X, Canvas->ClipY * 0.55f), FVector2D(420.f, 1500.f) * Scale, FVector2D(0.5f, 0.5f), false, FMath::Sin(RealTime + Beam) * 25.f,
				Rainbow(RealTime * 0.4f + Beam * 0.2f, 0.2f), SE_BLEND_Additive);
		}
	}
	if (!Mode->GetSettings().bCrt)
	{
		return;
	}
	// delikatne linie kineskopu, przyciemnione rogi i wolno sunący pas odświeżania
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	// w trybie retro linia kineskopu przypada dokładnie na każdy rząd pikseli
	const float Line = Mode->GetSettings().bRetroPixels ? FMath::Max(1.f, FMath::RoundToFloat(H / 540.f)) : FMath::Max(2.f, FMath::RoundToFloat(4.f * Scale));
	TArray<FCanvasUVTri> Tris;
	const FLinearColor Dark(0.f, 0.f, 0.02f, 0.13f);
	auto Quad = [&Tris](float X, float Y, float QW, float QH, const FLinearColor& C0, const FLinearColor& C1, const FLinearColor& C2, const FLinearColor& C3)
	{
		AddQuad(Tris, FVector2D(X, Y), FVector2D(X + QW, Y), FVector2D(X + QW, Y + QH), FVector2D(X, Y + QH), FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), C0, C1, C2, C3);
	};
	for (float Y = 0.f; Y < H; Y += Line * 2.f)
	{
		Quad(0.f, Y, W, Line, Dark, Dark, Dark, Dark);
	}
	const FLinearColor Edge(0.f, 0.f, 0.02f, 0.38f);
	const FLinearColor Clear(0.f, 0.f, 0.02f, 0.f);
	const float Side = W * 0.09f;
	Quad(0.f, 0.f, Side, H, Edge, Clear, Clear, Edge);
	Quad(W - Side, 0.f, Side, H, Clear, Edge, Edge, Clear);
	const float BandY = FMath::Frac(RealTime * 0.07f) * (H + 240.f * Scale) - 240.f * Scale;
	const FLinearColor Sheen(1.f, 1.f, 1.f, 0.018f);
	Quad(0.f, BandY, W, 200.f * Scale, Sheen, Sheen, Sheen, Sheen);
	DrawTris(Art(TEXT("white")), Tris);
}
