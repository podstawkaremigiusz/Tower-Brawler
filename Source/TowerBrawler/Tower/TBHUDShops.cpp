// Tower Brawler – v10: sklepy. Sprzedawca (mikstury, granaty, pasy), zbrojmistrz (warianty broni),
// płatnerz (przedmioty klas i zwykłe) i mistrz czarów (księgi, kręgi, mana).
#include "TBHUD.h"

#include "TBData.h"
#include "TBGameMode.h"
#include "TBTowerGame.h"

#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

namespace
{
	FLinearColor ShopRgb(uint8 R, uint8 G, uint8 B, float Alpha = 1.f)
	{
		FLinearColor Color(FColor(R, G, B));
		Color.A = Alpha;
		return Color;
	}

	FLinearColor ShopGray(float Value, float Alpha = 1.f)
	{
		return FLinearColor(Value, Value, Value, Alpha);
	}

	const uint8 VendorItems[TBData::VendorItemCount] = {
		TBData::Potion, TBData::Heart, TBData::Sharpen, TBData::ArmorUp, TBData::Grenade, TBData::IceGrenade, TBData::GrenadeBelt, TBData::PotionBelt };
}

void ATBHUD::DrawGoldLine(float PX, float PY)
{
	DrawSprite(Art(TEXT("fx_coin")), FVector2D(PX + 60.f * Scale, PY + 50.f * Scale), FVector2D(44.f, 44.f) * Scale, FVector2D(0.5f, 0.5f));
	DrawTextShadowed(FString::Printf(TEXT("%d złota"), Game->GetGold()), PX + 92.f * Scale, PY + 30.f * Scale, 1.3f, ShopRgb(255, 210, 80), false);
}

void ATBHUD::DrawItemCard(int32 Index, float CX, float CY, float CardW, float CardH)
{
	const TBData::FItemDef& Item = TBData::Items[Index];
	const bool bHover = IsMouseOver(CX, CY, CardW, CardH);
	FString Description = Item.Description;
	if (Index == TBData::Potion)
	{
		Description = FString::Printf(TEXT("%s Masz %d/%d."), Item.Description, Game->GetPotions(), Game->GetMaxPotions());
	}
	else if (Index == TBData::Grenade)
	{
		Description = FString::Printf(TEXT("%s Masz %d/%d."), Item.Description, Game->GetGrenades(), Game->GetMaxGrenades());
	}
	else if (Index == TBData::IceGrenade)
	{
		Description = FString::Printf(TEXT("%s Masz %d/%d."), Item.Description, Game->GetIceGrenades(), Game->GetMaxIceGrenades());
	}
	const bool bMaxed = Game->IsItemMaxed(Index);
	const int32 Price = Game->GetItemPrice(Index);
	const bool bAffordable = Game->GetGold() >= Price;
	DrawRectColor(CX, CY, CardW, CardH, bHover ? ShopRgb(80, 64, 130) : ShopRgb(56, 44, 96), ShopRgb(34, 26, 62));
	DrawFrame(CX, CY, CardW, CardH, 3.f * Scale, bHover ? ShopRgb(255, 220, 120) : ShopRgb(110, 96, 160));
	DrawSprite(Art(Item.Icon), FVector2D(CX + CardW * 0.5f, CY + 60.f * Scale), FVector2D(92.f, 92.f) * Scale, FVector2D(0.5f, 0.5f));
	float TY = CY + 110.f * Scale;
	DrawTextShadowed(Item.Name, CX + CardW * 0.5f, TY, 1.f, ShopGray(1.f), true);
	TY += TextHeight(1.f);
	if (Item.MaxLevel > 0)
	{
		DrawTextShadowed(FString::Printf(TEXT("poziom %d/%d"), Game->GetItemLevel(Index), Item.MaxLevel), CX + CardW * 0.5f, TY, 0.7f, ShopRgb(180, 170, 220), true);
		TY += TextHeight(0.7f);
	}
	DrawWrapped(Description, CX + CardW * 0.5f, TY + 4.f * Scale, CardW - 24.f * Scale, 0.68f, ShopRgb(220, 214, 240));
	const float ButtonH = (34.f + 10.f * TextMul) * Scale;
	const float ButtonY = CY + CardH - ButtonH - 12.f * Scale;
	const FLinearColor ButtonTop = bMaxed ? ShopRgb(80, 80, 90) : (bAffordable ? ShopRgb(70, 170, 80) : ShopRgb(150, 60, 60));
	DrawRectColor(CX + 14.f * Scale, ButtonY, CardW - 28.f * Scale, ButtonH, ButtonTop, ButtonTop * 0.7f);
	DrawTextShadowed(bMaxed ? FString(TEXT("MAKS.")) : FString::Printf(TEXT("KUP  %d zł"), Price), CX + CardW * 0.5f, ButtonY + (ButtonH - TextHeight(0.9f)) * 0.5f, 0.9f,
		ShopGray(1.f), true);
	Buttons.Add({ FVector2D(CX, CY), FVector2D(CX + CardW, CY + CardH), ETBUiAction::Item, Index });
	if (bHover)
	{
		Tooltip.bShow = true;
		Tooltip.Title = Item.Name;
		Tooltip.TitleColor = ShopRgb(255, 220, 120);
		Tooltip.Add(Description, ShopGray(1.f));
		Tooltip.Add(FString::Printf(TEXT("Jak używać: %s"), TBData::ItemHowTo[Index]), ShopRgb(170, 220, 255));
	}
}

// ------------------------------------------------------------------ sprzedawca

void ATBHUD::DrawShopMenu()
{
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("SPRZEDAWCA"), PX, PY, PW, PH, 1600.f, 1000.f);
	DrawGoldLine(PX, PY);
	const float TabW = 330.f * Scale;
	const float TabH = (36.f + 10.f * TextMul) * Scale;
	MenuButton(TEXT("TOWARY"), PX + PW * 0.5f - TabW - 8.f * Scale, PY + 92.f * Scale, TabW, TabH, ETBUiAction::ShopTab, 0, ShopTab == 0 ? ShopRgb(200, 140, 50) : ShopRgb(70, 56, 110));
	MenuButton(TEXT("ENERGETYKI"), PX + PW * 0.5f + 8.f * Scale, PY + 92.f * Scale, TabW, TabH, ETBUiAction::ShopTab, 1, ShopTab == 1 ? ShopRgb(60, 170, 200) : ShopRgb(70, 56, 110));
	if (ShopTab == 1)
	{
		DrawEnergyShop(PX, PY, PW, PH);
		return;
	}
	const float Gap = 20.f * Scale;
	const float CardW = (PW - 5.f * Gap) / 4.f;
	const float CardH = (PH - 330.f * Scale) * 0.5f;
	for (int32 Index = 0; Index < TBData::VendorItemCount; ++Index)
	{
		DrawItemCard(VendorItems[Index], PX + Gap + (Index % 4) * (CardW + Gap), PY + 165.f * Scale + (Index / 4) * (CardH + Gap), CardW, CardH);
	}
	const FTBCheckpoint* Camp = Game->GetCamp();
	DrawTextShadowed(FString::Printf(TEXT("Mikstury na stanie: %d. Nowa dostawa na następnym punkcie."), Camp ? Camp->PotionStock : 0), PX + Gap, PY + PH - 104.f * Scale, 0.7f, ShopRgb(200, 190, 230), false);
	DrawHaggleButton(1, PX + PW - 420.f * Scale, PY + PH - 124.f * Scale, 390.f * Scale, 62.f * Scale);
}

// ------------------------------------------------------------------ zbrojmistrz

void ATBHUD::ModelTooltip(int32 Model)
{
	const TBData::FWeaponModel& Def = TBData::WeaponModels[Model];
	const TBData::FWeaponDef& Base = TBData::Weapons[Def.Base];
	Tooltip.bShow = true;
	Tooltip.Title = Def.Name;
	Tooltip.TitleColor = ShopRgb(255, 220, 120);
	Tooltip.Add(Def.Description, ShopGray(1.f));
	Tooltip.Add(FString::Printf(TEXT("Grupa: %s   •   %s"), TBData::WeaponGroupNames[Def.Base], Def.Family > 0 ? TBData::Classes[Def.Family].Name : TEXT("dla każdej klasy")),
		Def.Family > 0 ? ClassColor(Def.Family) : ShopRgb(190, 180, 220));
	Tooltip.Add(FString::Printf(TEXT("Obrażenia %.0f   •   cios co %.2f s   •   %.0f obrażeń na sekundę"), Base.Damage * Def.DamageMul, Base.Cooldown * Def.CooldownMul,
		Base.Damage * Def.DamageMul / FMath::Max(0.05f, Base.Cooldown * Def.CooldownMul)), ShopRgb(170, 220, 255));
	if (Base.bMelee && !FMath::IsNearlyEqual(Def.RangeMul, 1.f))
	{
		Tooltip.Add(FString::Printf(TEXT("Zasięg x%.2f"), Def.RangeMul), ShopRgb(170, 220, 255));
	}
	if (Def.CritBonus > 0.f || Def.CritDamageBonus > 0.f)
	{
		Tooltip.Add(FString::Printf(TEXT("Krytyk +%.0f%%   •   siła krytyka +%.0f%%"), Def.CritBonus, Def.CritDamageBonus), ShopRgb(255, 210, 100));
	}
	if (Def.PierceBonus > 0)
	{
		Tooltip.Add(FString::Printf(TEXT("Przebija +%d wrogów"), Def.PierceBonus), ShopRgb(170, 220, 255));
	}
	if (!FMath::IsNearlyEqual(Def.SplashMul, 1.f))
	{
		Tooltip.Add(FString::Printf(TEXT("Wybuch x%.1f"), Def.SplashMul), ShopRgb(255, 170, 120));
	}
	for (int32 Bit = 0; Bit < TBData::TraitCount; ++Bit)
	{
		if (Def.Traits & (1u << Bit))
		{
			Tooltip.Add(TBData::TraitNames[Bit], Bit == 0 ? ShopRgb(255, 150, 120) : ShopRgb(150, 240, 150));
		}
	}
	Tooltip.Add(TEXT("Umiejętności z gałęzi grupy w drzewku (T) i atak specjalny (F) działają z każdą bronią tej grupy."), ShopGray(0.7f));
}

// ------------------------------------------------------------------ płatnerz

void ATBHUD::DrawArmorShopMenu()
{
	float PX, PY, PW, PH;
	DrawMenuPanel(TEXT("PŁATNERZ"), PX, PY, PW, PH, 1760.f, 960.f);
	DrawGoldLine(PX, PY);
	const int32 Family = Game->GetClassFamily();
	DrawTextShadowed(Family > 0 ? FString::Printf(TEXT("Wszystko szyte pod klasę: %s. Zielona nazwa to część kompletu."), TBData::Classes[Family].Name)
		: FString(TEXT("Wybierz klasę (C), a płatnerz przyniesie rzeczy dla niej.")), PX + PW * 0.5f, PY + 96.f * Scale, 0.75f, ShopRgb(200, 190, 230), true);
	const float Gap = 20.f * Scale;
	const float CardW = (PW - 4.f * Gap) / 3.f;
	const float Top = PY + 110.f * Scale + TextHeight(0.75f);
	const float CardH = (PY + PH - 150.f * Scale - Top - Gap) * 0.5f;
	const TArray<FTBItem>& Offers = Game->GetShopOffers();
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const float CX = PX + Gap + (Index % 3) * (CardW + Gap);
		const float CY = Top + (Index / 3) * (CardH + Gap);
		DrawRectColor(CX, CY, CardW, CardH, ShopRgb(46, 36, 80), ShopRgb(28, 20, 50));
		if (!Offers.IsValidIndex(Index))
		{
			DrawFrame(CX, CY, CardW, CardH, 2.f * Scale, ShopRgb(80, 70, 110));
			DrawTextShadowed(TEXT("(wyprzedane)"), CX + CardW * 0.5f, CY + CardH * 0.45f, 0.8f, ShopGray(0.5f), true);
			continue;
		}
		const FTBItem& Offer = Offers[Index];
		const bool bHover = IsMouseOver(CX, CY, CardW, CardH);
		DrawFrame(CX, CY, CardW, CardH, (bHover ? 3.f : 2.f) * Scale, Offer.ClassFamily > 0 ? ClassColor(Offer.ClassFamily) : RarityColor(Offer.Rarity));
		const float IconSize = FMath::Min(CardH * 0.42f, 110.f * Scale);
		DrawItemIcon(Offer, CX + (CardW - IconSize) * 0.5f, CY + 12.f * Scale, IconSize, bHover, false);
		float TY = CY + 20.f * Scale + IconSize;
		DrawTextShadowed(Offer.Name, CX + CardW * 0.5f, TY, FitScale(Offer.Name, 0.85f, CardW - 28.f * Scale), Offer.SetId >= 0 ? ShopRgb(120, 255, 190) : RarityColor(Offer.Rarity), true);
		TY += TextHeight(0.8f);
		const FString Tag = Offer.ClassFamily > 0 ? FString::Printf(TEXT("%s • %s"), TBData::RarityNames[Offer.Rarity], TBData::Classes[Offer.ClassReq > 0 ? Offer.ClassReq : Offer.ClassFamily].Name)
			: FString::Printf(TEXT("%s • %s"), TBData::RarityNames[Offer.Rarity], TBData::SlotNames[Offer.Slot]);
		DrawTextShadowed(Tag, CX + CardW * 0.5f, TY, FitScale(Tag, 0.62f, CardW - 28.f * Scale), Offer.ClassFamily > 0 ? ClassColor(Offer.ClassFamily) : ShopRgb(190, 180, 220), true);
		const int32 Price = Game->OfferPrice(Offer);
		const float BH = (30.f + 10.f * TextMul) * Scale;
		MenuButton(FString::Printf(TEXT("KUP %d zł"), Price), CX + 14.f * Scale, CY + CardH - BH - 12.f * Scale, CardW - 28.f * Scale, BH, ETBUiAction::ShopOffer, Index,
			Game->GetGold() >= Price ? ShopRgb(70, 170, 80) : ShopRgb(150, 60, 60));
		if (bHover)
		{
			ItemTooltip(Offer, false, Price);
		}
	}
	const float BW = 520.f * Scale;
	const float BH = (40.f + 10.f * TextMul) * Scale;
	MenuButton(FString::Printf(TEXT("NOWA DOSTAWA  -  %d zł"), Game->GetRerollCost()), PX + PW * 0.5f - BW - 10.f * Scale, PY + PH - BH - 56.f * Scale, BW, BH, ETBUiAction::Reroll, 0,
		Game->GetGold() >= Game->GetRerollCost() ? ShopRgb(150, 110, 50) : ShopRgb(120, 60, 60));
	DrawHaggleButton(6, PX + PW * 0.5f + 10.f * Scale, PY + PH - BH - 56.f * Scale, BW, BH);
}
