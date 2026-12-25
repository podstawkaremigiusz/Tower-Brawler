// Tower Brawler – drzewo klas (koło jak w diep.io), mistrz klas, skrzynia legendarna
// z losowaniem jak w CS, blackjack i kości, pasek czarów i granatów, warstwowy rycerz.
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
	FLinearColor ClsRgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}

	FLinearColor ClsGray(float Value, float Alpha = 1.f)
	{
		return FLinearColor(Value, Value, Value, Alpha);
	}

	// położenie klasy na kole: 14 miejsc na pierścieniach 2 i 3, klasy bazowe pośrodku swoich dzieci
	float ClsWheelSlot(int32 Class)
	{
		const TBData::FClassDef& Def = TBData::Classes[Class];
		if (Def.Tier == 3)
		{
			return ClsWheelSlot(Def.Parent);
		}
		if (Def.Tier == 2)
		{
			for (int32 Index = 0; Index < 14; ++Index)
			{
				if (TBData::RingOrder[Index] == Class)
				{
					return static_cast<float>(Index);
				}
			}
			return 0.f;
		}
		float Sum = 0.f;
		int32 Count = 0;
		for (int32 Index = 0; Index < 14; ++Index)
		{
			const TBData::FClassDef& Child = TBData::Classes[TBData::RingOrder[Index]];
			if (Child.Parent == Class && Child.Parent2 < 0)
			{
				Sum += Index;
				++Count;
			}
		}
		return Count > 0 ? Sum / Count : 0.f;
	}

	const TCHAR* const CardRanks[13] = {
		TEXT("A"), TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5"), TEXT("6"), TEXT("7"), TEXT("8"), TEXT("9"), TEXT("10"), TEXT("J"), TEXT("Q"), TEXT("K") };
	const TCHAR* const SuitArt[4] = { TEXT("suit_0"), TEXT("suit_1"), TEXT("suit_2"), TEXT("suit_3") };
}

// ------------------------------------------------------------------ rycerz z warstw

FString ATBHUD::KnightLayerName(const TCHAR* Frame, bool bCape) const
{
	const FString Name(Frame);
	if (!Game.IsValid() || !Name.StartsWith(TEXT("knight_")))
	{
		return Name;
	}
	const FString Suffix = Name.RightChop(7);
	if (bCape)
	{
		return FString::Printf(TEXT("kn_%s_cape"), *Suffix);
	}
	return Name;   // gotowa sylwetka (cień uniku)
}

FTBArt* ATBHUD::KnightArt(const TCHAR* Frame) const
{
	const FString Layered = KnightLayerName(Frame, false);
	FTBArt* Found = Art(*Layered);
	return Found ? Found : Art(Frame);
}

FLinearColor ATBHUD::ClassColor(int32 Class)
{
	const TBData::FClassDef& Def = TBData::Classes[FMath::Clamp(Class, 0, TBData::ClassCount - 1)];
	return ClsRgb(Def.R, Def.G, Def.B);
}

const TCHAR* ATBHUD::HeroIdleFrame(float Seconds)
{
	static const TCHAR* Frames[] = { TEXT("knight_idle_0"), TEXT("knight_idle_1"), TEXT("knight_idle_2"), TEXT("knight_idle_3") };
	return Frames[FMath::Abs(FMath::FloorToInt(Seconds / 0.3f)) % 4];
}

const TCHAR* ATBHUD::HeroRunFrame(float Cycle)
{
	static const TCHAR* Frames[] = {
		TEXT("knight_run_0"), TEXT("knight_run_1"), TEXT("knight_run_2"), TEXT("knight_run_3"), TEXT("knight_run_4"), TEXT("knight_run_5") };
	return Frames[FMath::Abs(FMath::FloorToInt(Cycle)) % 6];
}

FVector2D ATBHUD::HeroShoulder(const TCHAR* Frame)
{
	struct FHeroShoulder
	{
		const TCHAR* Name;
		float X;
		float Y;
	};
	static const FHeroShoulder Table[] = {
		{ TEXT("run_0"), 29.4f, -103.0f },
		{ TEXT("run_1"), 29.4f, -108.4f },
		{ TEXT("run_2"), 29.4f, -112.9f },
		{ TEXT("run_3"), 29.4f, -103.0f },
		{ TEXT("run_4"), 29.4f, -108.4f },
		{ TEXT("run_5"), 29.4f, -112.9f },
		{ TEXT("idle_0"), 20.8f, -108.1f },
		{ TEXT("idle_1"), 20.8f, -108.1f },
		{ TEXT("idle_2"), 20.8f, -109.2f },
		{ TEXT("idle_3"), 20.8f, -109.2f },
		{ TEXT("jump"), 24.4f, -121.2f },
		{ TEXT("fall"), 20.8f, -117.2f },
		{ TEXT("dash"), 38.1f, -105.2f },
		{ TEXT("hurt"), 10.0f, -109.2f },
		{ TEXT("land"), 23.7f, -99.2f },
		{ TEXT("skid"), 7.8f, -105.2f },
		{ TEXT("brace"), 10.7f, -96.1f }
	};
	const FString Name(Frame);
	for (const FHeroShoulder& Entry : Table)
	{
		if (Name == FString(TEXT("knight_")) + Entry.Name)
		{
			return FVector2D(Entry.X, Entry.Y);
		}
	}
	return FVector2D(21.f, -109.f);
}

void ATBHUD::DrawKnightLayers(const TCHAR* Frame, const FVector2D& Feet, const FVector2D& BodySize, bool bFlip, float Rotation, const FLinearColor& Tint, const TCHAR* Face)
{
	// tylne ramię w rękawie zbroi, tarcza (na plecach albo w bloku z przodu), ciało, buty, zbroja, hełm
	const FString Name(Frame);
	const FString Suffix = Name.StartsWith(TEXT("knight_")) ? Name.RightChop(7) : Name;
	FTBArt* Base = Art(*FString::Printf(TEXT("kx_%s"), *Suffix));
	if (!Base)
	{
		DrawSprite(KnightArt(Frame), Feet, BodySize, FVector2D(0.5f, 238.f / 256.f), bFlip, Rotation, Tint);
		return;
	}
	const FVector2D Pivot(0.5f, 238.f / 256.f);
	const bool bBlockFrame = Suffix.StartsWith(TEXT("block"));
	const int32 Boots = EquippedLook(TBData::Boots);
	const int32 Chest = EquippedLook(TBData::Chest);
	const int32 Helmet = EquippedLook(TBData::Helmet);
	const int32 Amulet = Game.IsValid() && Game->GetEquipped(TBData::Amulet).bValid ? FMath::Clamp(static_cast<int32>(Game->GetEquipped(TBData::Amulet).Rarity) + 1, 1, 4) : 0;
	static const int32 PlainOffhand[5] = { 1, 1, 0, 12, 0 };   // bez przedmiotu: skromny ekwipunek klasy, łotrzyk i strzelec mają puste ręce
	const int32 WornOffhand = EquippedLook(TBData::OffHand);
	const bool bBlade = TBData::OffhandKind(WornOffhand) == TBData::OffhandBlade;   // broń rysuje się w dłoni albo wisi za pasem
	const int32 ShieldLook = bBlade ? (bOwnBackArm || bBlockFrame ? 0 : 9) : WornOffhand > 0 ? WornOffhand : PlainOffhand[Game.IsValid() ? FMath::Clamp(Game->GetClassFamily(), 0, 4) : 0];
	// szalik i peleryna to szare grafiki barwione kolorem klasy
	const FLinearColor ClassTint = Game.IsValid() && Game->GetCurrentClass() > 0 ? ClassColor(Game->GetCurrentClass()) : ClsRgb(235, 60, 56);   // nowicjusz: czerwony
	const FLinearColor ScarfTint(ClassTint.R * Tint.R, ClassTint.G * Tint.G, ClassTint.B * Tint.B, Tint.A);
	const FString TailLayer = FString::Printf(TEXT("kn_%s_cape"), *Suffix);
	if (!bOwnCape && (Chest == 1 || Chest == 2 || Chest == 6 || Chest == 8 || Chest == 9))
	{
		DrawSprite(Art(*FString::Printf(TEXT("kp_%s"), *Suffix)), Feet, BodySize, Pivot, bFlip, Rotation, ScarfTint);
	}
	const FString ArmLayer = FString::Printf(TEXT("ka_%s_%d"), *Suffix, Chest);
	const FString ShieldLayer = FString::Printf(TEXT("ks_%s_%d"), *Suffix, ShieldLook);
	if (!bBlockFrame)
	{
		if (!bOwnBackArm)
		{
			DrawSprite(Art(*ArmLayer), Feet, BodySize, Pivot, bFlip, Rotation, Tint);
		}
		if (!Game.IsValid() || !Game->IsTwoHanded() || ShieldLook == 9 || TBData::OffhandKind(ShieldLook) == TBData::OffhandAmmo)
		{
			DrawSprite(Art(*ShieldLayer), Feet, BodySize, Pivot, bFlip, Rotation, Tint);
			DrawGearGlow(*ShieldLayer, TBData::OffHand, Feet, BodySize, bFlip, Rotation);
		}
	}
	if (!bOwnCape)
	{
		DrawSprite(Art(*TailLayer), Feet, BodySize, Pivot, bFlip, Rotation, ScarfTint);
	}
	DrawSprite(Base, Feet, BodySize, Pivot, bFlip, Rotation, Tint);
	if (Boots > 0)
	{
		const FString Layer = FString::Printf(TEXT("kb_%s_%d"), *Suffix, Boots);
		DrawSprite(Art(*Layer), Feet, BodySize, Pivot, bFlip, Rotation, Tint);
		DrawGearGlow(*Layer, TBData::Boots, Feet, BodySize, bFlip, Rotation);
	}
	if (Chest > 0)
	{
		const FString Layer = FString::Printf(TEXT("kc_%s_%d"), *Suffix, Chest);
		DrawSprite(Art(*Layer), Feet, BodySize, Pivot, bFlip, Rotation, Tint);
		DrawGearGlow(*Layer, TBData::Chest, Feet, BodySize, bFlip, Rotation);
	}
	DrawSprite(Art(*FString::Printf(TEXT("kw_%s"), *Suffix)), Feet, BodySize, Pivot, bFlip, Rotation, ScarfTint);
	if (Amulet > 0)
	{
		// amulet dynda na piersi i błyszczy tym mocniej, im jest rzadszy
		const FString Layer = FString::Printf(TEXT("km_%s_%d"), *Suffix, Amulet);
		DrawSprite(Art(*Layer), Feet, BodySize, Pivot, bFlip, Rotation, Tint);
		DrawGearGlow(*Layer, TBData::Amulet, Feet, BodySize, bFlip, Rotation);
	}
	if (Helmet <= 0)
	{
		DrawSprite(Art(*FString::Printf(TEXT("kh_%s_0"), *Suffix)), Feet, BodySize, Pivot, bFlip, Rotation, Tint);   // włosy
	}
	if (Helmet > 0)
	{
		const FString Layer = FString::Printf(TEXT("kh_%s_%d"), *Suffix, Helmet);
		DrawSprite(Art(*Layer), Feet, BodySize, Pivot, bFlip, Rotation, Tint);
		DrawGearGlow(*Layer, TBData::Helmet, Feet, BodySize, bFlip, Rotation);
	}
	if (Helmet <= 0 || Helmet == 4 || Helmet == 5 || Helmet == 7 || Helmet == 11 || Helmet == 12)
	{
		// twarz widoczna: mina, spojrzenie i mruganie (warstwa jest tylko dla części póz)
		const FString FaceKey = FMath::Fmod(RealTime, 3.4f) < 0.13f && (!Face || Face[0] != TCHAR('x')) ? FString(TEXT("b")) : FString(Face ? Face : TEXT(""));
		if (FaceKey.Len() > 0 && (Suffix.StartsWith(TEXT("idle")) || Suffix.StartsWith(TEXT("run")) || Suffix == TEXT("jump") || Suffix == TEXT("fall") || Suffix == TEXT("brace")
			|| (Suffix == TEXT("hurt") && FaceKey == TEXT("x"))))
		{
			DrawSprite(Art(*FString::Printf(TEXT("ke_%s_%s"), *Suffix, *FaceKey)), Feet, BodySize, Pivot, bFlip, Rotation, Tint);
		}
	}
	if (bBlockFrame)
	{
		DrawSprite(Art(*ArmLayer), Feet, BodySize, Pivot, bFlip, Rotation, Tint);
		DrawSprite(Art(*ShieldLayer), Feet, BodySize, Pivot, bFlip, Rotation, Tint);
		DrawGearGlow(*ShieldLayer, TBData::OffHand, Feet, BodySize, bFlip, Rotation);
	}
}

void ATBHUD::DrawGearGlow(const TCHAR* Layer, uint8 Slot, const FVector2D& Feet, const FVector2D& BodySize, bool bFlip, float Rotation)
{
	// im rzadszy przedmiot, tym mocniej świeci na postaci (legendarny jeszcze iskrzy)
	if (!Game.IsValid())
	{
		return;
	}
	const FTBItem& Item = Game->GetEquipped(Slot);
	if (!Item.bValid || Item.Rarity < TBData::Rare)
	{
		return;
	}
	const FLinearColor Color = RarityColor(Item.Rarity);
	const float Strength = Item.Rarity == TBData::Legendary ? 0.55f : (Item.Rarity == TBData::Epic ? 0.35f : 0.18f);
	const float Pulse = 0.6f + 0.4f * FMath::Sin(Time * 3.f + Slot);
	DrawSprite(Art(Layer), Feet, BodySize, FVector2D(0.5f, 238.f / 256.f), bFlip, Rotation, FLinearColor(Color.R, Color.G, Color.B, Strength * Pulse), SE_BLEND_Additive);
	if (Item.Rarity == TBData::Legendary)
	{
		const float SlotY = Slot == TBData::Helmet ? 0.78f : (Slot == TBData::Boots ? 0.1f : 0.45f);
		for (int32 Spark = 0; Spark < 3; ++Spark)
		{
			const float Phase = FMath::Frac(Time * 0.8f + Spark * 0.33f + Slot * 0.13f);
			const FVector2D Pos = Feet + FVector2D(FMath::Sin(Spark * 2.1f + Time) * BodySize.X * 0.22f, -BodySize.Y * (SlotY + Phase * 0.15f));
			DrawSprite(Art(TEXT("fx_glow")), Pos, FVector2D(18.f, 18.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(Color.R, Color.G, Color.B, 1.f - Phase), SE_BLEND_Additive);
		}
	}
}

int32 ATBHUD::EquippedLook(uint8 Slot) const
{
	if (!Game.IsValid())
	{
		return 0;
	}
	const FTBItem& Item = Game->GetEquipped(Slot);
	if (!Item.bValid)
	{
		return 0;
	}
	return FMath::Clamp(static_cast<int32>(Item.Look), 1, FMath::Max(1, TBData::LookCount(Slot)));
}

// ------------------------------------------------------------------ pomocnicze

void ATBHUD::DrawLineQuad(const FVector2D& A, const FVector2D& B, float Thickness, const FLinearColor& Color)
{
	const float Thick = bLowRes ? FMath::Max(1.2f, Thickness) : Thickness;
	const FVector2D Dir = (B - A).GetSafeNormal();
	const FVector2D Side(-Dir.Y * Thick * 0.5f, Dir.X * Thick * 0.5f);
	TArray<FCanvasUVTri> Tris;
	AddQuad(Tris, A + Side, B + Side, B - Side, A - Side, FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1), Color, Color, Color, Color);
	DrawTris(Art(TEXT("white")), Tris);
}

void ATBHUD::ClassTooltip(int32 Class)
{
	const TBData::FClassDef& Def = TBData::Classes[Class];
	Tooltip.bShow = true;
	Tooltip.Title = Def.Name;
	Tooltip.TitleColor = ClassColor(Class);
	Tooltip.Add(Def.Description, ClsGray(1.f));
	if (Def.Parent2 >= 0)
	{
		Tooltip.Add(FString::Printf(TEXT("HYBRYDA: %s + %s"), TBData::Classes[Def.Parent].Name, TBData::Classes[Def.Parent2].Name), ClsRgb(255, 200, 100));
	}
	const uint8 StatIds[3] = { Def.Stat1, Def.Stat2, Def.Stat3 };
	const float Values[3] = { Def.Value1, Def.Value2, Def.Value3 };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		if (StatIds[Index] < TBData::StatCount)
		{
			Tooltip.Add(StatLine(StatIds[Index], Values[Index]), ClsRgb(150, 240, 150));
		}
	}
	for (int32 Bit = 0; Bit < TBData::FlagCount; ++Bit)
	{
		if (Def.Flags & (1u << Bit))
		{
			Tooltip.Add(TBData::FlagNames[Bit], ClsRgb(255, 200, 100));
		}
	}
	if (Def.Tier == 1)
	{
		Tooltip.Add(FString::Printf(TEXT("STYL WALKI: %s"), TBData::ClassStyles[Class]), ClsRgb(255, 220, 140));
	}
	const TBData::FSpellDef& Spell = TBData::Spells[Def.Spell];
	Tooltip.Add(FString::Printf(TEXT("Daje umiejętność: %s - %s  (%.0f many, odnowienie %.0f s)"), Spell.Name, Spell.Description, Spell.ManaCost, Spell.Cooldown), ClsRgb(150, 200, 255));
	if (Def.Tier > 0)
	{
		Tooltip.Add(FString::Printf(TEXT("Dostępna od poziomu %d. Bonusy wszystkich klas z twojej drogi się sumują."), TBData::ClassLevel[Def.Tier]), ClsGray(0.75f));
	}
}

// ------------------------------------------------------------------ drzewo klas

void ATBHUD::DrawClassesMenu()
{
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("DRZEWO KLAS"), PX, PY, PW, PH, 1820.f, 1000.f);

	const float Radius = FMath::Min(PH * 0.42f, 420.f * Scale);
	const FVector2D Hub(PX + 60.f * Scale + Radius, PY + PH * 0.5f + 20.f * Scale);
	const float Rings[4] = { 0.f, Radius * 0.3f, Radius * 0.64f, Radius * 0.93f };
	auto NodePos = [&](int32 Class)
	{
		const TBData::FClassDef& Def = TBData::Classes[Class];
		if (Def.Tier == 0)
		{
			return Hub;
		}
		const float Angle = ClsWheelSlot(Class) * 2.f * PI / 14.f - PI * 0.5f;
		return Hub + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Rings[Def.Tier];
	};

	// pierścienie w tle
	for (int32 Tier = 1; Tier < 4; ++Tier)
	{
		DrawSprite(Art(TEXT("fx_ring")), Hub, FVector2D(Rings[Tier], Rings[Tier]) * 2.f, FVector2D(0.5f, 0.5f), false, 0.f, ClsRgb(150, 130, 220, 0.25f), SE_BLEND_Additive);
	}
	DrawSprite(Art(TEXT("fx_glow")), Hub, FVector2D(Radius, Radius) * 2.2f, FVector2D(0.5f, 0.5f), false, 0.f, ClsRgb(90, 80, 200, 0.25f), SE_BLEND_Additive);

	const TArray<int32> Options = Game->GetPromotionOptions();
	const int32 NextTier = Game->GetClassTier() + 1;
	const bool bLevelOk = NextTier <= 3 && Game->GetLevel() >= TBData::ClassLevel[NextTier];
	auto IsChosen = [&](int32 Class) { return Game->GetClassAtTier(TBData::Classes[Class].Tier) == Class; };

	// linie: każda klasa łączy się z rodzicem (hybrydy z dwoma)
	for (int32 Class = 1; Class < TBData::ClassCount; ++Class)
	{
		const TBData::FClassDef& Def = TBData::Classes[Class];
		const int32 Parents[2] = { Def.Tier == 1 ? 0 : Def.Parent, Def.Parent2 };
		for (int32 Parent : Parents)
		{
			if (Parent < 0)
			{
				continue;
			}
			const bool bPath = IsChosen(Class) && IsChosen(Parent);
			const bool bOpen = Options.Contains(Class) && IsChosen(Parent);
			const FLinearColor LineColor = bPath ? ClsRgb(255, 215, 90, 0.95f) : (bOpen ? ClsRgb(140, 255, 160, 0.5f + 0.3f * FMath::Sin(RealTime * 5.f)) : ClsRgb(120, 110, 170, 0.35f));
			DrawLineQuad(NodePos(Parent), NodePos(Class), (bPath ? 6.f : 3.f) * Scale, LineColor);
		}
	}

	// węzły
	int32 Hovered = -1;
	for (int32 Class = 0; Class < TBData::ClassCount; ++Class)
	{
		const TBData::FClassDef& Def = TBData::Classes[Class];
		const FVector2D P = NodePos(Class);
		const float NodeSize = (Def.Tier == 0 ? 110.f : (Def.Tier == 1 ? 96.f : (Def.Tier == 2 ? 72.f : 76.f))) * Scale;
		const bool bChosen = IsChosen(Class);
		const bool bOption = Options.Contains(Class);
		const bool bHover = IsMouseOver(P.X - NodeSize * 0.5f, P.Y - NodeSize * 0.5f, NodeSize, NodeSize);
		const FLinearColor Color = ClassColor(Class);
		if (bChosen || (bOption && bLevelOk))
		{
			const float Pulse = bChosen ? 1.f : 0.7f + 0.3f * FMath::Sin(RealTime * 5.f + Class);
			DrawSprite(Art(TEXT("fx_glow")), P, FVector2D(NodeSize, NodeSize) * 2.f * Pulse, FVector2D(0.5f, 0.5f), false, 0.f,
				bChosen ? ClsRgb(255, 210, 90, 0.7f) : FLinearColor(Color.R, Color.G, Color.B, 0.6f), SE_BLEND_Additive);
		}
		const float Dim = (bChosen || bOption) ? 1.f : 0.45f;
		DrawSprite(Art(TEXT("fx_blob")), P, FVector2D(NodeSize, NodeSize) * 1.08f, FVector2D(0.5f, 0.5f), false, 0.f,
			bChosen ? ClsRgb(255, 215, 90) : (bHover ? ClsGray(1.f) : ClsRgb(20, 16, 34)));
		DrawSprite(Art(TEXT("fx_blob")), P, FVector2D(NodeSize, NodeSize), FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(Color.R * 0.55f * Dim, Color.G * 0.55f * Dim, Color.B * 0.55f * Dim, 1.f));
		DrawSprite(Art(Def.Icon), P, FVector2D(NodeSize, NodeSize) * 0.72f, FVector2D(0.5f, 0.5f), false, 0.f, ClsGray(Dim));
		const float LabelScale = Def.Tier >= 2 ? 0.5f : 0.62f;
		DrawTextShadowed(Def.Name, P.X, P.Y + NodeSize * 0.52f, LabelScale, bChosen ? ClsRgb(255, 225, 130) : FLinearColor(Color.R, Color.G, Color.B, Dim), true);
		if (bOption && !bLevelOk && NextTier <= 3)
		{
			DrawTextShadowed(FString::Printf(TEXT("poz. %d"), TBData::ClassLevel[NextTier]), P.X, P.Y - NodeSize * 0.5f - TextHeight(0.5f), 0.5f, ClsRgb(255, 150, 120), true);
		}
		if (bOption)
		{
			Buttons.Add({ P - FVector2D(NodeSize, NodeSize) * 0.5f, P + FVector2D(NodeSize, NodeSize) * 0.5f, ETBUiAction::ClassPick, Class });
		}
		if (bHover)
		{
			Hovered = Class;
		}
	}
	if (Hovered >= 0)
	{
		ClassTooltip(Hovered);
	}

	// ---- prawa kolumna: twoja droga
	const float RX = Hub.X + Radius + 70.f * Scale;
	const float RW = PX + PW - 40.f * Scale - RX;
	float Y = PY + 100.f * Scale;
	DrawRectColor(RX, Y, RW, PH - 190.f * Scale, ClsRgb(30, 24, 54, 0.9f), ClsRgb(16, 12, 30, 0.9f));
	Y += 16.f * Scale;
	DrawTextShadowed(TEXT("TWOJA DROGA"), RX + RW * 0.5f, Y, 1.1f, ClsRgb(255, 220, 120), true);
	Y += TextHeight(1.1f) + 6.f * Scale;
	for (int32 Tier = 0; Tier < 4; ++Tier)
	{
		const int32 Class = Game->GetClassAtTier(Tier);
		if (Class < 0)
		{
			break;
		}
		DrawSprite(Art(TBData::Classes[Class].Icon), FVector2D(RX + 50.f * Scale, Y + 26.f * Scale), FVector2D(50.f, 50.f) * Scale, FVector2D(0.5f, 0.5f));
		DrawTextShadowed(TBData::Classes[Class].Name, RX + 90.f * Scale, Y + 6.f * Scale, 0.9f, ClassColor(Class), false);
		Y += 58.f * Scale;
	}
	if (Game->GetClassFamily() > 0)
	{
		Y += DrawWrapped(FString::Printf(TEXT("Styl walki: %s"), TBData::ClassStyles[Game->GetClassFamily()]), RX + RW * 0.5f, Y, RW - 40.f * Scale, 0.66f,
			ClsRgb(255, 220, 140)) + 6.f * Scale;
	}
	Y += 8.f * Scale;
	FString NextLine;
	if (NextTier > 3)
	{
		NextLine = TEXT("Masz już mistrzostwo! Mistrz klas na punkcie kontrolnym może zresetować drogę.");
	}
	else if (bLevelOk)
	{
		NextLine = TEXT("Możesz wybrać nową klasę - kliknij świecący węzeł na kole!");
	}
	else
	{
		NextLine = FString::Printf(TEXT("Następny wybór: poziom %d (masz %d) i pokonani bossowie: %d (masz %d)."), TBData::ClassLevel[NextTier], Game->GetLevel(), NextTier == 3 ? 6 : (NextTier == 2 ? 2 : 0), Game->GetBossesBeaten());
	}
	Y += DrawWrapped(NextLine, RX + RW * 0.5f, Y, RW - 40.f * Scale, 0.8f, bLevelOk ? ClsRgb(140, 255, 160, 0.7f + 0.3f * FMath::Sin(RealTime * 5.f)) : ClsRgb(220, 214, 240)) + 14.f * Scale;

	{
		// umiejętność, którą daje ta klasa
		const TBData::FSpellDef& Def = TBData::Spells[TBData::Classes[Game->GetCurrentClass()].Spell];
		DrawSprite(Art(Def.Icon), FVector2D(RX + 50.f * Scale, Y + 26.f * Scale), FVector2D(50.f, 50.f) * Scale, FVector2D(0.5f, 0.5f));
		DrawTextShadowed(Def.Name, RX + 90.f * Scale, Y, 0.85f, ClsRgb(150, 200, 255), false);
		DrawTextShadowed(TEXT("umiejętność klasy, resztę wybierasz pod J"), RX + 90.f * Scale, Y + TextHeight(0.85f), 0.6f, ClsRgb(190, 180, 220), false);
		Y += 64.f * Scale;
	}
	Y += 10.f * Scale;
	DrawWrapped(TEXT("Jak w diep.io: zaczynasz jako Nowicjusz, a z poziomem wybierasz kolejne klasy. Na 2. pierścieniu są specjalizacje i HYBRYDY dwóch klas bazowych "
		"(np. Rycerz + Mag = Paladyn). Mistrzostwo może wyrosnąć z każdej specjalizacji twojej klasy bazowej. Bonusy całej drogi się sumują, a każda klasa dokłada własną umiejętność."),
		RX + RW * 0.5f, Y, RW - 40.f * Scale, 0.62f, ClsRgb(200, 196, 220));
}

// ------------------------------------------------------------------ mistrz klas

void ATBHUD::DrawMasterMenu()
{
	const int32 Kind = Game->GetNearbyMasterKind();
	float PX, PY, PW, PH;
	DrawMenuPanel(TBData::MasterNames[Kind], PX, PY, PW, PH, 1400.f, 840.f);
	DrawSprite(Art(TEXT("fx_coin")), FVector2D(PX + 60.f * Scale, PY + 50.f * Scale), FVector2D(44.f, 44.f) * Scale, FVector2D(0.5f, 0.5f));
	DrawTextShadowed(FString::Printf(TEXT("%d złota"), Game->GetGold()), PX + 92.f * Scale, PY + 30.f * Scale, 1.3f, ClsRgb(255, 210, 80), false);

	const FLinearColor KindColor = ClassColor(Kind + 1);
	const FVector2D Portrait(PX + 260.f * Scale, PY + PH - 120.f * Scale);
	DrawSprite(Art(TEXT("fx_glow")), Portrait - FVector2D(0.f, 250.f * Scale), FVector2D(600.f, 600.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f,
		FLinearColor(KindColor.R, KindColor.G, KindColor.B, 0.35f), SE_BLEND_Additive);
	const FString Frame = FString::Printf(TEXT("%s_%d"), TBData::MasterArt[Kind], FMath::Fmod(RealTime, 1.4f) < 0.7f ? 0 : 1);
	DrawSprite(Art(*Frame), Portrait, FVector2D(480.f, 480.f) * Scale, FVector2D(0.5f, 245.f / 256.f));

	const float RX = PX + 540.f * Scale;
	const float RW = PX + PW - 50.f * Scale - RX;
	float Y = PY + 110.f * Scale;
	Y += DrawWrapped(TEXT("\"Każdy wojownik może stać się kimś innym. Za odpowiednią cenę rozplątuję drogi klas i oddaję wydane punkty umiejętności.\""),
		RX + RW * 0.5f, Y, RW, 0.85f, ClsRgb(230, 220, 255)) + 20.f * Scale;

	const int32 Current = Game->GetCurrentClass();
	DrawTextShadowed(FString::Printf(TEXT("Twoja klasa: %s"), TBData::Classes[Current].Name), RX, Y, 1.f, ClassColor(Current), false);
	Y += TextHeight(1.f) + 16.f * Scale;

	const float BH = (46.f + 12.f * TextMul) * Scale;
	if (Game->CanPromote())
	{
		MenuButton(TEXT("WYBIERZ NOWĄ KLASĘ!"), RX, Y, RW, BH, ETBUiAction::MasterAction, 2, ClsRgb(60, 170, 90));
	}
	else
	{
		MenuButton(TEXT("DRZEWO KLAS (C)"), RX, Y, RW, BH, ETBUiAction::MasterAction, 2, ClsRgb(80, 90, 170));
	}
	Y += BH + 14.f * Scale;
	const int32 ResetCost = Game->GetClassResetCost();
	const bool bResetHover = MenuButton(FString::Printf(TEXT("ZMIEŃ DROGĘ KLASY  -  %d zł"), ResetCost), RX, Y, RW, BH, ETBUiAction::MasterAction, 0,
		Game->GetGold() >= ResetCost ? ClsRgb(150, 100, 200) : ClsRgb(120, 60, 60), Game->GetClassTier() > 0);
	if (bResetHover)
	{
		Tooltip.bShow = true;
		Tooltip.Title = TEXT("Zmiana drogi klasy");
		Tooltip.TitleColor = ClsRgb(220, 170, 255);
		Tooltip.Add(TEXT("Wracasz do Nowicjusza i od razu wybierasz klasy od nowa - tyle, na ile pozwala twój poziom."), ClsGray(1.f));
		Tooltip.Add(TEXT("Tak spróbujesz innej hybrydy albo zbudujesz nowe combo, np. Łotrzyk -> Czarnoksiężnik zamiast Zabójcy."), ClsRgb(170, 220, 255));
	}
	Y += BH + 14.f * Scale;
	const int32 RespecCost = Game->GetRespecCost();
	const bool bRespecHover = MenuButton(FString::Printf(TEXT("ZWROT PUNKTÓW UMIEJĘTNOŚCI  -  %d zł"), RespecCost), RX, Y, RW, BH, ETBUiAction::MasterAction, 1,
		Game->GetGold() >= RespecCost ? ClsRgb(160, 120, 40) : ClsRgb(120, 60, 60));
	if (bRespecHover)
	{
		Tooltip.bShow = true;
		Tooltip.Title = TEXT("Zwrot punktów");
		Tooltip.TitleColor = ClsRgb(255, 210, 100);
		Tooltip.Add(TEXT("Zapominasz wszystkie umiejętności z drzewka (T) i odzyskujesz wszystkie punkty."), ClsGray(1.f));
	}
	Y += BH + 24.f * Scale;
	DrawWrapped(TEXT("Mistrzowie zmieniają się co punkt kontrolny: Mistrz Rycerzy, Mistrz Łotrów, Arcymag i Mistrz Łowów - każdy w innym stroju, każdy przyjmie cię tak samo."),
		RX + RW * 0.5f, Y, RW, 0.65f, ClsRgb(190, 180, 220));
}

// ------------------------------------------------------------------ skrzynia legendarna

void ATBHUD::DrawCaseMenu()
{
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("SKRZYNIA LEGENDARNA"), PX, PY, PW, PH, 1760.f, 780.f);
	const TArray<FTBItem>& Items = Game->GetCaseItems();
	if (!Items.IsValidIndex(Game->GetCaseWinIndex()))
	{
		return;
	}
	const float Cell = 170.f * Scale;
	const float Gap = 10.f * Scale;
	const float Step = Cell + Gap;
	const float StripL = PX + 50.f * Scale;
	const float StripR = PX + PW - 50.f * Scale;
	const float Mid = (StripL + StripR) * 0.5f;
	const float StripY = PY + 150.f * Scale;

	const float Elapsed = RealTime - static_cast<float>(Game->GetCaseStart());
	const float T = FMath::Clamp(Elapsed / ATBTowerGame::CaseSpinTime, 0.f, 1.f);
	const float Ease = 1.f - FMath::Pow(1.f - T, 4.f);
	const float Target = Game->GetCaseWinIndex() * Step + Cell * 0.5f + Game->GetCaseJitter() * Cell;
	const float Offset = Target * Ease;
	const bool bSpinning = Game->IsCaseSpinning();

	// tyknięcie przy każdym przedmiocie pod wskaźnikiem
	const int32 CellUnder = FMath::FloorToInt(Offset / Step);
	if (bSpinning && CellUnder != LastCaseCell)
	{
		LastCaseCell = CellUnder;
		PlayUiSound(TEXT("roulette_tick"));
	}

	DrawRectColor(StripL - 6.f * Scale, StripY - 10.f * Scale, StripR - StripL + 12.f * Scale, Cell + 20.f * Scale, ClsRgb(10, 6, 20, 0.95f), ClsRgb(22, 14, 40, 0.95f));
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const float X = Mid - Offset + Index * Step;
		const float CellMid = X + Cell * 0.5f;
		if (X + Cell < StripL || X > StripR)
		{
			continue;
		}
		const float Edge = FMath::Clamp(FMath::Min(CellMid - StripL, StripR - CellMid) / (Cell * 1.2f), 0.f, 1.f);
		if (Edge <= 0.02f)
		{
			continue;
		}
		const FTBItem& Item = Items[Index];
		const FLinearColor Color = RarityColor(Item.Rarity);
		const bool bWinner = !bSpinning && Index == Game->GetCaseWinIndex();
		if (bWinner)
		{
			DrawSprite(Art(TEXT("fx_glow")), FVector2D(CellMid, StripY + Cell * 0.5f), FVector2D(Cell, Cell) * (2.2f + 0.15f * FMath::Sin(RealTime * 5.f)), FVector2D(0.5f, 0.5f),
				false, 0.f, FLinearColor(Color.R, Color.G, Color.B, 0.8f), SE_BLEND_Additive);
		}
		DrawRectColor(X, StripY, Cell, Cell, FLinearColor(Color.R * 0.3f, Color.G * 0.3f, Color.B * 0.3f, Edge), ClsRgb(14, 10, 26, Edge));
		DrawRectColor(X, StripY + Cell - 12.f * Scale, Cell, 12.f * Scale, FLinearColor(Color.R, Color.G, Color.B, Edge), FLinearColor(Color.R * 0.6f, Color.G * 0.6f, Color.B * 0.6f, Edge));
		DrawSprite(Art(*ItemIconName(Item)), FVector2D(CellMid, StripY + Cell * 0.45f), FVector2D(Cell, Cell) * 0.7f, FVector2D(0.5f, 0.5f), false, 0.f, ClsGray(1.f, Edge));
		DrawFrame(X, StripY, Cell, Cell, (bWinner ? 4.f : 2.f) * Scale, FLinearColor(Color.R, Color.G, Color.B, Edge));
	}
	// wskaźnik pośrodku
	DrawRectColor(Mid - 2.f * Scale, StripY - 22.f * Scale, 4.f * Scale, Cell + 44.f * Scale, ClsRgb(255, 215, 90), ClsRgb(255, 150, 40));
	DrawSprite(Art(TEXT("ui_pointer")), FVector2D(Mid, StripY - 14.f * Scale), FVector2D(50.f, 50.f) * Scale, FVector2D(0.5f, 0.6f));
	DrawSprite(Art(TEXT("ui_pointer")), FVector2D(Mid, StripY + Cell + 14.f * Scale), FVector2D(50.f, 50.f) * Scale, FVector2D(0.5f, 0.6f), false, 180.f);

	float Y = StripY + Cell + 50.f * Scale;
	if (bSpinning)
	{
		DrawTextShadowed(TEXT("Losowanie..."), Mid, Y, 1.6f, ClsRgb(255, 230, 150, 0.7f + 0.3f * FMath::Sin(RealTime * 8.f)), true);
		DrawTextShadowed(TEXT("Szansa: rzadki 50%, epicki 35%, LEGENDARNY 15%"), Mid, Y + TextHeight(1.6f) + 6.f * Scale, 0.8f, ClsRgb(190, 180, 220), true);
		return;
	}
	const FTBItem& Won = Items[Game->GetCaseWinIndex()];
	const FLinearColor WonColor = RarityColor(Won.Rarity);
	DrawTextShadowed(FString::Printf(TEXT("%s"), TBData::RarityNames[Won.Rarity]), Mid, Y, 0.9f, WonColor, true);
	Y += TextHeight(0.9f);
	DrawTextShadowed(Won.Name, Mid, Y, Won.Rarity == TBData::Legendary ? 2.f : 1.6f, WonColor, true);
	Y += TextHeight(Won.Rarity == TBData::Legendary ? 2.f : 1.6f) + 4.f * Scale;
	FString StatsText;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		if (Won.StatIds[Index] < TBData::StatCount)
		{
			StatsText += (StatsText.IsEmpty() ? FString() : FString(TEXT("   "))) + StatLine(Won.StatIds[Index], Won.StatValues[Index]);
		}
	}
	if (Won.Legendary >= 0)
	{
		StatsText += TEXT("   + moc legendy");
	}
	if (!StatsText.IsEmpty())
	{
		DrawTextShadowed(StatsText, Mid, Y, 0.8f, ClsRgb(150, 240, 150), true);
		Y += TextHeight(0.8f);
	}
	const float BW = 360.f * Scale;
	const float BH = (48.f + 12.f * TextMul) * Scale;
	MenuButton(TEXT("ODBIERZ"), Mid - BW * 0.5f, PY + PH - BH - 60.f * Scale, BW, BH, ETBUiAction::CaseClaim, 0, ClsRgb(70, 170, 80));
}

// ------------------------------------------------------------------ hazard: wspólne żetony

float ATBHUD::DrawStakeChips(float X, float Y, float W, bool bEnabled)
{
	DrawTextShadowed(FString::Printf(TEXT("Stawka: %d zł"), FMath::Min(Game->GetRouletteStake(), FMath::Max(Game->GetGold(), 0))), X, Y, 1.1f, ClsRgb(255, 215, 90), false);
	Y += TextHeight(1.1f) + 8.f * Scale;
	const int32 Chips[] = { 10, 25, 50, 100, 250, 500 };
	const float ChipW = (W - 5.f * 10.f * Scale) / 6.f;
	const float ChipH = (38.f + 10.f * TextMul) * Scale;
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const bool bActive = Game->GetRouletteStake() == Chips[Index];
		MenuButton(FString::FromInt(Chips[Index]), X + Index * (ChipW + 10.f * Scale), Y, ChipW, ChipH, ETBUiAction::RouletteStake, Chips[Index],
			bActive ? ClsRgb(220, 170, 50) : ClsRgb(110, 80, 40), bEnabled);
	}
	Y += ChipH + 10.f * Scale;
	MenuButton(TEXT("POŁOWA"), X, Y, (W - 10.f * Scale) * 0.5f, ChipH, ETBUiAction::RouletteStake, -1, ClsRgb(110, 80, 40), bEnabled);
	MenuButton(TEXT("WSZYSTKO!"), X + (W + 10.f * Scale) * 0.5f, Y, (W - 10.f * Scale) * 0.5f, ChipH, ETBUiAction::RouletteStake, -2, ClsRgb(170, 50, 40), bEnabled);
	return Y + ChipH + 24.f * Scale;
}

bool ATBHUD::IsGambling() const
{
	return Game->IsRouletteSpinning() || Game->IsDiceRolling() || Game->IsGameRunning() || Game->GetBJState() == 1 || Game->GetBJState() == 2;
}

void ATBHUD::DrawGambleTabs(float PX, float PY, float PW)
{
	const TCHAR* Names[6] = { TEXT("RULETKA"), TEXT("BLACKJACK"), TEXT("KOŚCI"), TEXT("KUBKI"), TEXT("KROWA"), TEXT("ŚLIMAKI") };
	const float TabW = 262.f * Scale;
	const float TabH = (40.f + 10.f * TextMul) * Scale;
	const float Start = PX + (PW - 6.f * TabW - 5.f * 14.f * Scale) * 0.5f;
	for (int32 Tab = 0; Tab < 6; ++Tab)
	{
		MenuButton(Names[Tab], Start + Tab * (TabW + 14.f * Scale), PY + 86.f * Scale, TabW, TabH, ETBUiAction::GambleTab, Tab,
			GambleTab == Tab ? ClsRgb(200, 150, 50) : ClsRgb(70, 56, 110), GambleTab == Tab || !IsGambling());
	}
}

// ------------------------------------------------------------------ blackjack

void ATBHUD::DrawCard(int32 Card, const FVector2D& Pos, float CardH, bool bBack, float WidthScale)
{
	const float CardW = CardH * 120.f / 168.f;
	const FVector2D CardSize(CardW * FMath::Max(0.02f, WidthScale), CardH);
	DrawSprite(Art(TEXT("fx_blob")), Pos + FVector2D(6.f, 10.f) * Scale, CardSize * 1.05f, FVector2D(0.5f, 0.5f), false, 0.f, FLinearColor(0.f, 0.f, 0.f, 0.35f));
	if (bBack)
	{
		DrawSprite(Art(TEXT("ui_card_back")), Pos, CardSize, FVector2D(0.5f, 0.5f));
		return;
	}
	DrawSprite(Art(TEXT("ui_card")), Pos, CardSize, FVector2D(0.5f, 0.5f));
	if (WidthScale < 0.35f)
	{
		return;
	}
	const int32 Suit = FMath::Clamp(Card / 13, 0, 3);
	const int32 Rank = Card % 13;
	const bool bRed = Suit == 1 || Suit == 2;
	const FLinearColor Ink = bRed ? ClsRgb(200, 30, 40) : ClsRgb(25, 22, 34);
	const float Half = CardSize.X * 0.5f;
	DrawPixelText(CardRanks[Rank], Pos.X - Half + 10.f * Scale, Pos.Y - CardH * 0.5f + 6.f * Scale, 0.8f * Scale * TextMul, Ink, false);
	DrawSprite(Art(SuitArt[Suit]), FVector2D(Pos.X - Half + 22.f * Scale, Pos.Y - CardH * 0.5f + 20.f * Scale + TextHeight(0.8f)), FVector2D(26.f, 26.f) * Scale,
		FVector2D(0.5f, 0.5f));
	DrawSprite(Art(SuitArt[Suit]), Pos + FVector2D(0.f, 10.f * Scale), FVector2D(CardSize.X * 0.55f, CardSize.X * 0.55f), FVector2D(0.5f, 0.5f));
	if (Rank >= 10)
	{
		DrawPixelText(CardRanks[Rank], Pos.X - 16.f * Scale, Pos.Y - CardH * 0.32f, 1.3f * Scale * TextMul, Ink, false);
	}
}

void ATBHUD::DrawBlackjackTab(float PX, float PY, float PW, float PH)
{
	const uint8 State = Game->GetBJState();
	const float TableW = PW - 700.f * Scale;
	const float TableX = PX + 40.f * Scale;
	const float TableY = PY + 110.f * Scale;
	const float TableH = PH - 200.f * Scale;
	DrawRectColor(TableX, TableY, TableW, TableH, ClsRgb(20, 90, 50, 0.95f), ClsRgb(10, 50, 28, 0.95f));
	DrawFrame(TableX, TableY, TableW, TableH, 6.f * Scale, ClsRgb(120, 70, 30));
	DrawTextShadowed(TEXT("Krupier dobiera do 17   •   Blackjack płaci x2,5"), TableX + TableW * 0.5f, TableY + TableH * 0.5f - TextHeight(0.7f) * 0.5f, 0.7f,
		ClsRgb(200, 240, 200, 0.5f), true);

	const float CardH = FMath::Min(220.f * Scale, TableH * 0.36f);
	const FVector2D Deck(TableX + TableW - 110.f * Scale, TableY + 40.f * Scale + CardH * 0.5f);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		DrawCard(0, Deck - FVector2D(Index * 3.f, Index * 3.f) * Scale, CardH, true, 1.f);
	}

	int32 Landed = 0;
	double LastCard = 0.0;
	auto DrawHand = [&](const TArray<int32>& Hand, const TArray<double>& Times, float RowY, bool bDealer)
	{
		int32 Shown = 0;
		for (int32 Index = 0; Index < Hand.Num() && Index < Times.Num(); ++Index)
		{
			LastCard = FMath::Max(LastCard, Times[Index]);
			const float Age = RealTime - static_cast<float>(Times[Index]);
			if (Age < 0.f)
			{
				continue;
			}
			const float Slide = FMath::Clamp(Age / 0.32f, 0.f, 1.f);
			const float SlideEase = 1.f - (1.f - Slide) * (1.f - Slide);
			const FVector2D Slot(TableX + 140.f * Scale + Index * CardH * 0.55f, RowY);
			const FVector2D Pos = FMath::Lerp(Deck, Slot, SlideEase);
			const bool bCardHidden = bDealer && Index == 1 && State == 1;
			const float Flip = FMath::Clamp((Age - 0.32f) / 0.16f, 0.f, 1.f);
			const bool bFace = !bCardHidden && Flip > 0.5f;
			const float Width = bCardHidden ? 1.f : FMath::Abs(1.f - 2.f * Flip);
			DrawCard(Hand[Index], Pos, CardH, !bFace, Width);
			if (Slide >= 1.f)
			{
				++Landed;
				if (!bCardHidden)
				{
					++Shown;
				}
			}
		}
		return Shown;
	};
	const float DealerY = TableY + 60.f * Scale + CardH * 0.5f;
	const float PlayerY = TableY + TableH - 60.f * Scale - CardH * 0.5f;
	const int32 DealerShown = DrawHand(Game->GetBJDealer(), Game->GetBJDealerTimes(), DealerY, true);
	const int32 PlayerShown = DrawHand(Game->GetBJPlayer(), Game->GetBJPlayerTimes(), PlayerY, false);
	if (Landed != LastBJLanded)
	{
		if (Landed > LastBJLanded)
		{
			PlayUiSound(TEXT("card"));
		}
		LastBJLanded = Landed;
	}
	const bool bAnimating = RealTime < static_cast<float>(LastCard) + 0.55f;
	if (Game->GetBJDealer().Num() > 0)
	{
		const int32 DealerValue = ATBTowerGame::HandValue(Game->GetBJDealer(), DealerShown);
		DrawTextShadowed(FString::Printf(TEXT("Krupier: %d"), DealerValue), TableX + 30.f * Scale, TableY + 14.f * Scale, 0.85f, ClsGray(1.f), false);
		const int32 PlayerValue = ATBTowerGame::HandValue(Game->GetBJPlayer(), PlayerShown);
		DrawTextShadowed(FString::Printf(TEXT("Ty: %d"), PlayerValue), TableX + 30.f * Scale, TableY + TableH - TextHeight(0.85f) - 14.f * Scale, 0.85f,
			PlayerValue > 21 ? ClsRgb(255, 120, 110) : ClsRgb(255, 230, 150), false);
	}
	if (State == 3 && !bAnimating)
	{
		const int32 Net = Game->GetBJNet();
		const FString Result = Net > 0 ? FString::Printf(TEXT("WYGRANA  +%d zł"), Net) : (Net == 0 ? FString(TEXT("REMIS")) : FString::Printf(TEXT("PRZEGRANA  %d zł"), Net));
		DrawTextShadowed(Result, TableX + TableW * 0.5f, TableY + TableH * 0.5f - TextHeight(1.6f) * 0.5f, 1.6f,
			Net > 0 ? ClsRgb(120, 255, 120) : (Net == 0 ? ClsRgb(230, 230, 230) : ClsRgb(255, 110, 100)), true);
	}

	// ---- prawa kolumna
	const float RX = TableX + TableW + 40.f * Scale;
	const float RW = PX + PW - 50.f * Scale - RX;
	float Y = PY + 110.f * Scale;
	const bool bBetting = State == 0 || (State == 3 && !bAnimating);
	Y = DrawStakeChips(RX, Y, RW, bBetting);
	const float BH = (46.f + 12.f * TextMul) * Scale;
	if (bBetting)
	{
		MenuButton(FString::Printf(TEXT("ROZDAJ  (%d zł)"), FMath::Min(Game->GetRouletteStake(), FMath::Max(Game->GetGold(), 0))), RX, Y, RW, BH, ETBUiAction::Blackjack, 0,
			ClsRgb(60, 160, 80), Game->GetGold() > 0);
		Y += BH + 12.f * Scale;
	}
	else if (State == 1 && !bAnimating)
	{
		MenuButton(TEXT("DOBIERZ"), RX, Y, (RW - 10.f * Scale) * 0.5f, BH, ETBUiAction::Blackjack, 1, ClsRgb(60, 130, 190));
		MenuButton(TEXT("STOP"), RX + (RW + 10.f * Scale) * 0.5f, Y, (RW - 10.f * Scale) * 0.5f, BH, ETBUiAction::Blackjack, 2, ClsRgb(170, 70, 60));
		Y += BH + 10.f * Scale;
		const bool bCanDouble = Game->GetBJPlayer().Num() == 2 && Game->GetGold() >= Game->GetBJStake();
		MenuButton(FString::Printf(TEXT("PODWÓJ  (+%d zł)"), Game->GetBJStake()), RX, Y, RW, BH, ETBUiAction::Blackjack, 3, ClsRgb(190, 140, 40), bCanDouble);
		Y += BH + 12.f * Scale;
	}
	else
	{
		DrawTextShadowed(TEXT("Rozdawanie..."), RX, Y, 1.1f, ClsRgb(255, 230, 150, 0.7f + 0.3f * FMath::Sin(RealTime * 8.f)), false);
		Y += TextHeight(1.1f) + 12.f * Scale;
	}
	DrawWrapped(TEXT("Zbliż się do 21, nie przekraczając. Figury = 10, as = 1 albo 11. DOBIERZ bierze kartę, STOP kończy twój ruch, PODWÓJ podwaja stawkę i daje jedną kartę. "
		"Wygrana x2, blackjack (as + dziesiątka) x2,5, remis zwraca stawkę."), RX + RW * 0.5f, Y + 10.f * Scale, RW, 0.66f, ClsRgb(200, 196, 220));
}

// ------------------------------------------------------------------ kości

void ATBHUD::DrawDie(int32 Face, const FVector2D& Pos, float DieSize, float Rotation)
{
	DrawSprite(Art(TEXT("fx_blob")), Pos + FVector2D(8.f, 14.f) * Scale, FVector2D(DieSize, DieSize * 0.5f), FVector2D(0.5f, 0.f), false, 0.f, FLinearColor(0.f, 0.f, 0.f, 0.4f));
	DrawSprite(Art(TEXT("ui_die")), Pos, FVector2D(DieSize, DieSize), FVector2D(0.5f, 0.5f), false, Rotation);
	static const int32 Pips[7][6][2] = {
		{}, { { 0, 0 } }, { { -1, -1 }, { 1, 1 } }, { { -1, -1 }, { 0, 0 }, { 1, 1 } }, { { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } },
		{ { -1, -1 }, { 1, -1 }, { 0, 0 }, { -1, 1 }, { 1, 1 } }, { { -1, -1 }, { 1, -1 }, { -1, 0 }, { 1, 0 }, { -1, 1 }, { 1, 1 } } };
	const int32 Count = FMath::Clamp(Face, 1, 6);
	const float Rad = FMath::DegreesToRadians(Rotation);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector2D Local(Pips[Count][Index][0] * DieSize * 0.26f, Pips[Count][Index][1] * DieSize * 0.26f);
		const FVector2D Rotated(Local.X * FMath::Cos(Rad) - Local.Y * FMath::Sin(Rad), Local.X * FMath::Sin(Rad) + Local.Y * FMath::Cos(Rad));
		DrawSprite(Art(TEXT("fx_blob")), Pos + Rotated, FVector2D(DieSize, DieSize) * 0.17f, FVector2D(0.5f, 0.5f), false, 0.f,
			Count == 1 ? ClsRgb(200, 30, 40) : ClsRgb(30, 26, 40));
	}
}

void ATBHUD::DrawDiceTab(float PX, float PY, float PW, float PH)
{
	const float TableW = PW - 700.f * Scale;
	const float TableX = PX + 40.f * Scale;
	const float TableY = PY + 110.f * Scale;
	const float TableH = PH - 200.f * Scale;
	DrawRectColor(TableX, TableY, TableW, TableH, ClsRgb(90, 30, 40, 0.95f), ClsRgb(50, 14, 22, 0.95f));
	DrawFrame(TableX, TableY, TableW, TableH, 6.f * Scale, ClsRgb(120, 70, 30));

	const bool bRolling = Game->IsDiceRolling();
	const float Age = RealTime - static_cast<float>(Game->GetDiceStart());
	const float T = FMath::Clamp(Age / ATBTowerGame::DiceRollTime, 0.f, 1.f);
	const bool bEverRolled = Game->GetDiceStart() > 0.0;
	const float DieSize = 190.f * Scale;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		FVector2D Pos(TableX + TableW * (Index == 0 ? 0.36f : 0.64f), TableY + TableH * 0.45f);
		int32 Face = bEverRolled ? Game->GetDie(Index) : (Index == 0 ? 6 : 1);
		float Rotation = Index == 0 ? -8.f : 10.f;
		if (bRolling)
		{
			// kostki skaczą po stole i kręcą się coraz wolniej
			const int32 Tick = FMath::FloorToInt(RealTime * (18.f - 14.f * T)) + Index * 3;
			Face = 1 + (Tick * 7 + Index * 5) % 6;
			Rotation = (1.f - T) * 900.f * (Index == 0 ? 1.f : -1.f) + Rotation;
			Pos.Y -= FMath::Abs(FMath::Sin(T * PI * 3.f)) * 120.f * (1.f - T) * Scale;
			Pos.X += (1.f - T) * (Index == 0 ? -160.f : 160.f) * Scale;
		}
		DrawDie(Face, Pos, DieSize, Rotation);
	}
	if (!bRolling && bEverRolled)
	{
		const int32 Sum = Game->GetDie(0) + Game->GetDie(1);
		const int32 Net = Game->GetDiceNet();
		DrawTextShadowed(FString::Printf(TEXT("%d + %d = %d"), Game->GetDie(0), Game->GetDie(1), Sum), TableX + TableW * 0.5f, TableY + TableH * 0.74f, 1.5f, ClsGray(1.f), true);
		DrawTextShadowed(Net > 0 ? FString::Printf(TEXT("WYGRANA  +%d zł"), Net) : FString::Printf(TEXT("PRZEGRANA  %d zł"), Net), TableX + TableW * 0.5f,
			TableY + TableH * 0.74f + TextHeight(1.5f), 1.3f, Net > 0 ? ClsRgb(120, 255, 120) : ClsRgb(255, 110, 100), true);
	}

	const float RX = TableX + TableW + 40.f * Scale;
	const float RW = PX + PW - 50.f * Scale - RX;
	float Y = DrawStakeChips(RX, PY + 110.f * Scale, RW, !bRolling);
	DrawTextShadowed(TEXT("POSTAW NA SUMĘ OCZEK:"), RX, Y, 1.f, ClsRgb(255, 220, 120), false);
	Y += TextHeight(1.f) + 8.f * Scale;
	const TCHAR* Labels[3] = { TEXT("MAŁE  2-6   x2"), TEXT("SIÓDEMKA   x5"), TEXT("DUŻE  8-12   x2") };
	const FLinearColor Colors[3] = { ClsRgb(60, 110, 190), ClsRgb(190, 140, 40), ClsRgb(170, 60, 60) };
	const float BH = (46.f + 12.f * TextMul) * Scale;
	for (int32 Bet = 0; Bet < 3; ++Bet)
	{
		MenuButton(Labels[Bet], RX, Y, RW, BH, ETBUiAction::DiceBet, Bet, Colors[Bet], !bRolling && Game->GetGold() > 0);
		Y += BH + 10.f * Scale;
	}
	DrawWrapped(TEXT("Rzucasz dwiema kośćmi. Siódemka wypada najczęściej ze wszystkich sum, ale i tak tylko raz na sześć rzutów - dlatego płaci x5. Szczęściarz dostaje +25% wygranej."),
		RX + RW * 0.5f, Y + 10.f * Scale, RW, 0.66f, ClsRgb(200, 196, 220));
}

// ------------------------------------------------------------------ pasek czarów i granatów

void ATBHUD::DrawSpellBar(float LeftX, float Y, float Slot, float Gap)
{
	float X = LeftX;
	for (int32 Index = 0; Index < TBData::ActionSlots; ++Index)
	{
		const int32 Spell = Game->GetSkillInSlot(Index);
		DrawRectColor(X, Y, Slot, Slot, FLinearColor(0.03f, 0.02f, 0.1f, 0.85f), FLinearColor(0.05f, 0.08f, 0.2f, 0.9f));
		if (Spell >= 0)
		{
			const TBData::FSpellDef& Def = TBData::Spells[Spell];
			const bool bReady = Game->HasKey(TBData::KeyBlood) || Game->GetMana() >= Game->GetSkillCost(Spell);
			const float Cooldown = Game->GetSpellCooldown(Spell);
			const bool bNow = bReady && Cooldown <= 0.f;
			DrawFrame(X, Y, Slot, Slot, (bNow ? 3.f : 2.f) * Scale, bNow ? ClsRgb(255, 215, 100) : (bReady ? ClsRgb(110, 170, 255) : ClsRgb(150, 60, 70)));
			DrawSprite(Art(Def.Icon), FVector2D(X + Slot * 0.5f, Y + Slot * 0.5f), FVector2D(Slot, Slot) * 0.8f, FVector2D(0.5f, 0.5f), false, 0.f, ClsGray(bNow ? 1.f : 0.5f));
			if (Cooldown > 0.f)
			{
				const float Fill = Slot * FMath::Clamp(Cooldown / FMath::Max(0.1f, Game->GetCooldownMax(Spell)), 0.f, 1.f);
				DrawRectColor(X, Y + Slot - Fill, Slot, Fill, FLinearColor(0, 0, 0, 0.62f), FLinearColor(0, 0, 0, 0.62f));
				DrawTextShadowed(Cooldown >= 1.f ? FString::Printf(TEXT("%.0f"), FMath::CeilToFloat(Cooldown)) : FString::Printf(TEXT("%.1f"), Cooldown), X + Slot * 0.5f, Y + Slot * 0.27f, 1.05f, ClsGray(1.f), true);
			}
			if (IsMouseOver(X, Y, Slot, Slot))
			{
				AbilityTooltip(Spell);
			}
		}
		else
		{
			DrawFrame(X, Y, Slot, Slot, 2.f * Scale, ClsRgb(60, 56, 80));
			DrawTextShadowed(TEXT("J"), X + Slot * 0.5f, Y + Slot * 0.27f, 0.9f, ClsRgb(90, 84, 120), true);
		}
		DrawTextShadowed(TBData::ActionKeys[Index], X + 5.f * Scale, Y - 4.f * Scale, 0.75f, ClsGray(1.f), false);
		X += Slot + Gap;
	}
	if (Game->GetRhythm() > 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("RYTM x%d"), Game->GetRhythm()), LeftX + 3.f * (Slot + Gap), Y - 36.f * Scale, 0.8f, ClsRgb(255, 170, 90), true);
	}
}

void ATBHUD::DrawGrenadeBar(float LeftX, float Y, float Slot, float Gap)
{
	float X = LeftX;
	const TCHAR* GrenadeKeys[2] = { TEXT("G"), TEXT("V") };
	const TCHAR* GrenadeIcons[2] = { TEXT("icon_grenade"), TEXT("icon_icegrenade") };
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const int32 Count = Index == 0 ? Game->GetGrenades() : Game->GetIceGrenades();
		DrawRectColor(X, Y, Slot, Slot, FLinearColor(0.03f, 0.02f, 0.08f, 0.8f), FLinearColor(0.08f, 0.06f, 0.04f, 0.85f));
		DrawFrame(X, Y, Slot, Slot, 2.f * Scale, Count > 0 ? (Index == 0 ? ClsRgb(230, 150, 70) : ClsRgb(130, 210, 255)) : ClsRgb(80, 70, 100));
		DrawSprite(Art(GrenadeIcons[Index]), FVector2D(X + Slot * 0.5f, Y + Slot * 0.5f), FVector2D(Slot, Slot) * 0.7f, FVector2D(0.5f, 0.5f), false, 0.f, ClsGray(Count > 0 ? 1.f : 0.35f));
		DrawTextShadowed(GrenadeKeys[Index], X + 5.f * Scale, Y + 1.f * Scale, 0.6f, ClsGray(1.f), false);
		DrawTextShadowed(FString::Printf(TEXT("x%d"), Count), X + Slot - 13.f * Scale, Y + Slot - TextHeight(0.6f), 0.6f, ClsGray(1.f), true);
		if (IsMouseOver(X, Y, Slot, Slot))
		{
			Tooltip.bShow = true;
			Tooltip.Title = Index == 0 ? TEXT("Granat (G)") : TEXT("Granat lodowy (V)");
			Tooltip.TitleColor = ClsRgb(255, 200, 120);
			Tooltip.Add(Index == 0 ? TEXT("Rzut łukiem w stronę kursora. Odbija się od platform i po chwili wybucha.") : TEXT("Wybuch zamraża wrogów na 2,5 s - zamrożeni obrywają o 30% mocniej."),
				ClsGray(1.f));
			Tooltip.Add(TEXT("Dokupisz u sprzedawcy. Bombę bombiarza możesz odbić ciosem!"), ClsRgb(170, 220, 255));
		}
		X += Slot + Gap;
	}
}
