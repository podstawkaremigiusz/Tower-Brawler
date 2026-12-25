// Tower Brawler – v24: ręce postaci. Dwa ramiona z łokciami, broń obraca się w dłoni, a ruch ciosu widać od zamachu do końca.
#include "TBHUD.h"

#include "Engine/Canvas.h"
#include "TBData.h"
#include "TBTowerGame.h"

namespace
{
	FLinearColor ArmRgb(int32 R, int32 G, int32 B, float A = 1.f) { return FLinearColor(FMath::Pow(R / 255.f, 2.2f), FMath::Pow(G / 255.f, 2.2f), FMath::Pow(B / 255.f, 2.2f), A); }

	// miara: 1 jednostka = 4 piksele rysunku 256x256; kąty względem celowania, dodatnie w dół
	constexpr float ArmBone = 6.6f;
	constexpr float ArmGrip = 30.f / 64.f;
	const float ModelReach[TBData::WeaponModelCount] = { 4.6f, 7.1f, 18.6f, 21.2f, 22.5f, 26.3f, 32.7f, 28.9f, 26.3f, 31.4f, 34.0f, 19.9f, 19.9f, 19.9f, 19.9f, 23.8f, 34.0f, 27.6f, 27.6f, 21.2f, 26.3f, 21.2f, 16.1f, 30.2f, 30.2f, 31.4f, 34.0f, 34.0f, 26.3f, 18.6f, 32.7f, 30.2f, 31.4f, 34.0f, 31.4f, 27.6f, 31.4f, 32.7f, 30.2f, 30.2f, 21.2f, 21.2f, 21.2f, 17.4f, 34.0f, 30.2f, 32.7f, 30.2f, 32.7f, 34.0f, 16.1f, 34.0f, 26.3f, 34.0f };

	struct FArmKey { float Time, HandA, HandR, WeaponA, Lunge; };

	FArmKey BlendKeys(const FArmKey& A, const FArmKey& B, float T)
	{
		const float S = T * T * (3.f - 2.f * T);
		return { T, FMath::Lerp(A.HandA, B.HandA, S), FMath::Lerp(A.HandR, B.HandR, S), FMath::Lerp(A.WeaponA, B.WeaponA, S), FMath::Lerp(A.Lunge, B.Lunge, S) };
	}

	FArmKey PlayKeys(const FArmKey* Keys, int32 Count, float T)
	{
		for (int32 Index = 1; Index < Count; ++Index)
		{
			if (T <= Keys[Index].Time)
			{
				return BlendKeys(Keys[Index - 1], Keys[Index], FMath::Clamp((T - Keys[Index - 1].Time) / FMath::Max(0.001f, Keys[Index].Time - Keys[Index - 1].Time), 0.f, 1.f));
			}
		}
		return Keys[Count - 1];
	}

	enum EMove : uint8 { MoveStab, MoveSwing, MoveHeavy, MoveCast, MoveShoot };

	FArmKey RestKey(uint8 Move)
	{
		switch (Move)
		{
		case MoveStab: return { 1.f, 30.f, 9.5f, -12.f, 0.f };
		case MoveSwing: return { 1.f, 32.f, 10.f, -34.f, 0.f };
		case MoveHeavy: return { 1.f, 48.f, 9.5f, -52.f, 0.f };
		case MoveCast: return { 1.f, 18.f, 10.5f, -22.f, 0.f };
		default: return { 1.f, 4.f, 11.5f, 0.f, 0.f };
		}
	}

	/** Poza ręki w chwili T (0 początek ciosu, 1 koniec). bUp: cios od dołu do góry. */
	FArmKey StrikeKey(uint8 Move, float T, bool bUp)
	{
		const FArmKey Rest = RestKey(Move);
		if (T >= 1.f)
		{
			return Rest;
		}
		if (Move == MoveStab)
		{
			// łokieć w tył, pchnięcie na całą długość ręki i powrót
			const FArmKey Keys[] = { { 0.f, 128.f, 5.f, -6.f, -3.f }, { 0.16f, 140.f, 6.5f, 0.f, -4.f }, { 0.38f, -2.f, 13.1f, 0.f, 9.f }, { 0.56f, -2.f, 13.1f, 0.f, 8.f }, Rest };
			return PlayKeys(Keys, 5, T);
		}
		if (Move == MoveSwing)
		{
			if (bUp)
			{
				const FArmKey Keys[] = { { 0.f, 84.f, 9.f, 128.f, -2.f }, { 0.12f, 90.f, 9.f, 140.f, -3.f }, { 0.42f, -48.f, 12.8f, -66.f, 7.f }, { 0.62f, -62.f, 12.f, -84.f, 6.f }, Rest };
				return PlayKeys(Keys, 5, T);
			}
			const FArmKey Keys[] = { { 0.f, -98.f, 9.5f, -152.f, -2.f }, { 0.12f, -108.f, 9.5f, -168.f, -3.f }, { 0.42f, 40.f, 12.8f, 62.f, 8.f }, { 0.62f, 54.f, 12.2f, 82.f, 7.f }, Rest };
			return PlayKeys(Keys, 5, T);
		}
		if (Move == MoveHeavy)
		{
			// długa broń: wielki zamach znad głowy, uderzenie, chwila bezwładu
			const FArmKey Keys[] = { { 0.f, -104.f, 10.f, -150.f, -4.f }, { 0.18f, -122.f, 10.5f, -198.f, -7.f }, { 0.44f, 36.f, 12.9f, 52.f, 13.f }, { 0.68f, 44.f, 12.6f, 66.f, 12.f }, Rest };
			return PlayKeys(Keys, 5, T);
		}
		// różdżka i kostur: uniesienie i machnięcie w stronę celu
		const FArmKey Keys[] = { { 0.f, -58.f, 9.f, -82.f, -2.f }, { 0.14f, -62.f, 8.5f, -90.f, -3.f }, { 0.42f, 6.f, 13.f, 14.f, 5.f }, { 0.6f, 8.f, 12.6f, 16.f, 4.f }, Rest };
		return PlayKeys(Keys, 5, T);
	}

	/** Poza zamachu podczas ładowania mocnego ciosu. */
	FArmKey ChargeKey(uint8 Move, float Charge)
	{
		const FArmKey Back = Move == MoveStab ? FArmKey{ 0.f, 146.f, 8.f, -4.f, -7.f } : (Move == MoveCast ? FArmKey{ 0.f, -80.f, 10.f, -96.f, -3.f } : (Move == MoveHeavy ? FArmKey{ 0.f, -128.f, 11.f, -205.f, -8.f } : FArmKey{ 0.f, -118.f, 10.f, -178.f, -6.f }));
		return BlendKeys(RestKey(Move), Back, FMath::Clamp(Charge * 1.4f, 0.f, 1.f));
	}

	float BowSpan(int32 Model)
	{
		switch (Model)
		{
		case 12: return 8.6f;    // krótki łuk
		case 13: return 14.f;    // długi łuk
		case 14: return 12.4f;
		case 40: case 41: case 42: return 12.6f;
		default: return 11.6f;
		}
	}
}

uint8 ATBHUD::ArmMove() const
{
	const uint8 Style = Game->GetAnimStyle();
	if (Style == TBData::AnimStab) { return MoveStab; }
	if (Style == TBData::AnimSwing) { return MoveSwing; }
	if (Style == TBData::AnimHeavy) { return MoveHeavy; }
	return TBData::WeaponModels[Game->GetHeldModel()].Base == 3 ? MoveCast : MoveShoot;
}

float ATBHUD::ArmLunge(const FTBArmView& View) const
{
	const uint8 Move = ArmMove();
	if (Move == MoveShoot)
	{
		return View.Attack < 1.f ? -5.f * (1.f - View.Attack) : 0.f;
	}
	return View.Charge > 0.f ? ChargeKey(Move, View.Charge).Lunge : (View.Attack < 1.f ? StrikeKey(Move, View.Attack, false).Lunge : 0.f);
}

FVector2D ATBHUD::ArmPoint(const FTBArmView& View, const FVector2D& From, float Angle, float Units) const
{
	// kąt w układzie postaci (0 przed siebie, 90 w dół) na punkt ekranu
	const float Rad = FMath::DegreesToRadians(Angle);
	const float K = View.BodySize.X / 256.f * 4.f;
	return From + FVector2D(FMath::Cos(Rad) * (View.bRight ? 1.f : -1.f), FMath::Sin(Rad)) * Units * K;
}

void ATBHUD::DrawArmBones(const FTBArmView& View, const FVector2D& Shoulder, const FVector2D& Hand, bool bFar)
{
	const float K = View.BodySize.X / 256.f * 4.f;
	const float Side = View.bRight ? 1.f : -1.f;
	const FVector2D Way((Hand.X - Shoulder.X) * Side, Hand.Y - Shoulder.Y);
	const float Length = FMath::Clamp(static_cast<float>(Way.Size()) / K, 1.5f, ArmBone * 2.f - 0.1f);
	const float Base = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Way.Y), static_cast<float>(Way.X)));
	const float Upper = Base + FMath::RadiansToDegrees(FMath::Acos(Length / (2.f * ArmBone)));
	const FVector2D Elbow = ArmPoint(View, Shoulder, Upper, ArmBone);
	const FVector2D Reached = ArmPoint(View, Shoulder, Base, Length);
	const FVector2D Fore((Reached.X - Elbow.X) * Side, Reached.Y - Elbow.Y);
	const float Lower = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Fore.Y), static_cast<float>(Fore.X)));
	const int32 Chest = EquippedLook(TBData::Chest);
	const FVector2D Size(64.f * K, 32.f * K);
	const FVector2D Pivot(View.bRight ? 17.f / 64.f : 1.f - 17.f / 64.f, 0.5f);
	const float Dim = bFar ? 0.72f : 1.f;
	const FLinearColor Tint(View.Tint.R * Dim, View.Tint.G * Dim, View.Tint.B * Dim, View.Tint.A);
	DrawSprite(Art(*FString::Printf(TEXT("armu_%d"), Chest)), Shoulder, Size, Pivot, !View.bRight, Upper * Side, Tint);
	DrawSprite(Art(*FString::Printf(TEXT("armf_%d"), Chest)), Elbow, Size, Pivot, !View.bRight, Lower * Side, Tint);
}

void ATBHUD::DrawHeld(const FTBArmView& View, const TCHAR* Name, const FVector2D& Hand, float Angle, const FLinearColor& Tint)
{
	const float K = View.BodySize.X / 256.f * 4.f;
	DrawSprite(Art(Name), Hand, FVector2D(64.f * K, 32.f * K), FVector2D(View.bRight ? ArmGrip : 1.f - ArmGrip, 0.5f), !View.bRight, Angle * (View.bRight ? 1.f : -1.f), Tint);
}

FVector2D ATBHUD::ArmShoulder(const FTBArmView& View, bool bFar) const
{
	const FVector2D Spot = HeroShoulder(View.Frame) + (bFar ? FVector2D(13.f, 1.f) : FVector2D(0.f, 0.f));
	return View.Feet + FVector2D((View.bRight ? 1.f : -1.f) * Spot.X * View.BodySize.X / 256.f, Spot.Y * View.BodySize.Y / 256.f);
}

void ATBHUD::DrawBladeTrail(const FTBArmView& View, const FVector2D& Shoulder, float T, float Reach, bool bUp)
{
	const uint8 Move = ArmMove();
	const float Start = Move == MoveHeavy ? 0.18f : (Move == MoveStab ? 0.16f : 0.12f);
	const float Stop = Move == MoveHeavy ? 0.68f : 0.6f;
	if (Move > MoveHeavy || T <= Start || T >= Stop + 0.22f)
	{
		return;
	}
	// smuga ciągnie się dokładnie tam, gdzie przed chwilą było ostrze
	const float Fade = T > Stop ? 1.f - (T - Stop) / 0.22f : 1.f;
	const float Head = FMath::Min(T, Stop);
	const float Tail = FMath::Max(Start, Head - 0.24f);
	const float K = View.BodySize.X / 256.f * 4.f;
	const FLinearColor Glow = View.Power > 0.f ? ArmRgb(255, 226, 140) : FLinearColor::White;
	constexpr int32 Steps = 9;
	FVector2D OldTip = FVector2D::ZeroVector;
	FVector2D OldMid = FVector2D::ZeroVector;
	TArray<FCanvasUVTri> Tris;
	for (int32 Step = 0; Step <= Steps; ++Step)
	{
		const float Share = static_cast<float>(Step) / Steps;
		const FArmKey Key = StrikeKey(Move, FMath::Lerp(Tail, Head, Share), bUp);
		const FVector2D Hand = ArmPoint(View, Shoulder, View.Aim + Key.HandA, Key.HandR);
		const FVector2D Tip = ArmPoint(View, Hand, View.Aim + Key.WeaponA, Reach);
		const FVector2D Mid = ArmPoint(View, Hand, View.Aim + Key.WeaponA, Reach * 0.6f);
		if (Step > 0)
		{
			const float A0 = 0.75f * Fade * (Step - 1) / Steps;
			const float A1 = 0.75f * Fade * Share;
			const FLinearColor Old(Glow.R, Glow.G, Glow.B, A0);
			const FLinearColor New(Glow.R, Glow.G, Glow.B, A1);
			const FLinearColor OldIn(Glow.R, Glow.G, Glow.B, 0.f);
			const FLinearColor NewIn(Glow.R, Glow.G, Glow.B, 0.f);
			if (Move == MoveStab)
			{
				const FVector2D Wide(0.f, 1.1f * K * Share);
				AddQuad(Tris, OldTip - Wide, Tip - Wide, Tip + Wide, OldTip + Wide, FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), Old, New, New, Old);
			}
			else
			{
				AddQuad(Tris, OldTip, Tip, Mid, OldMid, FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), Old, New, NewIn, OldIn);
			}
		}
		OldTip = Tip;
		OldMid = Mid;
	}
	DrawTris(Art(TEXT("white")), Tris);
}

void ATBHUD::DrawBackArm(const FTBArmView& View)
{
	bOwnBackArm = false;
	const uint8 Move = ArmMove();
	const int32 Model = Game->GetHeldModel();
	const FVector2D Near = ArmShoulder(View, false);
	const FVector2D Far = ArmShoulder(View, true);
	const FLinearColor Tint = View.Tint;
	if (Game->HasSecondBlade())
	{
		// druga broń: ręka idzie chwilę po pierwszej, a co drugi cios to ona prowadzi
		const float T = View.Attack >= 1.f || ArmMove() > MoveHeavy ? 1.f : (Game->IsOffTurn() ? FMath::Clamp(View.Attack / 0.72f, 0.f, 1.f) : FMath::Clamp((View.Attack - 0.28f) / 0.72f, 0.f, 1.f));
		const bool bWaiting = View.Attack < 1.f && !Game->IsOffTurn() && View.Attack < 0.28f;
		const uint8 OffMove = Move > MoveHeavy ? static_cast<uint8>(MoveStab) : Move;
		FArmKey Key = View.Charge > 0.f ? ChargeKey(OffMove, View.Charge) : (bWaiting ? RestKey(OffMove) : StrikeKey(OffMove, T, Move == MoveSwing));
		if (View.Charge <= 0.f && (T >= 1.f || bWaiting))
		{
			Key = { 1.f, 52.f, 10.5f, -8.f, 0.f };   // garda niżej, żeby było widać oba ostrza
		}
		const int32 Look = EquippedLook(TBData::OffHand);
		const FVector2D Hand = ArmPoint(View, Far, View.Aim + Key.HandA, Key.HandR);
		if (T < 1.f && !bWaiting && View.Charge <= 0.f)
		{
			DrawBladeTrail(View, Far, T, Look == TBData::BladeShort || Look == TBData::BladeFeather ? 26.f : 20.f, Move == MoveSwing);
		}
		DrawHeld(View, TBData::OffhandArm(Look), Hand, View.Aim + Key.WeaponA, Tint);
		DrawArmBones(View, Far, Hand, true);
		bOwnBackArm = true;
		return;
	}
	const uint8 Base = TBData::WeaponModels[Model].Base;
	if (Base == 2)
	{
		// łuk trzyma dalsza ręka, a bliższa naciąga cięciwę
		const FVector2D Hand = ArmPoint(View, Far, View.Aim, 12.4f);
		const FString Bow = FString(TBData::WeaponModels[Model].Arm).Replace(TEXT("arm_"), TEXT("bowb_"));
		FTBArt* Bare = Art(*Bow);
		DrawHeld(View, Bare ? *Bow : TBData::WeaponModels[Model].Arm, Hand, View.Aim, Tint);
		DrawArmBones(View, Far, Hand, true);
		bOwnBackArm = true;
		return;
	}
	if (Game->IsTwoHanded() && Move <= MoveCast)
	{
		// oburącz: druga dłoń trzyma dół drzewca
		const FArmKey Key = View.Spin != 0.f ? FArmKey{ 0.f, View.Spin - View.Aim, 12.f, View.Spin - View.Aim, 0.f } : (View.Charge > 0.f ? ChargeKey(Move, View.Charge) : StrikeKey(Move, View.Attack, false));
		const FVector2D Hand = ArmPoint(View, Near, View.Aim + Key.HandA, Key.HandR);
		DrawArmBones(View, Far, ArmPoint(View, Hand, View.Aim + Key.WeaponA, -5.f), true);
		bOwnBackArm = true;
		return;
	}
	if (Move == MoveShoot && Model != TBData::HandCrossbowModel)
	{
		// kusza: po strzale dalsza ręka chwyta cięciwę i ciągnie ją do zamka
		const float Pull = View.Reload > 0.f ? FMath::Clamp((0.92f - View.Reload) / 0.55f, 0.f, 1.f) : 1.f;
		const FVector2D Grip = ArmPoint(View, Near, View.Aim + 4.f, 11.5f - 3.f * (1.f - View.Attack));
		DrawArmBones(View, Far, ArmPoint(View, Grip, View.Aim, Pull < 1.f ? FMath::Lerp(9.f, 2.f, Pull) : 4.f), true);
		bOwnBackArm = true;
	}
}

void ATBHUD::DrawFrontArm(const FTBArmView& View)
{
	const uint8 Move = ArmMove();
	const int32 Model = Game->GetHeldModel();
	const TBData::FWeaponModel& Def = TBData::WeaponModels[Model];
	const float K = View.BodySize.X / 256.f * 4.f;
	const FVector2D Near = ArmShoulder(View, false);
	const float Side = View.bRight ? 1.f : -1.f;
	const float Reach = ModelReach[Model];
	FVector2D Hand = Near;
	FVector2D Tip = Near;
	float Angle = View.Aim;

	if (Def.Base == 2)
	{
		// po strzale: ręka odskakuje, sięga do kołczanu, nakłada strzałę i znów napina
		const FVector2D Bow = ArmPoint(View, ArmShoulder(View, true), View.Aim, 12.4f);
		const bool bHarp = Art(*FString(Def.Arm).Replace(TEXT("arm_"), TEXT("bowb_"))) == nullptr;
		const float R = View.Charge > 0.f ? 0.f : View.Reload;
		const float Pull = View.Charge > 0.f ? 0.4f + 0.6f * View.Charge : (R > 0.f ? 0.4f * FMath::Clamp(1.f - R / 0.35f, 0.f, 1.f) : 0.4f);
		const FVector2D Nock = ArmPoint(View, Bow, View.Aim, -1.f - 10.f * Pull);
		const bool bNocked = R < 0.4f && !bHarp;
		if (R > 0.8f)
		{
			Hand = ArmPoint(View, Bow, View.Aim + 6.f, -11.f - 4.f * (1.f - R) * 5.f);
		}
		else if (R > 0.4f)
		{
			const float Reached = FMath::Sin((0.8f - R) / 0.4f * PI);
			Hand = FMath::Lerp(ArmPoint(View, Bow, View.Aim, -11.f + 10.f * (0.8f - R) / 0.4f), ArmPoint(View, Near, -128.f, 10.f), Reached);
		}
		else
		{
			Hand = bHarp ? ArmPoint(View, Bow, View.Aim, -2.f - 3.f * FMath::Abs(FMath::Sin(Time * 9.f))) : Nock;
		}
		if (!bHarp)
		{
			const float Span = BowSpan(Model);
			const FVector2D Middle = bNocked ? Nock : ArmPoint(View, Bow, View.Aim, R > 0.8f ? 0.6f + FMath::Sin(Time * 90.f) * 0.8f : -1.f);
			for (int32 End = -1; End <= 1; End += 2)
			{
				DrawLineQuad(ArmPoint(View, ArmPoint(View, Bow, View.Aim, -1.f), View.Aim + 90.f, End * Span), Middle, 0.45f * K, ArmRgb(240, 236, 224, View.Tint.A));
			}
			if (bNocked)
			{
				const FVector2D Arrow = ArmPoint(View, Nock, View.Aim, 8.6f);
				DrawSprite(Art(TEXT("proj_arrow")), Arrow, FVector2D(18.f * K, 6.f * K), FVector2D(0.5f, 0.5f), !View.bRight, View.Aim * Side, View.Tint);
				DrawAmmoGlow(Game->GetAmmo(), ArmPoint(View, Nock, View.Aim, 16.f), 0.8f);
			}
		}
		Tip = ArmPoint(View, Bow, View.Aim, 12.f);
		DrawArmBones(View, Near, Hand, false);
	}
	else if (Move == MoveShoot)
	{
		const float Kick = View.Attack < 1.f ? 1.f - View.Attack : 0.f;
		Angle = View.Aim - 16.f * Kick * Kick + (View.Charge > 0.f ? FMath::Sin(Time * 60.f) * 1.6f * View.Charge : 0.f);
		Hand = ArmPoint(View, Near, View.Aim + 4.f, 11.5f - 3.f * Kick);
		DrawHeld(View, Def.Arm, Hand, Angle, View.Tint);
		if (View.Reload < 0.4f && Def.Base == 4)
		{
			DrawSprite(Art(TEXT("proj_bolt")), ArmPoint(View, Hand, Angle, FMath::Lerp(11.f, 7.f, View.Reload / 0.4f)), FVector2D(16.f * K, 5.f * K), FVector2D(0.5f, 0.5f), !View.bRight, Angle * Side, View.Tint);
			DrawAmmoGlow(Game->GetAmmo(), ArmPoint(View, Hand, Angle, 18.f), 0.8f);
		}
		if (Kick > 0.35f)
		{
			DrawSprite(Art(TEXT("fx_glow")), ArmPoint(View, Hand, Angle, Reach), FVector2D(16.f, 16.f) * K * Kick, FVector2D(0.5f, 0.5f), false, 0.f, ArmRgb(255, 226, 150, Kick), SE_BLEND_Additive);
		}
		Tip = ArmPoint(View, Hand, Angle, Reach);
		DrawArmBones(View, Near, Hand, false);
	}
	else
	{
		const bool bPair = Game->HasSecondBlade();
		float T = View.Attack;
		if (bPair && T < 1.f)
		{
			T = Game->IsOffTurn() ? (T < 0.28f ? 1.f : (T - 0.28f) / 0.72f) : FMath::Clamp(T / 0.72f, 0.f, 1.f);
		}
		const bool bUp = Move == MoveSwing && !bPair && Game->GetSwingCount() % 2 == 0 && View.Power <= 0.f;
		FArmKey Key = View.Charge > 0.f ? ChargeKey(Move, View.Charge) : StrikeKey(Move, T, bUp);
		if (View.Spin != 0.f)
		{
			Key = { 0.f, View.Spin - View.Aim, 12.6f, View.Spin - View.Aim, 0.f };   // Wir: broń kręci się dookoła
		}
		if (View.Charge > 0.6f)
		{
			Key.WeaponA += FMath::Sin(Time * 50.f) * 2.5f;
		}
		Angle = View.Aim + Key.WeaponA;
		Hand = ArmPoint(View, Near, View.Aim + Key.HandA, Key.HandR);
		Tip = ArmPoint(View, Hand, Angle, Reach);
		if (T < 1.f && View.Charge <= 0.f && View.Spin == 0.f)
		{
			DrawBladeTrail(View, Near, T, Reach, bUp);
		}
		DrawHeld(View, Def.Arm, Hand, Angle, View.Tint);
		if (Move == MoveCast && T < 0.6f)
		{
			DrawSprite(Art(TEXT("fx_glow")), Tip, FVector2D(30.f, 30.f) * K * (1.f - T), FVector2D(0.5f, 0.5f), false, 0.f, ArmRgb(255, 190, 110, 0.9f), SE_BLEND_Additive);
		}
		DrawArmBones(View, Near, Hand, false);
	}

	const int32 Sharpen = FMath::Max(Game->GetWeaponPlus(Model), Game->GetItemLevelOf(TBData::Sharpen) / 2);
	if (Sharpen >= 3)
	{
		// ulepszona broń świeci: niebiesko, fioletowo, a na koniec złotym ogniem
		const FLinearColor Aura = Sharpen >= 9 ? ArmRgb(255, 200, 60) : (Sharpen >= 6 ? ArmRgb(200, 90, 255) : ArmRgb(90, 180, 255));
		for (int32 Index = 0; Index < (Sharpen >= 9 ? 6 : 4); ++Index)
		{
			const float Phase = FMath::Frac(Time * 1.3f + Index * 0.23f);
			const FVector2D Spot = FMath::Lerp(Hand, Tip, 0.35f + 0.65f * (Index / 5.f)) + FVector2D(0.f, -Phase * 30.f * Scale);
			DrawSprite(Art(TEXT("fx_glow")), Spot, FVector2D(26.f, 26.f) * (1.f - Phase * 0.5f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(Aura.R, Aura.G, Aura.B, 0.9f * (1.f - Phase)), SE_BLEND_Additive);
		}
		DrawSprite(Art(TEXT("fx_glow")), (Hand + Tip) * 0.5f, FVector2D(Reach * 1.4f, 16.f) * K, FVector2D(0.5f, 0.5f), false, Angle * Side, FLinearColor(Aura.R, Aura.G, Aura.B, 0.25f + 0.1f * FMath::Sin(Time * 6.f)), SE_BLEND_Additive);
	}
	if (Game->GetPoisonBladesTime() > 0.f)
	{
		DrawSprite(Art(TEXT("fx_glow")), Tip, FVector2D(70.f, 70.f) * (0.85f + 0.15f * FMath::Sin(Time * 9.f)) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, ArmRgb(120, 255, 90, 0.6f), SE_BLEND_Additive);
	}
	if (View.Charge > 0.f)
	{
		const bool bFull = View.Charge >= 1.f;
		const float Pulse = bFull ? 0.8f + 0.2f * FMath::Sin(Time * 18.f) : 1.f;
		DrawSprite(Art(TEXT("fx_glow")), Tip, FVector2D(60.f + 110.f * View.Charge, 60.f + 110.f * View.Charge) * Pulse * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
			bFull ? ArmRgb(255, 210, 90, 0.9f) : ArmRgb(110, 190, 255, 0.5f + 0.4f * View.Charge), SE_BLEND_Additive);
	}
}

void ATBHUD::DrawAmmoGlow(uint8 Ammo, const FVector2D& Pos, float Alpha)
{
	FLinearColor Color;
	switch (Ammo)
	{
	case TBData::AmmoGold: Color = ArmRgb(255, 210, 90, 0.7f * Alpha); break;
	case TBData::AmmoFire: Color = ArmRgb(255, 120, 40, Alpha); break;
	case TBData::AmmoIce: Color = ArmRgb(120, 220, 255, Alpha); break;
	case TBData::AmmoBlast: Color = ArmRgb(255, 70, 60, (0.6f + 0.4f * FMath::Sin(Time * 20.f)) * Alpha); break;
	case TBData::AmmoVenom: Color = ArmRgb(120, 240, 90, Alpha); break;
	case TBData::AmmoBounce: Color = ArmRgb(120, 240, 230, 0.8f * Alpha); break;
	default: return;
	}
	DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(52.f, 52.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Color, SE_BLEND_Additive);
}

void ATBHUD::DrawBlockBlades(const FVector2D& Feet, const FVector2D& BodySize, bool bRight, const FLinearColor& Tint)
{
	// parowanie dwiema broniami: ostrza skrzyżowane przed twarzą
	FTBArmView View;
	View.Feet = Feet;
	View.BodySize = BodySize;
	View.bRight = bRight;
	View.Tint = Tint;
	const float Side = bRight ? 1.f : -1.f;
	const FVector2D Low = Feet + FVector2D(Side * 52.f * BodySize.X / 256.f, -84.f * BodySize.Y / 256.f);
	DrawHeld(View, TBData::OffhandArm(EquippedLook(TBData::OffHand)), Low + FVector2D(Side * 6.f * Scale, 0.f), -118.f, Tint);
	DrawHeld(View, TBData::WeaponModels[Game->GetHeldModel()].Arm, Low, -62.f, Tint);
}

// ------------------------------------------------------------------ nowe pułapki

void ATBHUD::DrawNewTrap(const FTBTrap& Trap, float Phi, float Top, float Facing)
{
	const float WalkR = Game->GetWalkRadius();
	const float Light = 0.5f + 0.5f * Facing;
	const FLinearColor Tone(Light, Light, Light, 1.f);
	const FVector2D Mid(0.5f, 0.5f);
	switch (Trap.Type)
	{
	case TBData::TrapSaw:
	{
		const float SawPhi = ATBTowerGame::AngleDelta(CameraAngle, ATBTowerGame::SawAngle(Trap));
		if (FMath::Cos(SawPhi) < 0.1f)
		{
			return;
		}
		// szczelina, po której jeździ ostrze
		constexpr int32 Parts = 8;
		for (int32 Part = 0; Part < Parts; ++Part)
		{
			const float A = Phi - Trap.Span + 2.f * Trap.Span * Part / Parts;
			const float B = Phi - Trap.Span + 2.f * Trap.Span * (Part + 1) / Parts;
			if (FMath::Cos(A) > 0.05f && FMath::Cos(B) > 0.05f)
			{
				DrawLineQuad(Project(WalkR, A, Top) + FVector2D(0.f, 3.f * Scale), Project(WalkR, B, Top) + FVector2D(0.f, 3.f * Scale), 7.f * Scale, ArmRgb(24, 16, 34));
			}
		}
		const FVector2D Pos = Project(WalkR, SawPhi, Top + 20.f);
		DrawSprite(Art(TEXT("trap_saw")), Pos, FVector2D(112.f, 112.f) * Scale, Mid, false, FMath::Fmod(Time * 620.f, 360.f), Tone);
		for (int32 Spark = 0; Spark < 3; ++Spark)
		{
			const float Fly = FMath::Frac(Time * 2.6f + Spark * 0.33f);
			DrawSprite(Art(TEXT("fx_glow")), Pos + FVector2D(-FMath::Cos(Trap.Timer) * (30.f + 70.f * Fly), -10.f - 50.f * Fly + 70.f * Fly * Fly) * Scale, FVector2D(16.f, 16.f) * Scale, Mid, false, 0.f, ArmRgb(255, 200, 90, 1.f - Fly), SE_BLEND_Additive);
		}
		break;
	}
	case TBData::TrapBoot:
	{
		const FVector2D Hook = Project(WalkR, Phi, Top + 262.f);
		const float Rad = FMath::DegreesToRadians(ATBTowerGame::BootSwing(Trap));
		const FVector2D Way(FMath::Sin(Rad), FMath::Cos(Rad));
		for (int32 Link = 0; Link < 11; ++Link)
		{
			DrawSprite(Art(TEXT("fx_blob")), Hook + Way * Link * 17.f * Scale, FVector2D(12.f, 12.f) * Scale, Mid, false, 0.f, Link % 2 ? ArmRgb(150, 160, 185) : ArmRgb(90, 96, 122));
		}
		const float Moving = FMath::Cos(Trap.Timer);
		DrawSprite(Art(TEXT("trap_boot")), Hook + Way * (ATBTowerGame::BootChain - 30.f) * Scale, FVector2D(176.f, 120.f) * Scale, FVector2D(Moving >= 0.f ? 0.38f : 0.62f, 0.05f), Moving < 0.f, -ATBTowerGame::BootSwing(Trap), Tone);
		break;
	}
	case TBData::TrapBear:
		DrawSprite(Art(Trap.Timer > 0.f ? TEXT("trap_bear_1") : TEXT("trap_bear_0")), Project(WalkR, Phi, Top), FVector2D(130.f * Facing + 20.f, 80.f) * Scale, FVector2D(0.5f, 0.93f), false, 0.f, Tone);
		break;
	case TBData::TrapCrusher:
	{
		const float Lift = ATBTowerGame::CrusherLift(Trap);
		const FVector2D Floor = Project(WalkR, Phi, Top);
		const FVector2D Pos = Project(WalkR, Phi, Top + 176.f * Lift);
		const FVector2D Roof = Project(WalkR, Phi, Top + 330.f);
		DrawSprite(Art(TEXT("fx_blob")), Floor, FVector2D(200.f, 34.f) * Scale, Mid, false, 0.f, FLinearColor(0.f, 0.f, 0.f, 0.25f + 0.35f * (1.f - Lift)));
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			DrawLineQuad(Roof + FVector2D(Side * 44.f * Scale, 0.f), Pos + FVector2D(Side * 44.f * Scale, -146.f * Scale), 9.f * Scale, ArmRgb(96, 104, 130));
		}
		DrawSprite(Art(TEXT("trap_crusher")), Pos + FVector2D(ATBTowerGame::TrapPhase(Trap) == 1 ? FMath::Sin(Time * 60.f) * 4.f * Scale : 0.f, 0.f), FVector2D(184.f, 156.f) * Scale, FVector2D(0.5f, 1.f), false, 0.f, Tone);
		if (ATBTowerGame::TrapPhase(Trap) == 1)
		{
			DrawSprite(Art(TEXT("fx_glow")), Floor, FVector2D(230.f, 46.f) * Scale, Mid, false, 0.f, ArmRgb(255, 60, 40, 0.5f), SE_BLEND_Additive);
		}
		break;
	}
	default:
		if (Trap.Timer <= 0.f)
		{
			DrawSprite(Art(TEXT("trap_banana")), Project(WalkR, Phi, Top), FVector2D(80.f, 44.f) * Scale, FVector2D(0.5f, 0.92f), false, 0.f, Tone);
		}
		break;
	}
}
