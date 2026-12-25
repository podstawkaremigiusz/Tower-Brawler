// Tower Brawler – v10: warianty broni (zbrojmistrz), przedmioty klas (płatnerz), księgi i kręgi czarów (mistrz czarów).
#include "TBTowerGame.h"

#include "TBAudio.h"

namespace
{
	int32 ShopStageOf(int32 Floor) { return Floor / 75 + 1; }
}

// ================================================================== bronie

void ATBTowerGame::RefreshWeaponDefs()
{
	for (int32 Weapon = 0; Weapon < TBData::WeaponCount; ++Weapon)
	{
		TBData::FWeaponDef Def = TBData::Weapons[Weapon];
		const int32 ModelIndex = ActiveModel[Weapon] >= 0 ? ActiveModel[Weapon] : TBData::DefaultModel[Weapon];
		const TBData::FWeaponModel& Model = TBData::WeaponModels[ModelIndex];
		Def.Name = Model.Name;
		Def.Icon = Model.Icon;
		Def.Description = Model.Description;
		Def.Damage *= Model.DamageMul;
		Def.Cooldown *= Model.CooldownMul;
		Def.Range *= Model.RangeMul;
		Def.ArcDegrees *= FMath::Lerp(1.f, Model.RangeMul, 0.4f);
		Def.Pierce += Model.PierceBonus;
		Def.SplashRadius *= Model.SplashMul;
		ActiveDefs[Weapon] = Def;
	}
}

const TBData::FWeaponModel& ATBTowerGame::GetModelDef(int32 Weapon) const
{
	const int32 Clamped = FMath::Clamp(Weapon, 0, TBData::WeaponCount - 1);
	const int32 ModelIndex = ActiveModel[Clamped] >= 0 ? ActiveModel[Clamped] : TBData::DefaultModel[Clamped];
	return TBData::WeaponModels[ModelIndex];
}

FString ATBTowerGame::GetWeaponName(int32 Weapon) const
{
	return GetModelDef(Weapon).Name;
}

int32 ATBTowerGame::GetModelPrice(int32 Model) const
{
	return FMath::RoundToInt(TBData::WeaponModels[FMath::Clamp(Model, 0, TBData::WeaponModelCount - 1)].Price * PriceFactor(5));
}

FString ATBTowerGame::ModelLockReason(int32 Model) const
{
	const TBData::FWeaponModel& Def = TBData::WeaponModels[Model];
	if (Def.Family > 0 && Def.Family != GetClassFamily())
	{
		return FString::Printf(TEXT("Tylko dla klasy: %s"), TBData::Classes[Def.Family].Name);
	}
	if (MaxFloorReached < Def.MinFloor)
	{
		return FString::Printf(TEXT("Dostawa od piętra %d"), Def.MinFloor);
	}
	return FString();
}

bool ATBTowerGame::BuyOrSelectModel(int32 Model)
{
	if (Model < 0 || Model >= TBData::WeaponModelCount)
	{
		return false;
	}
	const TBData::FWeaponModel& Def = TBData::WeaponModels[Model];
	if (!OwnedModels[Model])
	{
		const FString Lock = ModelLockReason(Model);
		if (!Lock.IsEmpty())
		{
			ShowMessage(Lock);
			Sfx(TEXT("error"));
			return false;
		}
		if (Gold < GetModelPrice(Model))
		{
			ShowMessage(TEXT("Za mało złota!"));
			Sfx(TEXT("error"));
			return false;
		}
		Gold -= GetModelPrice(Model);
		OwnedModels[Model] = true;
		const bool bNewGroup = !OwnedWeapons[Def.Base];
		OwnedWeapons[Def.Base] = true;
		Sfx(TEXT("buy"));
		ShowMessage(bNewGroup ? FString::Printf(TEXT("Kupiono: %s! U czarodzieja odblokowała się gałąź: %s."), Def.Name, TBData::BranchNames[TBData::GeneralBranches + Def.Base])
			: FString::Printf(TEXT("Kupiono: %s!"), Def.Name));
	}
	else if (Def.Family > 0 && Def.Family != GetClassFamily())
	{
		ShowMessage(FString::Printf(TEXT("Tej broni używa tylko: %s"), TBData::Classes[Def.Family].Name));
		Sfx(TEXT("error"));
		return false;
	}
	else
	{
		Sfx(TEXT("ui_click"));
		ShowMessage(FString::Printf(TEXT("W ręku: %s"), Def.Name));
	}
	ActiveModel[Def.Base] = Model;
	CurrentWeapon = Def.Base;
	AttackCooldown = 0.f;
	bChargingAttack = false;
	AttackCharge = 0.f;
	bBlocking = bBlocking && !IsTwoHanded();
	RecomputeStats();
	NoteOffhand();
	return true;
}

void ATBTowerGame::ApplyWeaponTraits(FTBEnemy& Enemy, float Amount)
{
	const uint32 Traits = GetWeaponTraits();
	if (Traits & TBData::TraitBleed)
	{
		Enemy.PoisonTime = FMath::Max(Enemy.PoisonTime, 3.f);
		Enemy.PoisonDps = FMath::Max(Enemy.PoisonDps, Amount * 0.25f);
	}
	if ((Traits & TBData::TraitStun) && Random.FRand() < 0.2f && Enemy.StunTime <= 0.f)
	{
		Enemy.StunTime = 0.8f;
		Enemy.WindUp = 0.f;
		Enemy.AttackTime = 0.f;
	}
	if (Traits & TBData::TraitVampire)
	{
		Health = FMath::Min(GetMaxHealth(), Health + FMath::Min(GetMaxHealth() * 0.03f, Amount * 0.04f));
	}
}

// ================================================================== czary

int32 ATBTowerGame::GetSpellBuyPrice(int32 Spell) const
{
	// zwoje umiejętności spoza twojej ścieżki: każdy następny droższy
	int32 Foreign = 0;
	for (int32 Other = 0; Other < TBData::SpellCount; ++Other)
	{
		Foreign += LearnedSpell[Other] && PathLevel(Other) == 0 ? 1 : 0;
	}
	return FMath::RoundToInt(TBData::SpellPrice[Spell] * (1.f + 0.6f * Foreign) * (1.f + 0.12f * (ShopStageOf(MaxFloorReached) - 1)) * PriceFactor(7));
}

int32 ATBTowerGame::GetSpellUpgradePrice(int32 Spell) const
{
	return FMath::RoundToInt(180.f * (SpellRanks[Spell] + 1) * (1.f + 0.2f * (ShopStageOf(MaxFloorReached) - 1)) * PriceFactor(7));
}

bool ATBTowerGame::BuySpell(int32 Spell)
{
	if (Spell < 0 || Spell >= TBData::SpellCount || IsSpellKnown(Spell))
	{
		return false;
	}
	if (PathLevel(Spell) > 0)
	{
		ShowMessage(TEXT("Tego nauczysz się sam: punkty mocy, klawisz J."));
		Sfx(TEXT("error"));
		return false;
	}
	const int32 Price = GetSpellBuyPrice(Spell);
	if (Gold < Price)
	{
		ShowMessage(TEXT("Za mało złota!"));
		Sfx(TEXT("error"));
		return false;
	}
	Gold -= Price;
	LearnedSpell[Spell] = true;
	for (int32& Slot : SlotSpell)
	{
		if (Slot < 0)
		{
			Slot = Spell;
			break;
		}
	}
	Sfx(TEXT("levelup"), 0.6f);
	ShowMessage(FString::Printf(TEXT("Nauczono się: %s! Ustaw ją na pasku (J)."), TBData::Spells[Spell].Name));
	return true;
}

bool ATBTowerGame::UpgradeSpell(int32 Spell)
{
	if (!IsSpellKnown(Spell) || SpellRanks[Spell] >= TBData::MaxSpellRank)
	{
		return false;
	}
	const int32 Price = GetSpellUpgradePrice(Spell);
	if (Gold < Price)
	{
		ShowMessage(TEXT("Za mało złota!"));
		Sfx(TEXT("error"));
		return false;
	}
	Gold -= Price;
	++SpellRanks[Spell];
	Sfx(TEXT("buy"));
	ShowMessage(FString::Printf(TEXT("%s: ranga %d (+18%% mocy, -6%% odnowienia na rangę)"), TBData::Spells[Spell].Name, SpellRanks[Spell] + 1));
	return true;
}

void ATBTowerGame::SetSecondSpell(int32 Spell)
{
	if (IsSpellKnown(Spell))
	{
		PutInSlot(5, Spell);
	}
}

// ================================================================== płatnerz

void ATBTowerGame::RefreshShopOffers()
{
	ShopOffers.Reset();
	const int32 Floor = FMath::Max(GroundFloor, LastCheckpointFloor);
	// sześć rzeczy pasujących do twojej klasy, a po wyborze specjalizacji czasem część kompletu
	ShopOffers.Add(RollItem(Floor, TBData::Common));
	ShopOffers.Add(RollItem(Floor, TBData::Common));
	ShopOffers.Add(RollItem(Floor, TBData::Rare));
	ShopOffers.Add(RollItem(Floor, TBData::Rare));
	ShopOffers.Add(RollItem(Floor, Random.FRand() < 0.4f ? TBData::Epic : TBData::Rare));
	if (GetSpecClass() >= 0 && Random.FRand() < 0.45f)
	{
		ShopOffers.Add(MakeSetPiece(GetSpecClass() - TBData::Guardian, Random.RandRange(0, 2), Floor));
	}
	else
	{
		ShopOffers.Add(RollItem(Floor, TBData::Epic));
	}
}

int32 ATBTowerGame::GetRerollCost() const
{
	return 40 * ShopStageOf(MaxFloorReached);
}

bool ATBTowerGame::RerollOffers()
{
	const int32 Cost = GetRerollCost();
	FTBCheckpoint* Camp = Checkpoints.Find(LastCheckpointFloor);
	if (Camp && Camp->Rerolls <= 0)
	{
		ShowMessage(TEXT("Helga nie ma już nic na zapleczu."));
		Sfx(TEXT("error"));
		return false;
	}
	if (Gold < Cost)
	{
		ShowMessage(TEXT("Za mało złota!"));
		Sfx(TEXT("error"));
		return false;
	}
	Gold -= Cost;
	if (Camp)
	{
		--Camp->Rerolls;
	}
	RefreshShopOffers();
	Sfx(TEXT("chest"), 0.6f);
	ShowMessage(TEXT("Nowa dostawa u płatnerza!"));
	return true;
}

void ATBTowerGame::AssignLook(FTBItem& Item, int32 Family)
{
	// wygląd części na postaci zawsze pasuje do klasy: mag nie nosi blach
	static const uint8 Helmets[5][4] = { { 3, 4, 4, 3 }, { 1, 1, 2, 8 }, { 3, 3, 14, 14 }, { 5, 5, 7, 7 }, { 4, 4, 13, 11 } };
	static const uint8 Bodies[5][4] = { { 3, 5, 5, 3 }, { 1, 1, 2, 8 }, { 3, 3, 14, 14 }, { 4, 4, 7, 7 }, { 5, 5, 13, 11 } };
	static const uint8 Shoes[5][4] = { { 3, 3, 3, 3 }, { 1, 1, 2, 5 }, { 3, 4, 4, 4 }, { 3, 3, 6, 6 }, { 3, 3, 3, 4 } };
	static const uint8 Shields[5][4] = { { 1, 1, 3, 3 }, { 2, 3, 5, 6 }, { 9, 10, 10, 11 }, { 12, 13, 13, 14 }, { 15, 15, 16, 17 } };
	const int32 F = FMath::Clamp(Family > 0 ? Family : GetClassFamily(), 0, 4);
	const int32 Quality = FMath::Clamp(static_cast<int32>(Item.Rarity), 0, 3);
	if (Item.Slot == TBData::Helmet) { Item.Look = Helmets[F][Quality]; }
	else if (Item.Slot == TBData::Chest) { Item.Look = Bodies[F][Quality]; }
	else if (Item.Slot == TBData::Boots) { Item.Look = Shoes[F][Quality]; }
	else if (Item.Slot == TBData::OffHand) { Item.Look = Shields[F][Quality]; }
	else { Item.Look = static_cast<uint8>(1 + Quality); }
}
