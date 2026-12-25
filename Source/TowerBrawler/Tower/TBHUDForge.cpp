// Tower Brawler – v23: zbrojownia z kuźnią, targowanie, zagadka o uwięzionych i pasek z bronią w ekwipunku.
#include "TBHUD.h"

#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace
{
	FLinearColor ForgeRgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}

	FLinearColor ForgeGray(float Value, float Alpha = 1.f)
	{
		return FLinearColor(Value, Value, Value, Alpha);
	}
}

// ------------------------------------------------------------------ zbrojmistrz: sklep i kuźnia

void ATBHUD::DrawWeaponShopMenu()
{
	float PX, PY, PW, PH;
	DrawMenuPanel(ForgeTab == 0 ? TEXT("ZBROJMISTRZ") : TEXT("KUŹNIA"), PX, PY, PW, PH, 1840.f, 1020.f);
	DrawGoldLine(PX, PY);
	const float TabH = 56.f * Scale;
	const float TabY = PY + 94.f * Scale;
	MenuButton(TEXT("SKLEP"), PX + PW * 0.5f - 420.f * Scale, TabY, 400.f * Scale, TabH, ETBUiAction::ForgeTab, 0, ForgeTab == 0 ? ForgeRgb(200, 140, 50) : ForgeRgb(70, 56, 110));
	MenuButton(TEXT("KUŹNIA"), PX + PW * 0.5f + 20.f * Scale, TabY, 400.f * Scale, TabH, ETBUiAction::ForgeTab, 1, ForgeTab == 1 ? ForgeRgb(220, 90, 50) : ForgeRgb(70, 56, 110));
	if (ForgeTab == 1)
	{
		DrawForge(PX, PY, PW, PH);
		return;
	}
	// grupy broni po lewej, karty po prawej
	const float SideW = 300.f * Scale;
	const float Top = TabY + TabH + 24.f * Scale;
	for (int32 Group = 0; Group < TBData::WeaponCount; ++Group)
	{
		MenuButton(TBData::WeaponGroupNames[Group], PX + 30.f * Scale, Top + Group * 78.f * Scale, SideW, 66.f * Scale, ETBUiAction::WeaponGroup, Group, WeaponGroupTab == Group ? ForgeRgb(200, 140, 50) : ForgeRgb(70, 56, 110));
	}
	DrawHaggleButton(5, PX + 30.f * Scale, PY + PH - 130.f * Scale, SideW, 66.f * Scale);
	const float GridX = PX + SideW + 60.f * Scale;
	const float GridW = PX + PW - 30.f * Scale - GridX;
	const float Gap = 14.f * Scale;
	const float CardW = (GridW - 2.f * Gap) / 3.f;
	const float CardH = FMath::Min(116.f * Scale, (PY + PH - 60.f * Scale - Top) / 6.f - Gap);
	int32 Place = 0;
	int32 Hovered = -1;
	for (int32 Model = 0; Model < TBData::WeaponModelCount; ++Model)
	{
		const TBData::FWeaponModel& Def = TBData::WeaponModels[Model];
		if (Def.Base != WeaponGroupTab)
		{
			continue;
		}
		const float X = GridX + (Place % 3) * (CardW + Gap);
		const float Y = Top + (Place / 3) * (CardH + Gap);
		++Place;
		const bool bOwned = Game->OwnsModel(Model);
		const bool bActive = Game->GetActiveModel(Def.Base) == Model;
		const FString Lock = bOwned ? FString() : Game->ModelLockReason(Model);
		const bool bClassLocked = Def.Family > 0 && Def.Family != Game->GetClassFamily();
		const bool bHover = IsMouseOver(X, Y, CardW, CardH);
		DrawRectColor(X, Y, CardW, CardH, bHover ? ForgeRgb(80, 64, 130) : (bActive ? ForgeRgb(76, 58, 38) : ForgeRgb(46, 36, 80)), ForgeRgb(28, 20, 50));
		DrawFrame(X, Y, CardW, CardH, (bActive ? 4.f : 2.f) * Scale, bActive ? ForgeRgb(255, 215, 90) : (Def.Family > 0 ? ClassColor(Def.Family) : ForgeRgb(110, 96, 160)));
		const float Icon = CardH - 14.f * Scale;
		DrawSprite(Art(Def.Icon), FVector2D(X + 8.f * Scale + Icon * 0.5f, Y + CardH * 0.5f), FVector2D(Icon, Icon), FVector2D(0.5f, 0.5f), false, 0.f, ForgeGray(Lock.IsEmpty() || bOwned ? 1.f : 0.45f));
		const float TX = X + Icon + 18.f * Scale;
		const float TW = CardW - Icon - 30.f * Scale;
		const int32 Plus = Game->GetWeaponPlus(Model);
		const FString Name = Plus > 0 ? FString::Printf(TEXT("%s +%d"), Def.Name, Plus) : FString(Def.Name);
		DrawTextShadowed(Name, TX, Y + 12.f * Scale, FitScale(Name, 0.78f, TW), bClassLocked ? ForgeGray(0.6f) : ForgeGray(1.f), false);
		FString State;
		FLinearColor StateColor = ForgeRgb(150, 240, 150);
		if (bActive)
		{
			State = TEXT("W RĘKU");
			StateColor = ForgeRgb(255, 215, 90);
		}
		else if (bOwned)
		{
			State = bClassLocked ? TEXT("nie dla twojej klasy") : TEXT("WYBIERZ");
		}
		else if (!Lock.IsEmpty())
		{
			State = Lock;
			StateColor = ForgeRgb(255, 140, 120);
		}
		else
		{
			const int32 Price = Game->GetModelPrice(Model);
			State = FString::Printf(TEXT("%d zł"), Price);
			StateColor = Game->GetGold() >= Price ? ForgeRgb(150, 240, 150) : ForgeRgb(255, 120, 110);
		}
		DrawTextShadowed(State, TX, Y + 16.f * Scale + TextHeight(0.78f), FitScale(State, 0.65f, TW), StateColor, false);
		Buttons.Add({ FVector2D(X, Y), FVector2D(X + CardW, Y + CardH), ETBUiAction::WeaponModel, Model });
		Hovered = bHover ? Model : Hovered;
	}
	if (Hovered >= 0)
	{
		ModelTooltip(Hovered);
	}
}

void ATBHUD::DrawForge(float PX, float PY, float PW, float PH)
{
	const int32 Model = Game->GetHeldModel();
	const TBData::FWeaponModel& Def = TBData::WeaponModels[Model];
	const int32 Plus = Game->GetWeaponPlus(Model);
	const FTBCheckpoint* Camp = Game->GetCamp();
	const float Top = PY + 174.f * Scale;
	const float Bottom = PY + PH - 60.f * Scale;
	DrawTextShadowed(FString::Printf(TEXT("Ruda: %d"), Game->GetOre()), PX + PW - 420.f * Scale, PY + 34.f * Scale, 1.f, ForgeRgb(190, 220, 255), false);
	DrawTextShadowed(FString::Printf(TEXT("Uderzeń młota: %d"), Camp ? Camp->ForgeUses : 0), PX + PW - 420.f * Scale, PY + 34.f * Scale + TextHeight(1.f), 0.7f, ForgeRgb(255, 190, 130), false);

	// kowadło: broń w środku, iskry przy uderzeniu
	const float LeftW = 640.f * Scale;
	const float LX = PX + 40.f * Scale;
	const FVector2D Anvil(LX + LeftW * 0.5f, Top + 170.f * Scale);
	DrawRectColor(LX, Top, LeftW, Bottom - Top, ForgeRgb(54, 28, 26, 0.95f), ForgeRgb(22, 12, 20, 0.95f));
	const float Heat = 0.45f + 0.15f * FMath::Sin(RealTime * 7.f);
	DrawSprite(Art(TEXT("fx_glow")), Anvil + FVector2D(0.f, 90.f * Scale), FVector2D(760.f, 420.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, ForgeRgb(255, 120, 40, Heat), SE_BLEND_Additive);
	DrawSprite(Art(TEXT("prop_anvil")), Anvil + FVector2D(0.f, 130.f * Scale), FVector2D(300.f, 180.f) * Scale, FVector2D(0.5f, 0.5f));
	const float Since = Game->GetForgeFlash();
	const float Hit = FMath::Clamp(1.f - Since / 0.5f, 0.f, 1.f);
	DrawSprite(Art(Def.Icon), Anvil + FVector2D(FMath::Sin(RealTime * 60.f) * Hit * 8.f * Scale, 10.f * Scale), FVector2D(200.f, 200.f) * (1.f + 0.2f * Hit) * Scale, FVector2D(0.5f, 0.5f));
	if (Hit > 0.f)
	{
		const FLinearColor Flash = Game->IsForgeSuccess() ? ForgeRgb(255, 220, 110, Hit) : ForgeRgb(120, 130, 160, Hit);
		DrawSprite(Art(TEXT("fx_glow")), Anvil, FVector2D(700.f, 700.f) * (1.2f - Hit * 0.4f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Flash, SE_BLEND_Additive);
		for (int32 Index = 0; Index < 14; ++Index)
		{
			const float A = Index * 0.45f + 0.3f;
			const FVector2D Spot = Anvil + FVector2D(FMath::Cos(A), -FMath::Abs(FMath::Sin(A))) * (60.f + 300.f * (1.f - Hit)) * Scale + FVector2D(0.f, 200.f * (1.f - Hit) * (1.f - Hit) * Scale);
			DrawRectColor(Spot.X, Spot.Y, 8.f * Scale, 8.f * Scale, Flash, Flash);
		}
	}
	float Y = Anvil.Y + 235.f * Scale;
	const FString Title = FString::Printf(TEXT("%s +%d"), Def.Name, Plus);
	DrawTextShadowed(Title, Anvil.X, Y, FitScale(Title, 1.2f, LeftW - 40.f * Scale), Plus >= 10 ? ForgeRgb(255, 170, 60) : (Plus >= 5 ? ForgeRgb(200, 140, 255) : ForgeRgb(255, 225, 150)), true);
	Y += TextHeight(1.2f);
	int32 CostGold = 0;
	int32 CostOre = 0;
	Game->GetForgeCost(Plus, CostGold, CostOre);
	if (Plus < TBData::MaxWeaponPlus)
	{
		DrawTextShadowed(FString::Printf(TEXT("+%d%% obrażeń  >  +%d%%"), Plus * 7, (Plus + 1) * 7), Anvil.X, Y, 0.75f, ForgeRgb(150, 240, 150), true);
		Y += TextHeight(0.75f);
		const int32 Chance = TBData::ForgeChance(Plus);
		DrawTextShadowed(FString::Printf(TEXT("Szansa: %d%%%s"), Chance, Plus >= 10 ? TEXT("  (porażka: -1 poziom!)") : TEXT("")), Anvil.X, Y, 0.75f, Chance >= 80 ? ForgeRgb(150, 240, 150) : (Chance >= 45 ? ForgeRgb(255, 210, 110) : ForgeRgb(255, 120, 100)), true);
		Y += TextHeight(0.75f) + 8.f * Scale;
		MenuButton(FString::Printf(TEXT("KUJ BROŃ   %d zł + %d rudy"), CostGold, CostOre), LX + 40.f * Scale, Y, LeftW - 80.f * Scale, 72.f * Scale, ETBUiAction::ForgeAction, 0,
			Game->GetGold() >= CostGold && Game->GetOre() >= CostOre ? ForgeRgb(210, 90, 40) : ForgeRgb(110, 70, 70));
		Y += 84.f * Scale;
	}
	DrawTextShadowed(TEXT("+5: drugie miejsce na runę, +10: trzecie"), Anvil.X, Y, 0.6f, ForgeRgb(210, 190, 190), true);

	// runy
	const float RX = LX + LeftW + 30.f * Scale;
	const float RW = PX + PW - 40.f * Scale - RX;
	DrawTextShadowed(TEXT("RUNY W BRONI"), RX, Top, 0.85f, ForgeRgb(255, 220, 140), false);
	const float Hole = 82.f * Scale;
	for (int32 Slot = 0; Slot < 3; ++Slot)
	{
		const float X = RX + 330.f * Scale * TextMul + Slot * (Hole + 14.f * Scale);
		const bool bOpen = Slot < Game->GetRuneSlots(Model);
		const uint8 Rune = Game->GetWeaponRune(Model, Slot);
		const TBData::FRuneDef& RuneDef = TBData::Runes[Rune];
		DrawRectColor(X, Top - 8.f * Scale, Hole, Hole, ForgeRgb(30, 24, 48), ForgeRgb(14, 10, 26));
		DrawFrame(X, Top - 8.f * Scale, Hole, Hole, 3.f * Scale, bOpen ? ForgeRgb(RuneDef.R, RuneDef.G, RuneDef.B) : ForgeRgb(50, 46, 60));
		if (Rune > 0)
		{
			DrawSprite(Art(*FString::Printf(TEXT("icon_rune_%d"), static_cast<int32>(Rune))), FVector2D(X + Hole * 0.5f, Top - 8.f * Scale + Hole * 0.5f), FVector2D(Hole, Hole) * 0.8f, FVector2D(0.5f, 0.5f));
		}
		else if (!bOpen)
		{
			DrawTextShadowed(Slot == 1 ? TEXT("+5") : TEXT("+10"), X + Hole * 0.5f, Top + Hole * 0.18f, 0.7f, ForgeGray(0.5f), true);
		}
		if (IsMouseOver(X, Top - 8.f * Scale, Hole, Hole))
		{
			Tooltip.bShow = true;
			Tooltip.Title = RuneDef.Name;
			Tooltip.TitleColor = ForgeRgb(RuneDef.R, RuneDef.G, RuneDef.B);
			Tooltip.Add(RuneDef.Description, ForgeGray(1.f));
		}
	}
	float RowY = Top + Hole + 14.f * Scale;
	const float RuneW = (RW - 3.f * 12.f * Scale) / 4.f;
	for (int32 Rune = 1; Rune < TBData::RuneTypes; ++Rune)
	{
		const TBData::FRuneDef& RuneDef = TBData::Runes[Rune];
		const float X = RX + ((Rune - 1) % 4) * (RuneW + 12.f * Scale);
		const float RY = RowY + ((Rune - 1) / 4) * 104.f * Scale;
		const int32 Count = Game->GetRuneCount(Rune);
		const bool bHover = IsMouseOver(X, RY, RuneW, 92.f * Scale);
		DrawRectColor(X, RY, RuneW, 92.f * Scale, bHover ? ForgeRgb(80, 64, 130) : ForgeRgb(46, 36, 80), ForgeRgb(28, 20, 50));
		DrawFrame(X, RY, RuneW, 92.f * Scale, 2.f * Scale, Count > 0 ? ForgeRgb(RuneDef.R, RuneDef.G, RuneDef.B) : ForgeRgb(70, 62, 96));
		DrawSprite(Art(*FString::Printf(TEXT("icon_rune_%d"), Rune)), FVector2D(X + 48.f * Scale, RY + 46.f * Scale), FVector2D(72.f, 72.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, ForgeGray(Count > 0 ? 1.f : 0.35f));
		DrawTextShadowed(FString::Printf(TEXT("x%d"), Count), X + 96.f * Scale, RY + 26.f * Scale, 0.95f, ForgeGray(Count > 0 ? 1.f : 0.5f), false);
		Buttons.Add({ FVector2D(X, RY), FVector2D(X + RuneW, RY + 92.f * Scale), ETBUiAction::ForgeAction, 100 + Rune });
		if (bHover)
		{
			Tooltip.bShow = true;
			Tooltip.Title = RuneDef.Name;
			Tooltip.TitleColor = ForgeRgb(RuneDef.R, RuneDef.G, RuneDef.B);
			Tooltip.Add(RuneDef.Description, ForgeGray(1.f));
			Tooltip.Add(Count > 0 ? TEXT("Kliknij, żeby wbić ją w trzymaną broń. Gdy brak miejsca, zniszczy pierwszą.") : TEXT("Wypada z elit, strażników zwierzaków i bossów."), ForgeRgb(170, 220, 255));
		}
	}
	RowY += 222.f * Scale;

	// zbroja i reszta
	DrawTextShadowed(TEXT("ULEPSZ TO, CO NOSISZ"), RX, RowY, 0.85f, ForgeRgb(255, 220, 140), false);
	RowY += TextHeight(0.85f) + 8.f * Scale;
	const float GearW = (RW - 2.f * 12.f * Scale) / 3.f;
	const float GearH = 122.f * Scale;
	for (int32 Slot = 0; Slot < TBData::SlotCount; ++Slot)
	{
		const FTBItem& Item = Game->GetEquipped(Slot);
		const float X = RX + (Slot % 3) * (GearW + 12.f * Scale);
		const float GY = RowY + (Slot / 3) * (GearH + 12.f * Scale);
		const bool bHover = IsMouseOver(X, GY, GearW, GearH);
		DrawRectColor(X, GY, GearW, GearH, bHover ? ForgeRgb(80, 64, 130) : ForgeRgb(46, 36, 80), ForgeRgb(28, 20, 50));
		DrawFrame(X, GY, GearW, GearH, 2.f * Scale, Item.bValid ? RarityColor(Item.Rarity) : ForgeRgb(70, 62, 96));
		if (!Item.bValid)
		{
			DrawTextShadowed(FString::Printf(TEXT("%s: pusto"), TBData::SlotNames[Slot]), X + GearW * 0.5f, GY + GearH * 0.36f, 0.65f, ForgeGray(0.5f), true);
			continue;
		}
		const float Icon = 92.f * Scale;
		DrawSprite(Art(*ItemIconName(Item)), FVector2D(X + 12.f * Scale + Icon * 0.5f, GY + GearH * 0.5f), FVector2D(Icon, Icon) * 0.9f, FVector2D(0.5f, 0.5f));
		const float TX = X + Icon + 24.f * Scale;
		const float TW = GearW - Icon - 34.f * Scale;
		const FString Name = FString::Printf(TEXT("%s +%d"), *Item.Name, static_cast<int32>(Item.Plus));
		FString Rows[2];
		SplitName(Name, Rows[0], Rows[1]);
		for (int32 Part = 0; Part < 2; ++Part)
		{
			DrawTextShadowed(Rows[Part], TX, GY + 6.f * Scale + Part * TextHeight(0.62f) * 0.9f, FitScale(Rows[Part], 0.62f, TW), RarityColor(Item.Rarity), false);
		}
		int32 ItemGold = 0;
		int32 ItemOre = 0;
		Game->GetForgeCost(Item.Plus, ItemGold, ItemOre);
		const FString Cost = Item.Plus >= TBData::MaxGearPlus ? FString(TEXT("MAKS.")) : FString::Printf(TEXT("%d zł + %d rudy  (%d%%)"), ItemGold, ItemOre, TBData::ForgeChance(Item.Plus));
		DrawTextShadowed(Cost, TX, GY + 12.f * Scale + TextHeight(0.62f) * 1.8f, FitScale(Cost, 0.58f, TW), Game->GetGold() >= ItemGold && Game->GetOre() >= ItemOre ? ForgeRgb(150, 240, 150) : ForgeRgb(255, 140, 120), false);
		Buttons.Add({ FVector2D(X, GY), FVector2D(X + GearW, GY + GearH), ETBUiAction::ForgeAction, 10 + Slot });
		if (bHover)
		{
			ItemTooltip(Item, true);
			Tooltip.Add(TEXT("Kucie: +8% wszystkich cech za poziom."), ForgeRgb(255, 200, 120));
		}
	}
	MenuButton(TEXT("PRZETOP POSPOLITE I RZADKIE Z PLECAKA NA RUDĘ"), RX, Bottom - 62.f * Scale, RW * 0.66f, 58.f * Scale, ETBUiAction::ForgeAction, 1, ForgeRgb(150, 100, 50));
	DrawHaggleButton(5, RX + RW * 0.68f, Bottom - 62.f * Scale, RW * 0.32f, 58.f * Scale);
}

// ------------------------------------------------------------------ targowanie

void ATBHUD::DrawHaggleButton(int32 Npc, float X, float Y, float W, float H)
{
	const float Deal = Game->GetHaggleDeal(Npc);
	if (Game->CanHaggle(Npc))
	{
		MenuButton(TEXT("TARGUJ SIĘ"), X, Y, W, H, ETBUiAction::HaggleStart, Npc, ForgeRgb(180, 120, 40));
	}
	else
	{
		const FString Text = Deal < 1.f ? FString::Printf(TEXT("Rabat: -%d%%"), FMath::RoundToInt((1.f - Deal) * 100.f)) : (Deal > 1.f ? FString(TEXT("Obrażony: +12%")) : FString(TEXT("Po targu")));
		DrawTextShadowed(Text, X + W * 0.5f, Y + H * 0.22f, 0.8f, Deal < 1.f ? ForgeRgb(150, 240, 150) : (Deal > 1.f ? ForgeRgb(255, 130, 110) : ForgeGray(0.7f)), true);
	}
}

void ATBHUD::DrawHaggleMenu()
{
	const int32 Npc = FMath::Clamp(Game->GetHaggleNpc(), 0, TBData::RelationCount - 1);
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("TARGOWANIE"), PX, PY, PW, PH, 1240.f, 700.f);
	const FVector2D Feet(PX + 190.f * Scale, PY + PH - 90.f * Scale);
	const float Flash = Game->GetHaggleFlash();
	DrawSprite(Art(*NpcArtName(Npc, FMath::Fmod(RealTime, 0.8f) < 0.4f ? 0 : 1)), Feet + FVector2D(Flash < 0.f ? FMath::Sin(RealTime * 50.f) * 8.f * Scale : 0.f, 0.f), FVector2D(340.f, 340.f) * Scale, FVector2D(0.5f, 0.96f), false, 0.f,
		Flash < 0.f ? ForgeRgb(255, 150, 140) : ForgeGray(1.f));
	const float X = PX + 370.f * Scale;
	const float W = PX + PW - 60.f * Scale - X;
	const int32 Round = Game->GetHaggleRound();
	const int32 Hits = Game->GetHaggleHits();
	static const TCHAR* Lines[3] = { TEXT("\"Tyle to kosztuje. Mam dzieci. Mam psa. Pies ma dzieci.\""), TEXT("\"No dobra, ale moja noga już boli od stania.\""), TEXT("\"Ostatnie słowo. I tak dokładam do interesu.\"") };
	float Y = PY + 120.f * Scale;
	if (!Game->IsHaggleOver())
	{
		Y += DrawWrapped(Lines[FMath::Clamp(Round, 0, 2)], X + W * 0.5f, Y, W, 0.9f, ForgeRgb(255, 245, 220)) + 30.f * Scale;
		// pasek nerwów: zielone pole i biegająca wskazówka
		const float BarH = 64.f * Scale;
		DrawRectColor(X - 5.f * Scale, Y - 5.f * Scale, W + 10.f * Scale, BarH + 10.f * Scale, ForgeRgb(10, 6, 18), ForgeRgb(10, 6, 18));
		DrawRectColor(X, Y, W, BarH, ForgeRgb(150, 50, 50), ForgeRgb(90, 26, 36));
		const float ZoneW = W * Game->GetHaggleWidth();
		const float ZoneX = FMath::Clamp(X + W * Game->GetHaggleZone() - ZoneW * 0.5f, X, X + W - ZoneW);
		DrawRectColor(ZoneX - ZoneW * 0.35f, Y, ZoneW * 1.7f, BarH, ForgeRgb(220, 160, 60), ForgeRgb(150, 100, 40));
		DrawRectColor(ZoneX, Y, ZoneW, BarH, ForgeRgb(110, 230, 120), ForgeRgb(50, 150, 70));
		const float NX = X + W * Game->GetHaggleNeedle();
		DrawRectColor(NX - 5.f * Scale, Y - 16.f * Scale, 10.f * Scale, BarH + 32.f * Scale, ForgeGray(1.f), ForgeRgb(255, 230, 150));
		Y += BarH + 40.f * Scale;
		DrawTextShadowed(TEXT("SPACJA w zielonym polu!"), X + W * 0.5f, Y, 1.f, ForgeRgb(150, 255, 160, 0.7f + 0.3f * FMath::Sin(RealTime * 8.f)), true);
		Y += TextHeight(1.f) + 20.f * Scale;
		Buttons.Add({ FVector2D(PX, PY), FVector2D(PX + PW, PY + PH), ETBUiAction::HaggleHit, 0 });
	}
	else
	{
		static const TCHAR* Results[4] = { TEXT("\"Obraziłeś mnie. Teraz będzie drożej.\""), TEXT("\"Zostańmy przy cenach z kartki.\""), TEXT("\"Niech będzie. Ale nikomu nie mów.\""), TEXT("\"Zedrzesz ze mnie ostatnią koszulę! Bierz.\"") };
		Y += DrawWrapped(Results[FMath::Clamp(Hits, 0, 3)], X + W * 0.5f, Y + 20.f * Scale, W, 1.f, ForgeRgb(255, 245, 220)) + 50.f * Scale;
		const float Deal = ATBTowerGame::HaggleResult(Hits);
		DrawTextShadowed(Deal < 1.f ? FString::Printf(TEXT("RABAT %d%%"), FMath::RoundToInt((1.f - Deal) * 100.f)) : (Deal > 1.f ? FString(TEXT("DROŻEJ O 12%")) : FString(TEXT("BEZ ZMIAN"))), X + W * 0.5f, Y, 2.f,
			Deal < 1.f ? ForgeRgb(140, 255, 150) : (Deal > 1.f ? ForgeRgb(255, 110, 100) : ForgeGray(0.9f)), true);
		Y += TextHeight(2.f) + 24.f * Scale;
		MenuButton(TEXT("DO TOWARU"), X + W * 0.2f, Y, W * 0.6f, 70.f * Scale, ETBUiAction::HaggleHit, 1, ForgeRgb(70, 160, 90));
	}
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const bool bDone = Index < Round;
		DrawSprite(Art(TEXT("fx_coin")), FVector2D(X + W * 0.5f + (Index - 1) * 80.f * Scale, PY + PH - 110.f * Scale), FVector2D(58.f, 58.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, ForgeGray(bDone ? 1.f : 0.3f));
	}
}

// ------------------------------------------------------------------ zagadka: kto jest człowiekiem?

void ATBHUD::DrawVillagerMenu()
{
	const FTBVillager* Cage = Game->GetCageHere();
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("KTO JEST CZŁOWIEKIEM?"), PX, PY, PW, PH, 1760.f, 1000.f);
	if (!Cage)
	{
		return;
	}
	DrawTextShadowed(TEXT("Ludzie zawsze mówią prawdę. Potwory zawsze kłamią. W klatkach siedzi co najmniej jeden człowiek i co najmniej jeden potwór."), PX + PW * 0.5f, PY + 104.f * Scale,
		FitScale(TEXT("Ludzie zawsze mówią prawdę. Potwory zawsze kłamią. W klatkach siedzi co najmniej jeden człowiek i co najmniej jeden potwór."), 0.75f, PW - 80.f * Scale), ForgeRgb(200, 225, 255), true);
	static const TCHAR* Names[4] = { TEXT("Gniewko"), TEXT("Benek"), TEXT("Zosia"), TEXT("Dziadek Staszek") };
	const int32 Count = Cage->Count;
	const float Gap = 22.f * Scale;
	const float CardW = (PW - 60.f * Scale - (Count - 1) * Gap) / Count;
	const float Top = PY + 150.f * Scale;
	const float CardH = 610.f * Scale;
	int32 Marked = 0;
	for (int32 Who = 0; Who < Count; ++Who)
	{
		const float X = PX + 30.f * Scale + Who * (CardW + Gap);
		const uint8 Mark = Cage->Marks[Who];
		Marked += Mark > 0 ? 1 : 0;
		const FLinearColor Edge = Mark == 1 ? ForgeRgb(110, 230, 130) : (Mark == 2 ? ForgeRgb(240, 80, 80) : ForgeRgb(110, 96, 160));
		DrawRectColor(X, Top, CardW, CardH, ForgeRgb(40, 32, 66), ForgeRgb(20, 14, 36));
		DrawFrame(X, Top, CardW, CardH, (IsMouseOver(X, Top, CardW, CardH) ? 5.f : 3.f) * Scale, Edge);
		// wypowiedź w dymku
		const float BubbleH = 176.f * Scale;
		DrawRectColor(X + 14.f * Scale, Top + 14.f * Scale, CardW - 28.f * Scale, BubbleH, ForgeRgb(26, 34, 70), ForgeRgb(16, 20, 46));
		const float BubbleX = X + CardW * 0.5f;
		DrawRectColor(BubbleX - 12.f * Scale, Top + 14.f * Scale + BubbleH, 24.f * Scale, 14.f * Scale, ForgeRgb(16, 20, 46), ForgeRgb(16, 20, 46));
		DrawWrapped(Game->GetPrisonerLine(*Cage, Who), BubbleX, Top + 30.f * Scale, CardW - 60.f * Scale, 0.78f, ForgeRgb(255, 236, 170));
		// postać za kratami
		const FVector2D Feet(X + CardW * 0.5f, Top + CardH - 120.f * Scale);
		const int32 Look = Cage->Looks[Who] % 4;
		DrawSprite(Art(TEXT("fx_glow")), Feet - FVector2D(0.f, 120.f * Scale), FVector2D(360.f, 360.f) * Scale, FVector2D(0.5f, 0.5f), false, 0.f, Mark == 2 ? ForgeRgb(255, 60, 60, 0.35f) : (Mark == 1 ? ForgeRgb(120, 255, 150, 0.3f) : ForgeRgb(255, 220, 150, 0.22f)), SE_BLEND_Additive);
		DrawSprite(Art(*FString::Printf(TEXT("villager_%d_%d"), Look, FMath::Fmod(RealTime + Who * 0.4f, 1.6f) < 1.2f ? 0 : 2)), Feet, FVector2D(200.f, 260.f) * Scale, FVector2D(0.5f, 50.f / 52.f));
		const float BarGap = 46.f * Scale;
		for (float BX = X + CardW * 0.5f - 2.f * BarGap; BX <= X + CardW * 0.5f + 2.1f * BarGap; BX += BarGap)
		{
			DrawRectColor(BX - 5.f * Scale, Top + 215.f * Scale, 10.f * Scale, CardH - 325.f * Scale, ForgeRgb(120, 116, 140), ForgeRgb(60, 56, 80));
		}
		DrawRectColor(X + CardW * 0.5f - 2.3f * BarGap, Top + 208.f * Scale, 4.6f * BarGap, 14.f * Scale, ForgeRgb(150, 146, 170), ForgeRgb(80, 76, 100));
		DrawTextShadowed(Names[Look], X + CardW * 0.5f, Top + CardH - 112.f * Scale, FitScale(Names[Look], 0.95f, CardW - 20.f * Scale), ForgeRgb(255, 230, 160), true);
		const FString State = Mark == 1 ? TEXT("CZŁOWIEK") : (Mark == 2 ? TEXT("POTWÓR") : TEXT("nie wiem"));
		MenuButton(FString::Printf(TEXT("%d.  %s"), Who + 1, *State), X + 16.f * Scale, Top + CardH - 70.f * Scale, CardW - 32.f * Scale, 60.f * Scale, ETBUiAction::CageMark, Who,
			Mark == 1 ? ForgeRgb(60, 150, 80) : (Mark == 2 ? ForgeRgb(170, 40, 50) : ForgeRgb(80, 72, 116)));
		Buttons.Add({ FVector2D(X, Top), FVector2D(X + CardW, Top + CardH - 72.f * Scale), ETBUiAction::CageMark, Who });
	}
	const float BY = Top + CardH + 18.f * Scale;
	const float BW = (PW - 100.f * Scale) / 3.f;
	const float BH = 74.f * Scale;
	MenuButton(TEXT("OTWÓRZ KLATKI LUDZI"), PX + 30.f * Scale, BY, BW, BH, ETBUiAction::VillagerChoice, 0, Marked == Count ? ForgeRgb(70, 160, 90) : ForgeRgb(80, 90, 90));
	MenuButton(TEXT("POŚWIĘĆ WSZYSTKICH"), PX + 50.f * Scale + BW, BY, BW, BH, ETBUiAction::VillagerChoice, 1, ForgeRgb(140, 20, 60));
	MenuButton(TEXT("ODEJDŹ"), PX + 70.f * Scale + 2.f * BW, BY, BW, BH, ETBUiAction::VillagerChoice, 2, ForgeRgb(80, 74, 110));
	DrawTextShadowed(TEXT("Bezbłędnie: złoto, ruda, łup i chwała.  Wypuszczony potwór atakuje.  Człowiek zostawiony w klatce: -9 chwały.  Klawisze 1-4 zmieniają ocenę."), PX + PW * 0.5f, BY + BH + 10.f * Scale, 0.58f, ForgeRgb(210, 200, 235), true);
}

// ------------------------------------------------------------------ bronie w ekwipunku

void ATBHUD::DrawWeaponRack(float X, float Y, float W, float H)
{
	DrawRectColor(X, Y, W, H, ForgeRgb(30, 24, 54, 0.95f), ForgeRgb(16, 12, 30, 0.95f));
	DrawFrame(X, Y, W, H, 2.f * Scale, ForgeRgb(200, 150, 70));
	const int32 Held = Game->GetHeldModel();
	const float Big = H - 16.f * Scale;
	const TBData::FWeaponModel& Now = TBData::WeaponModels[Held];
	DrawRectColor(X + 8.f * Scale, Y + 8.f * Scale, Big, Big, ForgeRgb(76, 58, 38), ForgeRgb(34, 24, 30));
	DrawFrame(X + 8.f * Scale, Y + 8.f * Scale, Big, Big, 4.f * Scale, ForgeRgb(255, 215, 90));
	DrawSprite(Art(Now.Icon), FVector2D(X + 8.f * Scale + Big * 0.5f, Y + H * 0.5f), FVector2D(Big, Big) * 0.86f, FVector2D(0.5f, 0.5f));
	if (Game->GetWeaponPlus(Held) > 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("+%d"), Game->GetWeaponPlus(Held)), X + 16.f * Scale, Y + 8.f * Scale, 0.75f, ForgeRgb(255, 200, 100), false);
	}
	if (IsMouseOver(X + 8.f * Scale, Y + 8.f * Scale, Big, Big))
	{
		ModelTooltip(Held);
	}
	TArray<int32> Owned;
	for (int32 Model = 0; Model < TBData::WeaponModelCount; ++Model)
	{
		if (Game->OwnsModel(Model) && Model != Held)
		{
			Owned.Add(Model);
		}
	}
	const float Cell = (H - 26.f * Scale) * 0.5f;
	const float Gap = 6.f * Scale;
	const float GX = X + Big + 24.f * Scale;
	const int32 PerRow = FMath::Max(1, FMath::FloorToInt((X + W - 8.f * Scale - GX) / (Cell + Gap)));
	const int32 Pages = FMath::Max(1, (Owned.Num() + PerRow * 2 - 1) / (PerRow * 2));
	RackPage = FMath::Clamp(RackPage, 0, Pages - 1);
	for (int32 Index = 0; Index < PerRow * 2; ++Index)
	{
		const float CX = GX + (Index % PerRow) * (Cell + Gap);
		const float CY = Y + 10.f * Scale + (Index / PerRow) * (Cell + Gap);
		const int32 Which = RackPage * PerRow * 2 + Index;
		const bool bHover = IsMouseOver(CX, CY, Cell, Cell);
		DrawRectColor(CX, CY, Cell, Cell, bHover ? ForgeRgb(80, 64, 130) : ForgeRgb(24, 19, 40), ForgeRgb(14, 10, 26));
		DrawFrame(CX, CY, Cell, Cell, (bHover ? 3.f : 1.f) * Scale, ForgeRgb(110, 96, 150));
		if (Owned.IsValidIndex(Which))
		{
			const int32 Model = Owned[Which];
			const TBData::FWeaponModel& Def = TBData::WeaponModels[Model];
			const bool bUsable = Def.Family == 0 || Def.Family == Game->GetClassFamily();
			DrawSprite(Art(Def.Icon), FVector2D(CX + Cell * 0.5f, CY + Cell * 0.5f), FVector2D(Cell, Cell) * 0.86f, FVector2D(0.5f, 0.5f), false, 0.f, ForgeGray(bUsable ? 1.f : 0.35f));
			Buttons.Add({ FVector2D(CX, CY), FVector2D(CX + Cell, CY + Cell), ETBUiAction::WeaponModel, Model });
			if (bHover)
			{
				ModelTooltip(Model);
				Tooltip.Add(bUsable ? TEXT("Kliknij, żeby wziąć do ręki.") : TEXT("Nie dla twojej klasy."), bUsable ? ForgeRgb(150, 240, 150) : ForgeRgb(255, 130, 110));
			}
		}
	}
	if (Pages > 1)
	{
		DrawTextShadowed(FString::Printf(TEXT("kółko: %d/%d"), RackPage + 1, Pages), X + W - 70.f * Scale, Y - TextHeight(0.5f), 0.5f, ForgeRgb(200, 190, 230), true);
	}
}
