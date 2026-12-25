// Tower Brawler – kot w świecie i ultra durne zbliżenie na cały ekran podczas głaskania (pixel art).
#include "TBHUD.h"

#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace
{
	FLinearColor CatRgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}

	FLinearColor CatGray(float Value, float Alpha = 1.f)
	{
		return FLinearColor(Value, Value, Value, Alpha);
	}

	float CatHash(int32 Seed)
	{
		return FMath::Frac(FMath::Sin(Seed * 12.9898f + 4.1f) * 43758.5453f);
	}
}

void ATBHUD::DrawCat(float Top, float WalkR)
{
	const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Game->GetCatAngle());
	const float Facing = FMath::Cos(Phi);
	if (Facing < 0.15f)
	{
		return;
	}
	const FVector2D Feet = Project(WalkR + 10.f, Phi, Top + Game->GetCatHop());
	const float Anim = Game->GetCatAnim();
	const TCHAR* Frame = TEXT("cat_sit");
	switch (Game->GetCatState())
	{
	case 0:
	{
		static const TCHAR* Walk[4] = { TEXT("cat_walk_0"), TEXT("cat_walk_1"), TEXT("cat_walk_2"), TEXT("cat_walk_3") };
		Frame = Walk[FMath::FloorToInt(Anim * 8.f) % 4];
		break;
	}
	case 2:
		Frame = Game->GetCatHop() > 6.f ? TEXT("cat_hop") : TEXT("cat_walk_1");
		break;
	case 3:
		Frame = FMath::Fmod(Time, 1.04f) < 0.52f ? TEXT("cat_pet_0") : TEXT("cat_pet_1");
		break;
	default:
		break;
	}
	const float Light = 0.55f + 0.45f * Facing;
	if (Game->GetCatHop() > 0.f)
	{
		DrawSprite(Art(TEXT("fx_blob")), Project(WalkR + 10.f, Phi, Top), FVector2D(70.f, 14.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(0.f, 0.f, 0.f, 0.3f));
	}
	const float Halo = 0.8f + 0.2f * FMath::Sin(Time * 2.6f);
	DrawSprite(Art(TEXT("fx_glow")), Feet - FVector2D(0.f, 48.f * Scale), FVector2D(250.f, 210.f) * Halo * Scale, FVector2D(0.5f, 0.5f), false, 0.f, CatRgb(255, 190, 110, 0.38f * Facing), SE_BLEND_Additive);
	DrawSprite(Art(Frame), Feet, FVector2D(128.f, 96.f) * Scale, FVector2D(0.5f, 23.f / 24.f), !Game->IsCatFacingRight(), 0.f, CatGray(Light));
	if (Game->GetPetTime() <= 0.f && !Game->IsMenuOpen())
	{
		DrawTextShadowed(TEXT("Mruczek"), Feet.X, Feet.Y - 138.f * Scale, 0.8f, CatRgb(255, 190, 120, Facing), true);
		const float Beat = 0.85f + 0.15f * FMath::Abs(FMath::Sin(RealTime * 3.f));
		DrawSprite(Art(TEXT("icon_heart")), Feet - FVector2D(0.f, 158.f * Scale), FVector2D(34.f, 34.f) * Beat * Scale, FVector2D(0.5f, 0.5f), false, 0.f, CatGray(1.f, Facing));
	}
	if (Game->GetNearbyNpc() == 8 && !Game->IsMenuOpen())
	{
		const float Bob = FMath::Sin(RealTime * 5.f) * 4.f * Scale;
		DrawTextShadowed(TEXT("[E] Pogłaskaj kota"), Feet.X, Feet.Y - 190.f * Scale - TextHeight(0.85f) + Bob, 0.85f, CatRgb(255, 255, 200, Facing), true);
	}
}

void ATBHUD::DrawPetHand()
{
	// mała dłoń w świecie (widać ją tuż przed i po zbliżeniu)
	const float Phi = ATBTowerGame::AngleDelta(CameraAngle, Game->GetCatAngle());
	const FVector2D Back = Project(Game->GetWalkRadius() + 14.f, Phi, Game->GetCatFloor() * Game->FloorSpacing + 60.f);
	const bool bRight = Game->IsFacingRight();
	const float Stroke = FMath::Sin(Time * 6.04f) * 18.f * Scale;
	const FString HandArt = FString::Printf(TEXT("pet_hand_%d"), Game->GetEquipped(TBData::Chest).bValid ? 1 : 0);
	DrawSprite(Art(*HandArt), Back + FVector2D((bRight ? 1.f : -1.f) * Stroke, 0.f), FVector2D(96.f, 64.f) * Scale, FVector2D(0.85f, 0.55f), !bRight, bRight ? 12.f : -12.f);
}

void ATBHUD::DrawCatCloseup()
{
	const float PetTime = Game->GetPetTime();
	if (PetTime <= 0.f)
	{
		return;
	}
	const float Elapsed = ATBTowerGame::PetDuration - PetTime;
	const float In = FMath::Clamp(Elapsed / 0.3f, 0.f, 1.f);
	const float Out = FMath::Clamp(PetTime / 0.35f, 0.f, 1.f);
	const float Vis = FMath::Min(In, Out);
	if (Vis <= 0.f)
	{
		return;
	}
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const FVector2D Mid(W * 0.5f, H * 0.5f);
	const float ZoomIn = 1.f - FMath::Pow(1.f - In, 3.f);
	const float Zoom = FMath::Lerp(0.12f, 1.f, ZoomIn) * FMath::Lerp(1.15f, 1.f, Out) * (1.f + 0.02f * FMath::Sin(Elapsed * 2.5f));
	const float Wobble = (1.f - In) * 25.f;

	DrawRectColor(0.f, 0.f, W, H, FLinearColor(0.f, 0.f, 0.f, Vis), FLinearColor(0.f, 0.f, 0.f, Vis));

	// tło: obracający się promienisty wybuch szczęścia
	const float Diagonal = FMath::Sqrt(W * W + H * H) * 1.08f;
	DrawSprite(Art(TEXT("cat_closeup_bg")), Mid, FVector2D(Diagonal, Diagonal) * Zoom, FVector2D(0.5f, 0.5f), false, Elapsed * 14.f + Wobble, FLinearColor(1.f, 1.f, 1.f, Vis));

	// kot i ręka na cały ekran
	const float CatH = H * Zoom;
	const float CatW = CatH * 16.f / 9.f;
	const float StrokePhase = FMath::Sin(Elapsed * PI * 2.f / 1.04f);           // ręka tam i z powrotem
	const float Squish = FMath::Abs(StrokePhase);
	if (FTBArt* Photo = Art(TEXT("cat_real")))
	{
		// ULTRA REALISTYCZNY KOT: prawdziwe zdjęcie w środku pikselowej gry, powoli najeżdża kamera,
		// a kot "oddycha" w rytm głaskania
		const float Aspect = static_cast<float>(Photo->GetSizeX()) / FMath::Max(1, Photo->GetSizeY());
		const float Cover = FMath::Max(W / Aspect, H) * Zoom * (1.04f + 0.06f * Elapsed / ATBTowerGame::PetDuration) * (1.f + 0.012f * Squish);
		DrawSprite(Photo, Mid + FVector2D(FMath::Sin(Elapsed * 0.7f) * 12.f, FMath::Cos(Elapsed * 0.9f) * 8.f) * Scale, FVector2D(Cover * Aspect, Cover),
			FVector2D(0.5f, 0.5f), false, -Wobble * 0.3f, FLinearColor(1.f, 1.f, 1.f, Vis));
		DrawSprite(Art(TEXT("fx_glow")), Mid, FVector2D(W, H) * 1.6f, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(1.f, 0.85f, 0.7f, 0.12f * Vis), SE_BLEND_Additive);
	}
	else
	{
		const TCHAR* CatFrame = StrokePhase > 0.f ? TEXT("cat_closeup_1") : TEXT("cat_closeup_0");
		DrawSprite(Art(CatFrame), FVector2D(Mid.X, Mid.Y + CatH * 0.5f), FVector2D(CatW * (1.f + 0.02f * Squish), CatH * (1.f - 0.035f * Squish)), FVector2D(0.5f, 1.f), false, -Wobble * 0.4f,
			FLinearColor(1.f, 1.f, 1.f, Vis));
		const FString HandArt = FString::Printf(TEXT("cat_closeup_hand_%d"), Game->GetEquipped(TBData::Chest).bValid ? 1 : 0);
		const float HandW = CatW * 0.5f;
		const float HandH = HandW * 0.5f;
		const float HandX = Mid.X - CatW * 0.5f - CatW * 0.05f + (0.5f + 0.5f * StrokePhase) * CatW * 0.13f;
		const float HandY = Mid.Y - CatH * 0.5f + CatH * 0.04f + (1.f - Squish) * CatH * 0.02f;
		DrawSprite(Art(*HandArt), FVector2D(HandX, HandY), FVector2D(HandW, HandH), FVector2D(0.f, 0.f), false, 4.f * StrokePhase, FLinearColor(1.f, 1.f, 1.f, Vis));
	}

	// serduszka lecą w górę
	for (int32 Index = 0; Index < 10; ++Index)
	{
		const float Rise = FMath::Frac(Elapsed * 0.42f + Index / 10.f);
		const float X = W * (0.08f + 0.84f * CatHash(Index)) + FMath::Sin(Elapsed * 3.f + Index) * 30.f * Scale;
		const float Y = H * (1.05f - Rise * 1.1f);
		const float Size = (60.f + 70.f * CatHash(Index + 31)) * Scale;
		DrawSprite(Art(TEXT("icon_heart")), FVector2D(X, Y), FVector2D(Size, Size), FVector2D(0.5f, 0.5f), false, FMath::Sin(Elapsed * 4.f + Index) * 15.f,
			FLinearColor(1.f, 1.f, 1.f, Vis * (1.f - Rise) * 0.9f));
	}

	// MRRRRRR coraz dłuższe, trzęsie się
	FString Purr = TEXT("MR");
	const int32 Rs = 2 + FMath::FloorToInt(Elapsed * 5.f);
	for (int32 Index = 0; Index < Rs; ++Index)
	{
		Purr += TEXT("R");
	}
	const FVector2D Shake(FMath::Sin(Time * 47.f) * 5.f * Scale, FMath::Cos(Time * 53.f) * 4.f * Scale);
	DrawTextShadowed(Purr, Mid.X + Shake.X, H * 0.8f + Shake.Y, 4.f, CatRgb(255, 255, 255, Vis), true);

	static const TCHAR* Captions[] = {
		TEXT("*kot jest zadowolony*"), TEXT("+100 DO SZCZĘŚCIA"), TEXT("GŁASKANIE: POZIOM MISTRZ"), TEXT("wieża może poczekać"), TEXT("KOT. 10/10."),
	};
	const int32 Caption = (FMath::FloorToInt(Elapsed / 0.9f) + Game->GetCatPets()) % UE_ARRAY_COUNT(Captions);
	const float Pop = 1.f + 0.15f * FMath::Max(0.f, 1.f - FMath::Fmod(Elapsed, 0.9f) * 5.f);
	DrawTextShadowed(Captions[Caption], Mid.X, H * 0.06f, 1.8f * Pop, CatRgb(255, 240, 120, Vis), true);
	DrawTextShadowed(FString::Printf(TEXT("GŁASKI: %d"), Game->GetCatPets()), W - 40.f * Scale - 260.f * Scale, H - 70.f * Scale, 1.1f, CatRgb(255, 220, 240, Vis), false);

	// błysk przy wejściu
	if (In < 1.f)
	{
		DrawRectColor(0.f, 0.f, W, H, FLinearColor(1.f, 1.f, 1.f, (1.f - In) * 0.8f), FLinearColor(1.f, 1.f, 1.f, (1.f - In) * 0.8f));
	}
}
