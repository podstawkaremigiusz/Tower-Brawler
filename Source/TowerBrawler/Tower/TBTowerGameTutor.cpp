// Tower Brawler – v25: samouczek (kroki na starcie i podpowiedzi przy pierwszym spotkaniu) oraz okno śmierci z wyborem.
#include "TBTowerGame.h"

#include "Engine/World.h"
#include "TBData.h"
#include "TBGameMode.h"

namespace TBData
{
	const FLesson Lessons[LessonCount] = {
		{ TEXT("AWANSOWAŁEŚ!"), TEXT("Masz punkt do wydania w drzewku umiejętności. Kliknij kółko połączone z tym, co już umiesz. Moce mają osobne punkty: znajdziesz je pod J."), TEXT("icon_star"), TEXT("T"), TEXT("Kliknij T, żeby odpalić drzewko umiejętności") },
		{ TEXT("OBÓZ"), TEXT("Tu nic cię nie goni. Podejdź do postaci i wciśnij E. Zbrojmistrz sprzedaje broń i ulepsza ją w kuźni, płatnerz ma zbroje, a sprzedawca mikstury."), TEXT("npc_weaponsmith_0"), TEXT("E"), TEXT("Rozmowa i handel") },
		{ TEXT("DBAJ O RELACJE"), TEXT("Postacie pamiętają, co im mówisz. Zbrojmistrz, który cię lubi, opuszcza ceny. Obrażony je podnosi. Pilnuj paska pod portretem. Komplementy są za darmo."), TEXT("npc_armorer_0"), TEXT("1"), TEXT("Klawisze 1, 2 i 3 wybierają odpowiedź") },
		{ TEXT("KTOŚ SIEDZI W KLATCE"), TEXT("Ludzie mówią prawdę, potwory kłamią. Posłuchaj, zaznacz, kto jest kim, i otwórz klatkę. Za uratowanych dostajesz złoto, chwałę i lepsze ceny. Możesz ich też poświęcić, ale wtedy wszyscy cię znienawidzą."), TEXT("icon_heart"), TEXT("E"), TEXT("Podejdź do klatki") },
		{ TEXT("ZWIERZAK W OPAŁACH"), TEXT("Za tymi drzwiami siedzi uwięziony zwierzak. Wejdź, pokonaj strażników i go wypuść. Każdy uratowany to więcej złota i doświadczenia już na stałe."), TEXT("cat_sit"), TEXT("E"), TEXT("Wejdź do komnaty") },
		{ TEXT("PIECZĘĆ"), TEXT("Czerwona linia nie puści cię wyżej. Pokonaj tylu wrogów, ile pokazuje licznik na górze. Na końcu bywa klucznik: jego pancerz łamią umiejętności i mocne ciosy."), TEXT("icon_skull"), TEXT("LPM"), TEXT("Przytrzymaj na mocny cios") },
		{ TEXT("BOSS!"), TEXT("Samo klikanie nic nie da. Pod paskiem zdrowia jest podpowiedź, jak go ugryźć. Gdy pęknie mu garda, bij, ile wlezie."), TEXT("icon_w_sword"), TEXT("PPM"), TEXT("Tuż przed ciosem odbija atak") },
		{ TEXT("MASZ NOWY PRZEDMIOT"), TEXT("Otwórz ekwipunek, kliknij przedmiot i go załóż. Nie noś skarbów w plecaku: gdy zginiesz, plecak przepada. To, co masz na sobie, jest bezpieczniejsze."), TEXT("icon_helmet"), TEXT("I"), TEXT("Otwórz ekwipunek") },
		{ TEXT("CZEKA NOWA KLASA"), TEXT("Możesz iść dalej swoją drogą albo połączyć dwie klasy. Najedź na każdą i przeczytaj, zanim klikniesz."), TEXT("icon_class_knight"), TEXT("C"), TEXT("Wybierz klasę") },
	};

	const FTutorStep TutorSteps[TutorStepCount] = {
		{ TEXT("A"), TEXT("D"), TEXT("Biegaj dookoła wieży.") },
		{ TEXT("W"), nullptr, TEXT("Wskocz na wyższą platformę. Przytrzymaj, żeby skoczyć wyżej.") },
		{ TEXT("LPM"), nullptr, TEXT("Bij w stronę kursora. Przytrzymaj na mocny cios.") },
		{ TEXT("PPM"), nullptr, TEXT("Zasłoń się. Tuż przed ciosem odbijesz atak.") },
		{ TEXT("SPACJA"), nullptr, TEXT("Trzymaj, żeby złapać się liną i bujać. Puść, żeby polecieć.") },
		{ TEXT("SHIFT"), nullptr, TEXT("Unik na miejscu, ślizg w biegu.") },
	};
}

// ================================================================== samouczek

bool ATBTowerGame::HasTutorial() const
{
	const ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	return GameMode && GameMode->GetSettings().Tutorial == 1;
}

void ATBTowerGame::SetTutorial(bool bOn, bool bFromStart)
{
	if (ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>())
	{
		GameMode->EditSettings().Tutorial = bOn ? 1 : 2;
		if (bOn && bFromStart)
		{
			GameMode->EditSettings().LessonsSeen = 0;
			TutorStep = 0;
			TutorRun = 0.f;
			TutorDoneTime = -100.f;
		}
		GameMode->SaveSettings();
	}
}

bool ATBTowerGame::IsLessonNew(int32 Id) const
{
	const ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	return HasTutorial() && !(GameMode->GetSettings().LessonsSeen & (1 << Id));
}

bool ATBTowerGame::TryLesson(int32 Id)
{
	if (!IsLessonNew(Id) || (OpenMenu != ETBMenu::None))
	{
		return false;
	}
	ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	GameMode->EditSettings().LessonsSeen |= 1 << Id;
	GameMode->SaveSettings();
	CurrentLesson = Id;
	LessonAge = 0.f;
	OpenScreen(ETBMenu::Lesson);
	Sfx(TEXT("quest"));
	return true;
}

void ATBTowerGame::CloseLesson()
{
	if (OpenMenu != ETBMenu::Lesson || LessonAge < 0.5f)
	{
		return;   // chwila zwłoki, żeby nie zamknąć karty przypadkiem w biegu
	}
	const int32 Id = CurrentLesson;
	OpenMenu = ETBMenu::None;
	if (Id == TBData::LessonTalk)
	{
		Interact();   // karta wyskoczyła przed rozmową: teraz właściwa rozmowa
	}
}

int32 ATBTowerGame::GetTutorStep() const
{
	return IsLessonNew(TBData::LessonSteps) ? TutorStep : -1;
}

void ATBTowerGame::UpdateTutorial(float Dt)
{
	if (!HasTutorial() || !IsAlive() || PetTime > 0.f)
	{
		return;
	}
	// kroki na starcie: zaliczają się same, gdy zrobisz to, o co proszą
	if (IsLessonNew(TBData::LessonSteps))
	{
		TutorRun += FMath::Abs(PlayerSpeed) * Dt;
		if (TutorStep < TBData::TutorStepCount)
		{
			const bool bDone[TBData::TutorStepCount] = { TutorRun > 420.f, GroundFloor > 0 && bGrounded, AttackAnimTime > 0.f, bBlocking, HookState != 0, SlideTime > 0.f || DashTime > 0.f };
			if (bDone[TutorStep])
			{
				++TutorStep;
				TutorDoneTime = GameTime;
				Sfx(TEXT("qte_ok"));
			}
		}
		else if (GameTime - TutorDoneTime > 4.f)
		{
			if (ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>())
			{
				GameMode->EditSettings().LessonsSeen |= 1 << TBData::LessonSteps;
				GameMode->SaveSettings();
			}
		}
	}
	if (!bGrounded || SplatTime > 0.f || HitStopTime > 0.f)
	{
		return;   // karty tylko wtedy, gdy stoisz na nogach
	}
	if (Boss.bAlive)
	{
		TryLesson(TBData::LessonBoss);
		return;
	}
	if (bInRoom)
	{
		return;
	}
	if (NearbyNpc == 13 && TryLesson(TBData::LessonPrison)) { return; }
	if (NearbyNpc == 10 && TryLesson(TBData::LessonPet)) { return; }
	if (IsResting() && TryLesson(TBData::LessonCamp)) { return; }
	if (GetSealLeft() > 0 && GroundFloor >= SealFloor - 4 && GroundFloor > 0 && TryLesson(TBData::LessonSeal)) { return; }
	if (Level > 1 && SkillPoints > 0 && GameTime - LevelToastTime < 20.f && TryLesson(TBData::LessonLevel)) { return; }
	if (GetClassTier() > 0 && CanPromote() && TryLesson(TBData::LessonClass)) { return; }
	if (Bag.Num() > 0 && GameTime - LootTime > 1.5f && GameTime - LootTime < 20.f) { TryLesson(TBData::LessonLoot); }
}

// ================================================================== okno śmierci

bool ATBTowerGame::CanReturnFromDeath() const
{
	return bStory || LastCheckpointFloor > 0;
}

int32 ATBTowerGame::GetReturnFloor() const
{
	return bStory ? ResumeFloor() : LastCheckpointFloor;
}

void ATBTowerGame::OpenDeathWindow()
{
	// cena powrotu ustala się od razu, żeby gracz widział ją przed wyborem
	Health = 0.f;
	DeathGold = Gold / 5;
	DeathXp = FMath::Min(Xp, GetXpToNext() / 5);
	DeathBag = Bag.Num();
	DeathSlot = -1;
	const ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>();
	if (DeathBag == 0 && GameMode && GameMode->GetSettings().Difficulty > 0)
	{
		// pusty plecak: wieża zabiera jedną rzecz, którą masz na sobie
		TArray<int32> Worn;
		for (int32 Slot = 0; Slot < TBData::SlotCount; ++Slot)
		{
			if (Equipped[Slot].bValid)
			{
				Worn.Add(Slot);
			}
		}
		if (Worn.Num() > 0)
		{
			DeathSlot = Worn[Random.RandRange(0, Worn.Num() - 1)];
		}
	}
	DeathDelay = 0.f;
	OpenScreen(ETBMenu::Death);
	if (bStory)
	{
		Sfx(TEXT("gameover"));
	}
}

void ATBTowerGame::ReturnFromDeath()
{
	if (OpenMenu != ETBMenu::Death || !CanReturnFromDeath())
	{
		return;
	}
	OpenMenu = ETBMenu::None;
	Bag.Reset();
	if (DeathSlot >= 0)
	{
		Equipped[DeathSlot] = FTBItem();
		GiveStarterOffhand();   // łotrzyk i strzelec zawsze mają czym machać w drugiej ręce
		bOffhandStowed = IsOffhandStowed();
	}
	if (ATBGameMode* GameMode = GetWorld()->GetAuthGameMode<ATBGameMode>())
	{
		GameMode->ReviveRun();
	}
	StoryRespawn();
	SaveStory();
}

void ATBTowerGame::UpdateDeath(float Dt)
{
	// w trybie bez końca bohater najpierw pada, a okno wyjeżdża chwilę później
	if (OpenMenu == ETBMenu::None && !IsAlive())
	{
		DeathDelay += Dt;
		if (DeathDelay > 0.7f)
		{
			OpenDeathWindow();
		}
	}
}
