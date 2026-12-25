// Tower Brawler – v23: grafika nowych umiejętności w świecie, filary, totemy, pieczęć, słabe punkty i garda bossów.
#include "TBHUD.h"

#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace
{
	FLinearColor FoeRgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}
}

void ATBHUD::DrawZones()
{
	const float WalkR = Game->GetWalkRadius();
	FTBArt* Glow = Art(TEXT("fx_glow"));
	for (const FTBZone& Zone : Game->GetZones())
	{
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Zone.Angle);
		if (FMath::Cos(Phi) < 0.05f || FMath::Abs(Zone.Height - CameraHeight) > ATBTowerGame::ViewHalfHeight + 400.f)
		{
			continue;
		}
		const FVector2D Pos = Project(WalkR + 4.f, Phi, Zone.Height);
		const float Fade = FMath::Clamp(FMath::Min(Zone.Time * 3.f, (Zone.MaxTime - Zone.Time) * 5.f), 0.f, 1.f);
		switch (Zone.Spell)
		{
		case TBData::StoneSpikes:
			if (Zone.Time < 0.6f)
			{
				const float Up = FMath::Clamp((0.6f - Zone.Time) / 0.1f, 0.f, 1.f) * FMath::Clamp(Zone.Time / 0.15f, 0.f, 1.f);
				DrawSprite(Art(TEXT("prop_spike")), Pos, FVector2D(110.f, 150.f * Up) * Scale, FVector2D(0.5f, 1.f));
			}
			break;
		case TBData::WarBanner:
			DrawSprite(Glow, Pos, FVector2D(Zone.Radius * 2.f, 110.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(255, 190, 80, 0.4f * Fade), SE_BLEND_Additive);
			DrawSprite(Art(TEXT("prop_warbanner")), Pos, FVector2D(120.f, 208.f) * Scale, FVector2D(0.5f, 1.f), false, FMath::Sin(Time * 3.f) * 2.f);
			break;
		case TBData::Judgement:
		{
			const float Fall = FMath::Clamp((Zone.Time - 0.45f) / 0.8f, 0.f, 1.f);
			DrawSprite(Glow, Pos, FVector2D(520.f, 130.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(255, 225, 120, 0.9f), SE_BLEND_Additive);
			DrawRectColor(Pos.X - 40.f * Scale, 0.f, 80.f * Scale, Pos.Y, FoeRgb(255, 240, 170, 0.05f), FoeRgb(255, 240, 170, 0.35f * (1.f - Fall)));
			DrawSprite(Art(TEXT("prop_judge")), Pos - FVector2D(0.f, (Fall * 900.f - 20.f) * Scale), FVector2D(168.f, 416.f) * Scale, FVector2D(0.5f, 1.f), false, 0.f, FLinearColor(1.f, 1.f, 1.f, FMath::Clamp(Zone.Time * 4.f, 0.f, 1.f)));
			break;
		}
		case TBData::PoisonCloud:
			for (int32 Index = 0; Index < 9; ++Index)
			{
				const float A = Index * 0.7f + Zone.Seed + Time * (0.5f + 0.1f * (Index % 3));
				const FVector2D Puff = Pos + FVector2D(FMath::Cos(A) * Zone.Radius * 0.72f, -70.f + FMath::Sin(A * 1.7f) * 55.f) * Scale;
				DrawSprite(Art(TEXT("fx_blob")), Puff, FVector2D(150.f, 120.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(70, 170, 60, 0.3f * Fade));
				DrawSprite(Glow, Puff, FVector2D(120.f, 100.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(120, 255, 90, 0.25f * Fade), SE_BLEND_Additive);
			}
			break;
		case TBData::FireWall:
			for (int32 Index = 0; Index < 5; ++Index)
			{
				const float Flick = 0.8f + 0.2f * FMath::Sin(Time * 13.f + Index * 2.f);
				const FVector2D Flame = Pos + FVector2D((Index - 2) * 36.f * Scale, 6.f * Scale);
				DrawSprite(Art(FMath::Fmod(Time * 8.f + Index, 2.f) < 1.f ? TEXT("prop_flame_0") : TEXT("prop_flame_1")), Flame, FVector2D(80.f, 260.f * Flick) * Scale * Fade, FVector2D(0.5f, 1.f), Index % 2 == 0);
			}
			DrawSprite(Glow, Pos - FVector2D(0.f, 110.f * Scale), FVector2D(420.f, 420.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(255, 110, 30, 0.45f * Fade), SE_BLEND_Additive);
			break;
		case TBData::BlackHole:
			DrawSprite(Glow, Pos, FVector2D(620.f, 620.f) * Fade * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(150, 60, 255, 0.5f), SE_BLEND_Additive);
			for (int32 Index = 0; Index < 12; ++Index)
			{
				const float In = FMath::Frac(Time * 0.9f + Index * 0.083f);
				const float A = Index * 0.52f + Time * 3.f + In * 3.f;
				DrawSprite(Glow, Pos + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (1.f - In) * 250.f * Scale, FVector2D(40.f, 40.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(210, 150, 255, 0.8f * In), SE_BLEND_Additive);
			}
			DrawSprite(Art(TEXT("fx_blob")), Pos, FVector2D(170.f, 170.f) * Fade * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(6, 0, 14));
			break;
		case TBData::ArrowRain:
			DrawSprite(Glow, Pos, FVector2D(Zone.Radius * 2.2f, 90.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(255, 230, 130, 0.45f * Fade), SE_BLEND_Additive);
			break;
		case TBData::ExplosiveTrap:
			DrawSprite(Art(TEXT("prop_mine")), Pos, FVector2D(96.f, 56.f) * Scale, FVector2D(0.5f, 1.f));
			if (FMath::Fmod(Time, 0.8f) < 0.2f)
			{
				DrawSprite(Glow, Pos - FVector2D(0.f, 44.f * Scale), FVector2D(70.f, 70.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(255, 60, 40, 0.9f), SE_BLEND_Additive);
			}
			break;
		case TBData::Turret:
		{
			const float Aim = FMath::RadiansToDegrees(-Zone.Seed);
			const bool bLeft = FMath::Cos(Zone.Seed) < 0.f;
			DrawSprite(Art(TEXT("prop_turret_base")), Pos, FVector2D(112.f, 104.f) * Scale, FVector2D(0.5f, 1.f));
			DrawSprite(Art(TEXT("prop_turret_gun")), Pos - FVector2D(0.f, 96.f * Scale), FVector2D(144.f, 80.f) * Scale, FVector2D(0.5f, 0.5f), bLeft, bLeft ? Aim + 180.f : Aim);
			break;
		}
		default:
			break;
		}
	}
	// sokół
	if (Game->GetFalconTime() > 0.f)
	{
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Game->GetFalconAngle());
		if (FMath::Cos(Phi) > 0.05f)
		{
			DrawSprite(Art(FMath::Fmod(Time, 0.24f) < 0.12f ? TEXT("prop_falcon_0") : TEXT("prop_falcon_1")), Project(WalkR + 10.f, Phi, Game->GetFalconHeight()), FVector2D(128.f, 96.f) * Scale, FVector2D(0.5f, 0.5f),
				ATBTowerGame::AngleDelta(Game->GetPlayerAngle(), Game->GetFalconAngle()) < 0.f);
		}
	}
	// promień zagłady: od dłoni do krawędzi ekranu
	if (Game->GetBeamTime() > 0.f)
	{
		const FVector2D Aim(Game->GetAimDirection().X, -Game->GetAimDirection().Y);
		const FVector2D From = Project(WalkR + 12.f, ATBTowerGame::AngleDelta(CameraAngle, Game->GetPlayerAngle()), Game->GetPlayerHeight() + 86.f) + Aim * 50.f * Scale;
		const FVector2D To = From + Aim * 1000.f * Scale;
		const float Wide = 1.f + 0.25f * FMath::Sin(Time * 40.f);
		DrawLineQuad(From, To, 74.f * Wide * Scale, FoeRgb(110, 40, 220, 0.4f));
		DrawLineQuad(From, To, 44.f * Wide * Scale, FoeRgb(200, 90, 255, 0.8f));
		DrawLineQuad(From, To, 18.f * Wide * Scale, FoeRgb(255, 240, 255));
		DrawSprite(Glow, From, FVector2D(220.f, 220.f) * Wide * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(210, 120, 255, 0.9f), SE_BLEND_Additive);
	}
}

void ATBHUD::DrawArena()
{
	const float WalkR = Game->GetWalkRadius();
	// pieczęć pod punktem kontrolnym
	if (Game->GetSealLeft() > 0 && !Game->IsInRoom())
	{
		const float SealY = Project(WalkR, 0.f, Game->GetSealFloor() * Game->FloorSpacing + 90.f).Y;
		if (SealY > -100.f && SealY < Canvas->ClipY + 100.f)
		{
			const float Hit = FMath::Clamp(1.f - Game->GetSealFlash() / 0.6f, 0.f, 1.f);
			const float Pulse = 0.35f + 0.1f * FMath::Sin(Time * 3.f) + 0.5f * Hit;
			DrawRectColor(0.f, SealY - 34.f * Scale, Canvas->ClipX, 34.f * Scale, FoeRgb(255, 90, 60, 0.f), FoeRgb(255, 120, 70, Pulse));
			DrawRectColor(0.f, SealY, Canvas->ClipX, 8.f * Scale, FoeRgb(255, 220, 150, Pulse + 0.2f), FoeRgb(255, 100, 60, 0.f));
			for (int32 Index = -4; Index <= 4; ++Index)
			{
				DrawSprite(Art(TEXT("prop_sealrune")), FVector2D(Canvas->ClipX * 0.5f + Index * 230.f * Scale + FMath::Sin(Time + Index) * 10.f * Scale, SealY - 8.f * Scale), FVector2D(64.f, 64.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(1.f, 1.f, 1.f, 0.7f + 0.3f * Hit));
			}
			DrawTextShadowed(FString::Printf(TEXT("PIECZĘĆ: jeszcze %d"), Game->GetSealLeft()), Canvas->ClipX * 0.5f, SealY - 90.f * Scale, 1.1f + 0.3f * Hit, FoeRgb(255, 190, 130), true);
		}
	}
	if (!Game->IsBossActive())
	{
		return;
	}
	for (const FTBPillar& Pillar : Game->GetPillars())
	{
		const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Pillar.Angle);
		if (FMath::Cos(Phi) < 0.05f)
		{
			continue;
		}
		const FVector2D Pos = Project(WalkR - 8.f, Phi, Game->GetBoss().Floor * Game->FloorSpacing);
		const float Light = 0.55f + 0.45f * FMath::Cos(Phi);
		if (Pillar.Broken > 0.f)
		{
			DrawSprite(Art(TEXT("prop_pillar_1")), Pos, FVector2D(176.f, 100.f) * Scale, FVector2D(0.5f, 0.96f), false, 0.f, FLinearColor(Light, Light, Light, 1.f));
			continue;
		}
		DrawSprite(Art(TEXT("prop_pillar_0")), Pos, FVector2D(128.f, 320.f) * Scale, FVector2D(0.5f, 0.98f), false, 0.f, FLinearColor(Light, Light, Light, 1.f));
	}
}

void ATBHUD::DrawTotem(const FTBEnemy& Enemy, const FVector2D& Pos, float Facing)
{
	const float Light = 0.55f + 0.45f * Facing;
	if (Enemy.Totem == 2)
	{
		// kopia zegarmistrza: identyczna, ale bez cienia
		DrawSprite(Art(FMath::Fmod(Time, 0.6f) < 0.3f ? TEXT("boss_clock_0") : TEXT("boss_clock_1")), Pos, FVector2D(256.f, 304.f) * Scale, FVector2D(0.5f, 74.f / 76.f),
			ATBTowerGame::AngleDelta(Enemy.Angle, Game->GetPlayerAngle()) < 0.f, 0.f, FLinearColor(Light, Light, Light, 1.f));
		return;
	}
	const float Pulse = 0.6f + 0.4f * FMath::Sin(Time * 5.f + Enemy.Id);
	DrawSprite(Art(TEXT("fx_glow")), Pos - FVector2D(0.f, 90.f * Scale), FVector2D(280.f, 280.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(210, 50, 255, 0.4f * Pulse), SE_BLEND_Additive);
	DrawSprite(Art(TEXT("prop_totem")), Pos, FVector2D(112.f, 192.f) * Scale, FVector2D(0.5f, 0.98f), false, 0.f, FLinearColor(Light, Light, Light, 1.f));
	if (Enemy.HitFlash > 0.f)
	{
		DrawSprite(Art(TEXT("prop_totem")), Pos, FVector2D(112.f, 192.f) * Scale, FVector2D(0.5f, 0.98f), false, 0.f, FLinearColor(1.f, 1.f, 1.f, Enemy.HitFlash / 0.15f), SE_BLEND_Additive);
	}
	const float BarW = 90.f * Scale;
	DrawRectColor(Pos.X - BarW * 0.5f, Pos.Y - 215.f * Scale, BarW, 10.f * Scale, FLinearColor(0.f, 0.f, 0.f, 0.7f), FLinearColor(0.f, 0.f, 0.f, 0.7f));
	DrawRectColor(Pos.X - BarW * 0.5f, Pos.Y - 215.f * Scale, BarW * FMath::Clamp(Enemy.Health / FMath::Max(1.f, Enemy.MaxHealth), 0.f, 1.f), 10.f * Scale, FoeRgb(220, 110, 255), FoeRgb(140, 40, 200));
}

bool ATBHUD::GreatBossFrame(const FTBBoss& Boss, FString& OutFrame, FVector2D& OutSize, FVector2D& OutPivot) const
{
	const bool bAct = Boss.State == 1 || Boss.State == 2;
	const bool bStep = FMath::Fmod(Time, 0.5f) < 0.25f;
	const bool bDown = Boss.Exposed > 0.f;
	switch (Boss.Type)
	{
	case TBData::Dragon:
		OutFrame = bDown ? TEXT("boss_dragon_3") : (Boss.State == 1 && Boss.Attack == 0 ? TEXT("boss_dragon_2") : (FMath::Fmod(Time, 0.4f) < 0.2f ? TEXT("boss_dragon_0") : TEXT("boss_dragon_1")));
		OutSize = FVector2D(448.f, 384.f);
		OutPivot = FVector2D(0.5f, 92.f / 96.f);
		return true;
	case TBData::Bulldozer:
		OutFrame = bDown ? TEXT("boss_dozer_3") : (bAct ? TEXT("boss_dozer_2") : (bStep ? TEXT("boss_dozer_0") : TEXT("boss_dozer_1")));
		OutSize = FVector2D(448.f, 320.f);
		OutPivot = FVector2D(0.5f, 78.f / 80.f);
		return true;
	case TBData::Clockmaster:
		OutFrame = bDown ? TEXT("boss_clock_3") : (bAct || Boss.Rewind > 0.f ? TEXT("boss_clock_2") : (FMath::Fmod(Time, 0.6f) < 0.3f ? TEXT("boss_clock_0") : TEXT("boss_clock_1")));
		OutSize = FVector2D(256.f, 304.f);
		OutPivot = FVector2D(0.5f, 74.f / 76.f);
		return true;
	case TBData::Cow:
		OutFrame = bDown ? TEXT("boss_cow_3") : (bAct ? TEXT("boss_cow_2") : (bStep ? TEXT("boss_cow_0") : TEXT("boss_cow_1")));
		OutSize = FVector2D(448.f, 336.f);
		OutPivot = FVector2D(0.5f, 82.f / 84.f);
		return true;
	default:
		return false;
	}
}

void ATBHUD::DrawBossMarks(const FTBBoss& Boss, const FVector2D& Pos, const FVector2D& FloorPos, const FVector2D& Size)
{
	FTBArt* Glow = Art(TEXT("fx_glow"));
	if (Boss.Exposed > 0.f)
	{
		// odsłonięty: gwiazdki nad głową i złota poświata
		DrawSprite(Glow, Pos - FVector2D(0.f, Size.Y * 0.4f * Scale), Size * 1.5f * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(255, 210, 80, 0.35f + 0.15f * FMath::Sin(Time * 10.f)), SE_BLEND_Additive);
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const float A = Time * 4.f + Index * 1.26f;
			DrawTextShadowed(TEXT("*"), Pos.X + FMath::Cos(A) * 90.f * Scale, Pos.Y - (Size.Y * 0.95f + FMath::Sin(A) * 18.f) * Scale, 1.3f, FoeRgb(255, 235, 120), true);
		}
		return;
	}
	if (Boss.Type == TBData::StormWitch && Boss.Charges > 0)
	{
		// tarcza z kulami: każda kula to jedno trafienie
		DrawSprite(Art(TEXT("fx_ring")), Pos, FVector2D(330.f, 330.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(130, 200, 255, 0.8f), SE_BLEND_Additive);
		for (int32 Index = 0; Index < Boss.Charges; ++Index)
		{
			const float A = Time * 1.8f + Index * 6.283f / Boss.Charges;
			DrawSprite(Art(TEXT("proj_orb")), Pos + FVector2D(FMath::Cos(A) * 150.f, FMath::Sin(A) * 60.f) * Scale, FVector2D(52.f, 52.f) * Scale, FVector2D(0.5f, 0.5f));
		}
		return;
	}
	if (Boss.Type == TBData::BeastWarlock)
	{
		for (const FTBEnemy& Enemy : Game->GetEnemies())
		{
			if (!Enemy.bDead && Enemy.Totem == 1)
			{
				DrawSprite(Art(TEXT("fx_ring")), Pos - FVector2D(0.f, 140.f * Scale), FVector2D(380.f, 380.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(210, 70, 255, 0.8f), SE_BLEND_Additive);
				return;
			}
		}
	}
	if (Boss.Rewind > 0.f)
	{
		const float Turn = -Time * 260.f;
		DrawSprite(Art(TEXT("prop_dial")), Pos - FVector2D(0.f, 150.f * Scale), FVector2D(400.f, 400.f) * Scale, FVector2D(0.5f, 0.5f), false, Turn, FLinearColor(1.f, 1.f, 1.f, 0.65f));
	}
	// słaby punkt: pulsujący celownik
	const bool bShow = Boss.Type != TBData::Sphinx && Boss.Type != TBData::Footballer && Boss.Type != TBData::StormWitch;
	if (bShow)
	{
		const FVector2D Weak = Game->GetWeakSpot();
		const FVector2D Spot(Pos.X + Weak.X * Scale, FloorPos.Y - (Weak.Y - Boss.Floor * Game->FloorSpacing) * Scale);
		const float Beat = 0.75f + 0.25f * FMath::Sin(Time * 7.f);
		DrawSprite(Glow, Spot, FVector2D(120.f, 120.f) * Beat * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FoeRgb(255, 80, 50, 0.6f), SE_BLEND_Additive);
		DrawSprite(Art(TEXT("prop_weak")), Spot, FVector2D(64.f, 64.f) * Beat * Scale, FVector2D(0.5f, 0.5f), false, Time * 40.f);
	}
	if (Boss.Mark > 0.f)
	{
		DrawSprite(Art(TEXT("proj_skull")), Pos - FVector2D(0.f, (Size.Y + 40.f) * Scale), FVector2D(72.f, 72.f) * Scale, FVector2D(0.5f, 0.5f), false, FMath::Sin(Time * 6.f) * 10.f);
	}
}

void ATBHUD::DrawGuardBar(float X, float Y, float W)
{
	const FTBBoss& Boss = Game->GetBoss();
	const float H = 14.f * Scale;
	DrawRectColor(X - 4.f * Scale, Y - 3.f * Scale, W + 8.f * Scale, H + 6.f * Scale, FLinearColor(0.f, 0.f, 0.f, 0.75f), FLinearColor(0.f, 0.f, 0.f, 0.75f));
	if (Boss.Exposed > 0.f)
	{
		const float Left = FMath::Clamp(Boss.Exposed / 5.f, 0.f, 1.f);
		const float Blink = 0.7f + 0.3f * FMath::Sin(RealTime * 14.f);
		DrawRectColor(X, Y, W * Left, H, FoeRgb(255, 235, 120, Blink), FoeRgb(255, 150, 40, Blink));
		return;
	}
	const float Ratio = FMath::Clamp(Boss.Guard / FMath::Max(1.f, Game->GetGuardMax()), 0.f, 1.f);
	DrawRectColor(X, Y, W * Ratio, H, FoeRgb(130, 215, 255), FoeRgb(50, 110, 220));
	for (int32 Index = 1; Index < 5; ++Index)
	{
		DrawRectColor(X + W * Index / 5.f, Y, 2.f * Scale, H, FLinearColor(0.f, 0.f, 0.f, 0.6f), FLinearColor(0.f, 0.f, 0.f, 0.6f));
	}
}
