// Tower Brawler – v23: kuźnia (ulepszenia, runy, przetapianie), przedmioty klas (druga ręka, relikty, komplety),
// targowanie i pieczęć, której nie da się przeskoczyć bez walki.
#include "TBTowerGame.h"

#include "TBAudio.h"

namespace
{
	int32 ForgeStageOf(int32 Floor) { return Floor / 75 + 1; }

	/** Nazwy części zbroi: klasa bazowa, miejsce (hełm, zbroja, buty), jakość. */
	const TCHAR* FamilyNames[4][3][3] = {
		{ { TEXT("Żelazny hełm"), TEXT("Stalowy hełm"), TEXT("Hełm rycerski") }, { TEXT("Kolczuga"), TEXT("Napierśnik"), TEXT("Zbroja płytowa") }, { TEXT("Podkute buty"), TEXT("Stalowe trzewiki"), TEXT("Nagolenice") } },
		{ { TEXT("Chusta"), TEXT("Kaptur złodzieja"), TEXT("Kaptur cienia") }, { TEXT("Skórzana kurtka"), TEXT("Kaftan złodzieja"), TEXT("Kaftan cienia") }, { TEXT("Miękkie buty"), TEXT("Buty skradania"), TEXT("Buty cienia") } },
		{ { TEXT("Czapka ucznia"), TEXT("Spiczasty kapelusz"), TEXT("Kapelusz mędrca") }, { TEXT("Szata ucznia"), TEXT("Szata maga"), TEXT("Szata mędrca") }, { TEXT("Sandały"), TEXT("Buty ucznia"), TEXT("Buty maga") } },
		{ { TEXT("Czapka tropiciela"), TEXT("Kaptur łowcy"), TEXT("Kaptur sokolnika") }, { TEXT("Kurta"), TEXT("Kurta łowcy"), TEXT("Kurta sokolnika") }, { TEXT("Buty tropiciela"), TEXT("Buty łowcy"), TEXT("Buty sokolnika") } },
	};
}

// ================================================================== przedmioty klas

bool ATBTowerGame::IsItemUsable(const FTBItem& Item) const
{
	return (Item.ClassFamily == 0 || Item.ClassFamily == GetClassFamily()) && (Item.ClassReq == 0 || ClassPath[2] == Item.ClassReq);
}

// ================================================================== druga broń łotrzyka oraz strzały i bełty

uint8 ATBTowerGame::GetOffhandKind() const
{
	const FTBItem& Item = Equipped[TBData::OffHand];
	return Item.bValid ? TBData::OffhandKind(Item.Look) : static_cast<uint8>(TBData::OffhandCharm);
}

bool ATBTowerGame::IsOffhandStowed() const
{
	// druga broń zmieści się tylko obok jednoręcznej: przy dwuręcznej, łuku i dużej kuszy wędruje za pas
	if (GetOffhandKind() != TBData::OffhandBlade)
	{
		return false;
	}
	const int32 Model = GetHeldModel();
	const uint8 Base = TBData::WeaponModels[Model].Base;
	return IsTwoHanded() || Model == TBData::ClawsModel || Base == 2 || (Base == 4 && Model != TBData::HandCrossbowModel);
}

bool ATBTowerGame::HasSecondBlade() const
{
	return GetOffhandKind() == TBData::OffhandBlade && !IsOffhandStowed() && IsItemUsable(Equipped[TBData::OffHand]);
}

bool ATBTowerGame::IsMissingBlade() const
{
	// łotrzyk z jedną bronią jednoręczną bije wolniej: styl opiera się na dwóch ostrzach
	return GetClassFamily() == 2 && ActiveDefs[CurrentWeapon].bMelee && !IsTwoHanded() && GetHeldModel() != TBData::ClawsModel && !HasSecondBlade();
}

uint8 ATBTowerGame::GetAmmo() const
{
	const uint8 Base = TBData::WeaponModels[GetHeldModel()].Base;
	return (Base == 2 || Base == 4) && GetOffhandKind() == TBData::OffhandAmmo && IsItemUsable(Equipped[TBData::OffHand]) ? Equipped[TBData::OffHand].Look : static_cast<uint8>(0);
}

bool ATBTowerGame::IsMissingAmmo() const
{
	const uint8 Base = TBData::WeaponModels[GetHeldModel()].Base;
	return GetClassFamily() == 4 && (Base == 2 || Base == 4) && GetAmmo() == 0;
}

void ATBTowerGame::GiveStarterOffhand()
{
	const int32 Family = GetClassFamily();
	if ((Family != 2 && Family != 4) || GetOffhandKind() != TBData::OffhandCharm)
	{
		return;
	}
	const TBData::FOffhandDef& Def = TBData::Offhands[Family - 1][0];
	FTBItem Item;
	Item.bValid = true;
	Item.Slot = TBData::OffHand;
	Item.Name = Def.Name;
	Item.Look = static_cast<uint8>(Def.Look);
	Item.ClassFamily = static_cast<uint8>(Family);
	Item.StatIds[0] = Def.Stat1;
	Item.StatValues[0] = Def.Value1;
	Item.StatIds[1] = Def.Stat2;
	Item.StatValues[1] = Def.Value2;
	Item.Value = 15;
	if (Equipped[TBData::OffHand].bValid)
	{
		if (Bag.Num() < TBData::BagSize)
		{
			Bag.Add(Equipped[TBData::OffHand]);
		}
		else
		{
			Gold += Equipped[TBData::OffHand].Value;
		}
	}
	Equipped[TBData::OffHand] = Item;
}

void ATBTowerGame::ConvertOldOffhand(FTBItem& Item) const
{
	// zapisy sprzed v24: pas z nożami, dymek i haki zmieniają się w drugą broń, a róg myśliwski w kołczan
	if (!Item.bValid || Item.Slot != TBData::OffHand)
	{
		return;
	}
	const int32 Old = Item.Look;
	if (Old >= 9 && Old <= 11)
	{
		const TBData::FOffhandDef& Def = TBData::Offhands[1][Old == 9 ? 0 : (Old == 10 ? 1 : 5)];
		Item.Name = Def.Name;
		Item.Look = static_cast<uint8>(Def.Look);
	}
	else if (Old == 17)
	{
		Item.Name = TBData::Offhands[3][0].Name;
		Item.Look = TBData::AmmoPlain;
	}
	else if (Old == 20 || Old == 21 || Old == 27 || Old == 30)
	{
		const TBData::FRelicDef& Def = TBData::Relics[Old - 18];
		Item.Name = Def.Name;
		Item.Look = static_cast<uint8>(Def.Look);
	}
}

void ATBTowerGame::ApplyAmmo(FTBProjectile& Shot, FTBEnemy& Enemy)
{
	if (Shot.Ammo == TBData::AmmoBounce && Shot.HitEnemyIds.Num() <= 3)
	{
		// rykoszet: pocisk skręca do najbliższego wroga, którego jeszcze nie trafił
		const FTBEnemy* Next = nullptr;
		float Best = 460.f;
		for (const FTBEnemy& Other : Enemies)
		{
			const float Distance = Other.bDead || Other.bFriendly || Shot.HitEnemyIds.Contains(Other.Id) ? 99999.f
				: static_cast<float>(OffsetTo(Shot.Angle, Shot.Height, Other.Angle, Other.Height + EnemyCenterOffset(Other)).Size());
			if (Distance < Best)
			{
				Best = Distance;
				Next = &Other;
			}
		}
		if (Next)
		{
			const FVector2D Way = OffsetTo(Shot.Angle, Shot.Height, Next->Angle, Next->Height + EnemyCenterOffset(*Next)).GetSafeNormal() * 1300.f;
			Shot.VelocityT = Way.X;
			Shot.VelocityY = Way.Y;
			Shot.Gravity = 0.f;
			Shot.Damage *= 0.75f;
			Shot.Life = 0.7f;
			++Shot.Pierce;
			SpawnStars(3, Shot.Angle, Shot.Height);
			Sfx(TEXT("reflect"), 0.4f, 0.2f);
		}
	}
	if (Enemy.bDead)
	{
		return;
	}
	if (Shot.Ammo == TBData::AmmoFire || Shot.Ammo == TBData::AmmoVenom)
	{
		const bool bFire = Shot.Ammo == TBData::AmmoFire;
		Enemy.PoisonTime = FMath::Max(Enemy.PoisonTime, bFire ? 3.f : 6.f);
		Enemy.PoisonDps = FMath::Max(Enemy.PoisonDps, Shot.Damage * (bFire ? 0.25f : 0.18f));
	}
	else if (Shot.Ammo == TBData::AmmoIce && Enemy.Totem == 0 && Enemy.StunTime <= 0.f && Random.FRand() < 0.2f)
	{
		Enemy.StunTime = Enemy.bElite ? 0.6f : 1.3f;
		Enemy.bFrozen = true;
		Enemy.WindUp = 0.f;
	}
}

void ATBTowerGame::NoteOffhand()
{
	// po zmianie broni: druga ręka zajęta albo znowu wolna
	const bool bStowed = IsOffhandStowed();
	if (bStowed != bOffhandStowed)
	{
		bOffhandStowed = bStowed;
		if (GetOffhandKind() == TBData::OffhandBlade)
		{
			ShowMessage(Equipped[TBData::OffHand].Name + (bStowed ? TEXT(" idzie za pas: ta broń zajmuje obie ręce.") : TEXT(" wraca do lewej ręki.")));
		}
	}
}

int32 ATBTowerGame::GetSetPieces(int32 SetId) const
{
	int32 Count = 0;
	for (const FTBItem& Item : Equipped)
	{
		Count += Item.bValid && Item.SetId == SetId && IsItemUsable(Item) ? 1 : 0;
	}
	return Count;
}

void ATBTowerGame::FinishItem(FTBItem& Item, int32 Floor)
{
	// zwykły łup od razu pasuje do twojej klasy: mag nie znajduje blach, a rycerz kapeluszy
	const int32 Family = GetClassFamily();
	const float Scale = (1.f + 0.2f * (ForgeStageOf(Floor) - 1)) * (1.f + 0.35f * Item.Rarity);
	const int32 Quality = FMath::Clamp(static_cast<int32>(Item.Rarity), 0, 2);
	const int32 SuffixStat = Item.StatIds[0] < TBData::StatCount ? Item.StatIds[0] : 0;
	if (Item.Slot == TBData::OffHand)
	{
		if (Family > 0)
		{
			int32 Kinds = 0;
			while (Kinds < TBData::OffhandCount && TBData::Offhands[Family - 1][Kinds].Name)
			{
				++Kinds;
			}
			const TBData::FOffhandDef& Def = TBData::Offhands[Family - 1][Random.RandRange(0, Kinds - 1)];
			Item.ClassFamily = static_cast<uint8>(Family);
			Item.Name = Def.Name;
			Item.Look = static_cast<uint8>(Def.Look);
			Item.StatIds[0] = Def.Stat1;
			Item.StatValues[0] = Def.Stat1 == TBData::HookCharges ? Def.Value1 : FMath::RoundToFloat(Def.Value1 * Scale);
			Item.StatIds[1] = Def.Stat2;
			Item.StatValues[1] = Def.Stat2 == TBData::Pierce ? Def.Value2 : FMath::RoundToFloat(Def.Value2 * Scale);
		}
		else
		{
			Item.Look = static_cast<uint8>(Random.RandRange(0, 1) == 0 ? 1 : 3);
		}
		return;
	}
	if (Item.Slot <= TBData::Boots && Family > 0)
	{
		Item.ClassFamily = static_cast<uint8>(Family);
		Item.Name = FString::Printf(TEXT("%s %s"), FamilyNames[Family - 1][Item.Slot][Quality], TBData::StatSuffix[SuffixStat]);
	}
	AssignLook(Item, Family);
}

FTBItem ATBTowerGame::MakeSetPiece(int32 Spec, int32 Slot, int32 Floor)
{
	FTBItem Item = RollItem(Floor, TBData::Epic);
	for (int32 Try = 0; Try < 40 && Item.Slot != Slot; ++Try)
	{
		Item = RollItem(Floor, TBData::Epic);
	}
	const TBData::FSetDef& Def = TBData::Sets[FMath::Clamp(Spec, 0, TBData::SpecCount - 1)];
	Item.Slot = static_cast<uint8>(Slot);
	Item.Name = Def.Pieces[Slot];
	Item.SetId = Spec;
	Item.ClassReq = static_cast<uint8>(TBData::Guardian + Spec);
	Item.ClassFamily = static_cast<uint8>(TBData::Classes[TBData::Guardian + Spec].Parent);
	if (Item.ClassFamily != GetClassFamily())
	{
		Item.ClassFamily = static_cast<uint8>(FMath::Max(1, GetClassFamily()));   // hybrydy mają dwie drogi
	}
	Item.Look = static_cast<uint8>(Slot == TBData::Helmet ? Def.HelmetLook : (Slot == TBData::Chest ? Def.ChestLook : Def.BootLook));
	Item.Value = FMath::RoundToInt(Item.Value * 1.6f);
	return Item;
}

FTBItem ATBTowerGame::MakeRelic(int32 Spec, int32 Floor)
{
	const TBData::FRelicDef& Def = TBData::Relics[FMath::Clamp(Spec, 0, TBData::SpecCount - 1)];
	const float Scale = 1.f + 0.12f * (ForgeStageOf(Floor) - 1);
	FTBItem Item;
	Item.bValid = true;
	Item.Slot = TBData::OffHand;
	Item.Rarity = TBData::Legendary;
	Item.Name = Def.Name;
	Item.Look = static_cast<uint8>(Def.Look);
	Item.StatIds[0] = Def.Stat1;
	Item.StatValues[0] = FMath::RoundToFloat(Def.Value1 * Scale);
	Item.StatIds[1] = Def.Stat2;
	Item.StatValues[1] = Def.Stat2 == TBData::HookCharges ? Def.Value2 : FMath::RoundToFloat(Def.Value2 * Scale);
	Item.Flags = Def.Flags;
	Item.ClassReq = static_cast<uint8>(TBData::Guardian + Spec);
	Item.ClassFamily = static_cast<uint8>(FMath::Max(1, GetClassFamily()));
	Item.Value = 220 * ForgeStageOf(Floor);
	return Item;
}

// ================================================================== kuźnia

void ATBTowerGame::DropForge(int32 OreCount, float RuneChance)
{
	Ore += OreCount;
	if (Random.FRand() < RuneChance)
	{
		const int32 Rune = Random.RandRange(1, TBData::RuneTypes - 1);
		++RuneBag[Rune];
		ShowMessage(FString::Printf(TEXT("Znaleziono: %s! Wbijesz ją u kowala."), TBData::Runes[Rune].Name));
		Sfx(TEXT("quest"), 0.7f);
	}
	else if (OreCount > 0)
	{
		ShowMessage(FString::Printf(TEXT("Ruda +%d (razem %d) - przyda się u kowala."), OreCount, Ore));
	}
}

int32 ATBTowerGame::CountRune(uint8 Rune) const
{
	const int32 Model = GetHeldModel();
	int32 Count = 0;
	for (int32 Slot = 0; Slot < 3; ++Slot)
	{
		Count += WeaponRunes[Model][Slot] == Rune ? 1 : 0;
	}
	return Count;
}

void ATBTowerGame::GetForgeCost(int32 Plus, int32& OutGold, int32& OutOre) const
{
	OutGold = FMath::RoundToInt((45.f + 30.f * Plus + 6.f * Plus * Plus) * PriceFactor(5));
	OutOre = 1 + Plus / 2;
}

bool ATBTowerGame::ForgeWeapon()
{
	const int32 Model = GetHeldModel();
	const int32 Plus = WeaponPlus[Model];
	FTBCheckpoint* Camp = Checkpoints.Find(LastCheckpointFloor);
	int32 CostGold = 0;
	int32 CostOre = 0;
	GetForgeCost(Plus, CostGold, CostOre);
	FString Problem;
	if (Plus >= TBData::MaxWeaponPlus)
	{
		Problem = TEXT("Lepiej się już nie da.");
	}
	else if (!Camp || Camp->ForgeUses <= 0)
	{
		Problem = TEXT("Kowal ma dość na dziś. Wróć na następnym punkcie.");
	}
	else if (Gold < CostGold)
	{
		Problem = TEXT("Za mało złota!");
	}
	else if (Ore < CostOre)
	{
		Problem = TEXT("Za mało rudy! Wypada z elit, strażników i bossów.");
	}
	if (!Problem.IsEmpty())
	{
		ShowMessage(Problem);
		Sfx(TEXT("error"));
		return false;
	}
	Gold -= CostGold;
	Ore -= CostOre;
	--Camp->ForgeUses;
	ForgeTime = GetWorldRealTime();
	bForgeOk = Random.RandRange(1, 100) <= TBData::ForgeChance(Plus);
	if (bForgeOk)
	{
		++WeaponPlus[Model];
		ShowMessage(FString::Printf(TEXT("UDAŁO SIĘ! %s +%d"), TBData::WeaponModels[Model].Name, WeaponPlus[Model]));
		Sfx(TEXT("parry"));
		Sfx(TEXT("levelup"), 0.6f);
	}
	else if (Plus >= 10)
	{
		--WeaponPlus[Model];
		ShowMessage(FString::Printf(TEXT("PĘKŁO! %s spada na +%d."), TBData::WeaponModels[Model].Name, WeaponPlus[Model]));
		Sfx(TEXT("crack"));
	}
	else
	{
		ShowMessage(TEXT("Nie wyszło. Broń cała, ruda na zmarnowanie."));
		Sfx(TEXT("roulette_lose"));
	}
	RecomputeStats();
	return bForgeOk;
}

bool ATBTowerGame::ForgeItem(int32 Slot)
{
	if (Slot < 0 || Slot >= TBData::SlotCount || !Equipped[Slot].bValid)
	{
		ShowMessage(TEXT("Najpierw załóż coś w to miejsce."));
		Sfx(TEXT("error"));
		return false;
	}
	FTBItem& Item = Equipped[Slot];
	FTBCheckpoint* Camp = Checkpoints.Find(LastCheckpointFloor);
	int32 CostGold = 0;
	int32 CostOre = 0;
	GetForgeCost(Item.Plus, CostGold, CostOre);
	if (Item.Plus >= TBData::MaxGearPlus || !Camp || Camp->ForgeUses <= 0 || Gold < CostGold || Ore < CostOre)
	{
		ShowMessage(Item.Plus >= TBData::MaxGearPlus ? TEXT("Lepiej się już nie da.") : (!Camp || Camp->ForgeUses <= 0 ? TEXT("Kowal ma dość na dziś. Wróć na następnym punkcie.")
			: (Gold < CostGold ? TEXT("Za mało złota!") : TEXT("Za mało rudy! Wypada z elit, strażników i bossów."))));
		Sfx(TEXT("error"));
		return false;
	}
	Gold -= CostGold;
	Ore -= CostOre;
	--Camp->ForgeUses;
	ForgeTime = GetWorldRealTime();
	bForgeOk = Random.RandRange(1, 100) <= TBData::ForgeChance(Item.Plus);
	if (bForgeOk)
	{
		++Item.Plus;
		ShowMessage(FString::Printf(TEXT("UDAŁO SIĘ! %s +%d"), *Item.Name, static_cast<int32>(Item.Plus)));
		Sfx(TEXT("parry"));
		Sfx(TEXT("levelup"), 0.6f);
	}
	else
	{
		ShowMessage(TEXT("Nie wyszło. Przedmiot cały, ruda na zmarnowanie."));
		Sfx(TEXT("roulette_lose"));
	}
	RecomputeStats();
	return bForgeOk;
}

bool ATBTowerGame::InsertRune(int32 Rune)
{
	const int32 Model = GetHeldModel();
	if (Rune <= 0 || Rune >= TBData::RuneTypes || RuneBag[Rune] <= 0)
	{
		ShowMessage(TEXT("Nie masz takiej runy. Wypadają z elit, strażników i bossów."));
		Sfx(TEXT("error"));
		return false;
	}
	const int32 Slots = GetRuneSlots(Model);
	int32 Target = 0;   // wszystkie zajęte: nowa runa niszczy pierwszą
	for (int32 Slot = 0; Slot < Slots; ++Slot)
	{
		if (WeaponRunes[Model][Slot] == TBData::RuneNone)
		{
			Target = Slot;
			break;
		}
	}
	--RuneBag[Rune];
	WeaponRunes[Model][Target] = static_cast<uint8>(Rune);
	ForgeTime = GetWorldRealTime();
	bForgeOk = true;
	RecomputeStats();
	Sfx(TEXT("holy"), 0.6f, 0.2f);
	ShowMessage(FString::Printf(TEXT("%s siedzi w broni: %s"), TBData::Runes[Rune].Name, TBData::Runes[Rune].Description));
	return true;
}

bool ATBTowerGame::MeltJunk()
{
	int32 Melted = 0;
	int32 Gained = 0;
	for (int32 Index = Bag.Num() - 1; Index >= 0; --Index)
	{
		if (Bag[Index].Rarity <= TBData::Rare)
		{
			Gained += Bag[Index].Rarity == TBData::Rare ? 2 : 1;
			++Melted;
			Bag.RemoveAt(Index);
		}
	}
	if (Melted == 0)
	{
		ShowMessage(TEXT("W plecaku nie ma nic pospolitego ani rzadkiego do przetopienia."));
		Sfx(TEXT("error"));
		return false;
	}
	Ore += Gained;
	Sfx(TEXT("fireball"), 0.6f);
	ShowMessage(FString::Printf(TEXT("Przetopiono %d przedmiotów: +%d rudy."), Melted, Gained));
	return true;
}

void ATBTowerGame::ApplyRunesAndTraits(FTBEnemy& Enemy, float Amount)
{
	const uint32 Traits = GetWeaponTraits();
	auto Burn = [&](float Share)
	{
		Enemy.PoisonTime = FMath::Max(Enemy.PoisonTime, 3.f);
		Enemy.PoisonDps = FMath::Max(Enemy.PoisonDps, Amount * Share);
	};
	if (Traits & TBData::TraitFire) { Burn(0.3f); }
	if (CountRune(TBData::RuneFire) > 0) { Burn(0.2f * CountRune(TBData::RuneFire)); }
	if (CountRune(TBData::RuneVenom) > 0) { Burn(0.2f * CountRune(TBData::RuneVenom)); }
	const float Freeze = ((Traits & TBData::TraitFrost) ? 0.15f : 0.f) + 0.08f * CountRune(TBData::RuneIce);
	if (Freeze > 0.f && Enemy.StunTime <= 0.f && Enemy.Totem == 0 && Random.FRand() < Freeze)
	{
		Enemy.StunTime = 1.4f;
		Enemy.bFrozen = true;
		Enemy.WindUp = 0.f;
	}
	const float Shock = ((Traits & TBData::TraitShock) ? 0.15f : 0.f) + 0.08f * CountRune(TBData::RuneStorm);
	if (Shock > 0.f && !bInProc && Random.FRand() < Shock)
	{
		LightningStrike(Enemy.Angle, Enemy.Height + EnemyCenterOffset(Enemy), Amount * 0.6f);
	}
}

// ================================================================== targowanie

bool ATBTowerGame::CanHaggle(int32 Npc) const
{
	const FTBCheckpoint* Camp = Checkpoints.Find(LastCheckpointFloor);
	return Camp && !(Camp->HaggledMask & (1u << Npc));
}

void ATBTowerGame::StartHaggle(int32 Npc)
{
	FTBCheckpoint* Camp = Checkpoints.Find(LastCheckpointFloor);
	if (!Camp || (Camp->HaggledMask & (1u << Npc)))
	{
		ShowMessage(TEXT("Z tą osobą już się dziś targowałeś."));
		Sfx(TEXT("error"));
		return;
	}
	Camp->HaggledMask |= 1u << Npc;
	HaggleNpc = Npc;
	HaggleRound = 0;
	HaggleHits = 0;
	HaggleClock = 0.f;
	HaggleFlash = 0.f;
	HaggleZone = Random.FRandRange(0.2f, 0.8f);
	HaggleWidth = 0.2f + 0.0006f * FMath::Max(0, GetRelation(Npc));
	OpenMenu = ETBMenu::Haggle;
	Sfx(TEXT("ui_click"));
}

void ATBTowerGame::UpdateHaggle(float Dt)
{
	HaggleFlash = FMath::Abs(HaggleFlash) <= Dt * 2.f ? 0.f : HaggleFlash - FMath::Sign(HaggleFlash) * Dt * 2.f;
	if (HaggleRound < 3)
	{
		HaggleClock += Dt * (2.6f + 1.1f * HaggleRound);
		HaggleNeedle = 0.5f - 0.5f * FMath::Cos(HaggleClock);
	}
}

void ATBTowerGame::HaggleStrike()
{
	if (OpenMenu != ETBMenu::Haggle)
	{
		return;
	}
	if (HaggleRound >= 3)
	{
		// koniec targu: wracamy do towaru
		OpenNpcScreen(HaggleNpc);
		return;
	}
	const bool bHit = FMath::Abs(HaggleNeedle - HaggleZone) < HaggleWidth * 0.5f;
	HaggleHits += bHit ? 1 : 0;
	HaggleFlash = bHit ? 1.f : -1.f;
	++HaggleRound;
	HaggleZone = Random.FRandRange(0.15f, 0.85f);
	HaggleWidth *= 0.72f;
	Sfx(bHit ? TEXT("coin") : TEXT("error"));
	if (HaggleRound >= 3)
	{
		HaggleDeals[FMath::Clamp(HaggleNpc, 0, TBData::RelationCount - 1)] = HaggleResult(HaggleHits);
		Relations[FMath::Clamp(HaggleNpc, 0, TBData::RelationCount - 1)] = FMath::Clamp(Relations[FMath::Clamp(HaggleNpc, 0, TBData::RelationCount - 1)] + (HaggleHits >= 2 ? 2 : -2), -100, 100);
		Sfx(HaggleHits >= 2 ? TEXT("roulette_win") : TEXT("roulette_lose"));
	}
}

// ================================================================== pieczęć przed punktem kontrolnym

void ATBTowerGame::ResetSeal()
{
	SealFloor = (LastCheckpointFloor / TBData::CheckpointEvery + 1) * TBData::CheckpointEvery;
	SealNeed = FMath::Min(32, 15 + LastCheckpointFloor / 30);
	SealKills = 0;
	KeeperId = 0;
	SealSpawn = 0.f;
}

float ATBTowerGame::SealLimit() const
{
	return (!bInRoom && SealFloor > 0 && SealKills < SealNeed) ? SealFloor * FloorSpacing - 24.f : 1.0e9f;
}

void ATBTowerGame::SealKill(int32 EnemyId)
{
	if (SealKills >= SealNeed || bInRoom || (GetSealLeft() == 1 && EnemyId != KeeperId))
	{
		return;
	}
	if (++SealKills >= SealNeed)
	{
		ShowMessage(TEXT("PIECZĘĆ PĘKŁA! Droga do punktu kontrolnego wolna."));
		Sfx(TEXT("holy"));
		SpawnStars(16, PlayerAngle, PlayerHeight + 100.f);
	}
}

void ATBTowerGame::SpawnKeeper()
{
	const FTBLedge* Ledge = nullptr;
	for (int32 Floor = SealFloor - 1; Floor >= SealFloor - 4 && !Ledge; --Floor)
	{
		const FTBLedge* Found = Ledges.Find(Floor);
		Ledge = Found && !Found->bGone ? Found : nullptr;
	}
	if (!Ledge)
	{
		return;
	}
	// im wyżej, tym groźniejszy strażnik klucza
	static const uint8 Keepers[5] = { TBData::Biter, TBData::Skeleton, TBData::Shield, TBData::Beetle, TBData::Skeleton };
	uint8 Kind = Keepers[(SealFloor / TBData::CheckpointEvery) % 5];
	if (TBData::Enemies[Kind].FirstFloor > SealFloor)
	{
		Kind = TBData::Biter;
	}
	SpawnEnemyOnFloor(*Ledge, Kind);
	FTBEnemy& Keeper = Enemies.Last();
	const float Base = TBData::Enemies[Kind].Health > 0.f ? Keeper.MaxHealth * (Keeper.bElite ? 1.f / 2.6f : 1.f) : Keeper.MaxHealth;
	Keeper.bFriendly = false;
	Keeper.NpcLook = 0;
	Keeper.bElite = true;
	Keeper.bSeal = true;
	Keeper.SizeScale = 1.45f;
	Keeper.MaxHealth = Keeper.Health = FMath::Max(Base, 45.f) * 5.f;
	Keeper.Barrier = Keeper.BarrierMax = Keeper.MaxHealth * 0.5f;
	Keeper.Angle = Keeper.HomeAngle = Ledge->CenterAngle;
	Keeper.AttackCooldown = 1.2f;
	KeeperId = Keeper.Id;
	SpawnStars(16, Keeper.Angle, Keeper.Height + 80.f);
	ShowMessage(TEXT("KLUCZNIK! Tylko on otwiera pieczęć. Pancerz łamią umiejętności i mocne ciosy."));
	Sfx(TEXT("boss_roar"), 0.6f, 0.1f);
}

void ATBTowerGame::UpdateSeal(float Dt)
{
	const float Limit = SealLimit();
	if (PlayerHeight > Limit)
	{
		PlayerHeight = Limit;
		PlayerVelocityY = FMath::Min(PlayerVelocityY, 0.f);
		if (GameTime - SealTime > 1.2f)
		{
			ShowMessage(FString::Printf(TEXT("PIECZĘĆ: pokonaj jeszcze %d wrogów i klucznika, żeby przejść dalej."), FMath::Max(0, GetSealLeft() - 1)));
			Sfx(TEXT("block"));
		}
		SealTime = GameTime;
	}
	if (!bInRoom && bGrounded && GetSealLeft() <= 0 && PlayerHeight > (SealFloor + 2) * FloorSpacing)
	{
		// ktoś przeskoczył punkt kontrolny: następna pieczęć czeka przy kolejnym
		SealFloor += TBData::CheckpointEvery;
		SealKills = 0;
	}
	if (GetSealLeft() <= 0 || bInRoom || Boss.bAlive)
	{
		return;
	}
	if (GetSealLeft() == 1)
	{
		// klucznik czeka tuż pod pieczęcią; gdyby gdzieś przepadł, przyjdzie następny
		const FTBEnemy* Keeper = Enemies.FindByPredicate([this](const FTBEnemy& Enemy) { return Enemy.Id == KeeperId && !Enemy.bDead; });
		if (!Keeper && PlayerHeight > (SealFloor - 9) * FloorSpacing)
		{
			SpawnKeeper();
		}
		return;
	}
	if (GameTime - SealTime > 9.f)
	{
		return;
	}
	// kto dotknął pieczęci, a nie ma z kim walczyć, dostaje strażników na miejscu
	SealSpawn -= Dt;
	int32 Near = 0;
	for (const FTBEnemy& Enemy : Enemies)
	{
		Near += !Enemy.bDead && !Enemy.bFriendly && Enemy.HomeFloor >= SealFloor - 6 && Enemy.HomeFloor < SealFloor ? 1 : 0;
	}
	if (SealSpawn > 0.f || Near >= FMath::Min(3, GetSealLeft()))
	{
		return;
	}
	SealSpawn = 1.6f;
	const int32 SpawnFloor = SealFloor - Random.RandRange(1, 3);
	const FTBLedge* Ledge = Ledges.Find(SpawnFloor);
	if (!Ledge || Ledge->bGone)
	{
		return;
	}
	TArray<uint8> Kinds;
	for (int32 Type = 0; Type < TBData::EnemyTypeCount; ++Type)
	{
		if (Type != TBData::Mimic && TBData::Enemies[Type].FirstFloor <= SpawnFloor)
		{
			Kinds.Add(static_cast<uint8>(Type));
		}
	}
	if (Kinds.Num() == 0)
	{
		return;
	}
	SpawnEnemyOnFloor(*Ledge, Kinds[Random.RandRange(0, Kinds.Num() - 1)]);
	FTBEnemy& Guard = Enemies.Last();
	Guard.bSeal = true;
	Guard.bFriendly = false;
	Guard.AttackCooldown = 1.f;
	SpawnStars(8, Guard.Angle, Guard.Height + 60.f);
	Sfx(TEXT("shades"), 0.4f, 0.2f);
}
