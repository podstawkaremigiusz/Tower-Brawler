// Tower Brawler – głupie odzywki bohatera i potworów oraz wieża wyrastająca w pierwszej scenie.
#include "TBTowerGame.h"

#include "TBAudio.h"

namespace
{
	const TCHAR* const QuipLines[TBQuip::Count][8] = {
		/* Start */ { TEXT("Na szczyt! Ktoś widział windę?"), TEXT("Piętro pierwsze. Już mam dość."), TEXT("Mama mówiła: idź na prawnika."), TEXT("Wieżo, przyszedł twój koszmar!"), TEXT("Rozgrzewka: zrobiona. Prawie."), TEXT("Kto buduje bez poręczy?!"), TEXT("Dziś jest dzień nóg."), TEXT("Lecę po krowę!") },
		/* Idle */ { TEXT("Wysoko... Zbroja uwiera."), TEXT("Udaję, że myślę."), TEXT("To nie strach. To taktyka."), TEXT("Czy zostawiłem włączony piec?"), TEXT("Ładny kafelek."), TEXT("Halo? Gracz?"), TEXT("Odpoczywam. Agresywnie."), TEXT("Policzyłem cegły. Dużo.") },
		/* Hurt */ { TEXT("Ej! To moja ulubiona wątroba!"), TEXT("Auć. Zapisuję to sobie."), TEXT("To było niekulturalne!"), TEXT("W twarz? Serio?"), TEXT("Nie bolało. Bolało."), TEXT("Powiem mamie!"), TEXT("Łaskocze! Kłamię!"), TEXT("Mam ubezpieczenie? Nie mam.") },
		/* LowHealth */ { TEXT("Widzę światełko... To lawa."), TEXT("Potrzebuję mikstury. I tulenia."), TEXT("Zostały mi dwa zdrowia i duma."), TEXT("Krwawię stylowo."), TEXT("Zaraz będę duchem. Fajnie."), TEXT("Kot, zajmij się wszystkim..."), TEXT("To chyba była nerka."), TEXT("Czas na plan B. Jaki plan B?") },
		/* Kill */ { TEXT("Następny proszę!"), TEXT("Wyślę kwiaty."), TEXT("Pozdrów podłogę!"), TEXT("I tak miałeś brzydkie buty."), TEXT("Reklamacji nie przyjmuję."), TEXT("Ups. Nie ups."), TEXT("Lekcja latania gratis!"), TEXT("To było w samoobronie. Trochę.") },
		/* Streak */ { TEXT("Kto następny?! Kolejka!"), TEXT("Jestem nie do zatrzymania!"), TEXT("Hurtowo taniej!"), TEXT("Pięciu za jednym zamachem!"), TEXT("Ktoś to nagrywa?!"), TEXT("Nawet kot patrzy z podziwem!"), TEXT("Rozdaję bilety w dół!"), TEXT("Tak się bawi Kamionka!") },
		/* Splat */ { TEXT("Moje plecy... obie sztuki."), TEXT("Podłoga wygrała."), TEXT("No to od nowa..."), TEXT("Tak miało być."), TEXT("Sprawdzałem grawitację. Działa."), TEXT("Nikt tego nie widział."), TEXT("Lądowanie: dwa na dziesięć."), TEXT("Cześć, kafelku.") },
		/* Boss */ { TEXT("Duży jesteś. Mam drabinę."), TEXT("Do boju! Ty pierwszy!"), TEXT("Możemy o tym porozmawiać?"), TEXT("Im większy, tym głośniej spada!"), TEXT("Masz coś na zębach."), TEXT("O nie. O tak. O nie."), TEXT("Załatwmy to jak dorośli: kijem!"), TEXT("Umiem karate! Kłamię!") },
		/* Victory */ { TEXT("Zwycięstwo! Gdzie moje brawa?"), TEXT("I niech to będzie nauczka!"), TEXT("Kto tu teraz posprząta?"), TEXT("Wpiszę to do CV."), TEXT("Łatwizna. Trzęsą mi się nogi."), TEXT("Kot będzie dumny."), TEXT("Jeden zero dla Kamionki!"), TEXT("Mogę już zemdleć?") },
		/* Checkpoint */ { TEXT("Przerwa! Nogi strajkują."), TEXT("Chwila odpoczynku!"), TEXT("Zapisz grę, zapisz grę..."), TEXT("Czy jest tu gdzieś ławka?"), TEXT("Pachnie bezpieczeństwem. I zupą."), TEXT("Dalej nie ma windy."), TEXT("Kanapka? Nikt? Dobra."), TEXT("Podłoga! Prawdziwa podłoga!") },
		/* Spikes */ { TEXT("Kolce! W stopę!"), TEXT("Kto to tu położył?!"), TEXT("Akupunktura gratis!"), TEXT("Au! Moje drugie ulubione kolano!"), TEXT("Trzeba było patrzeć w dół."), TEXT("Nowa dziurka w bucie!"), TEXT("Aua, aua, aua!"), TEXT("Podłoga gryzie!") },
		/* Fire */ { TEXT("Gorąco! Gorąco!"), TEXT("Pachnę jak grill!"), TEXT("Brwi! Moje brwi!"), TEXT("Średnio wysmażony, proszę!"), TEXT("Kto podkręcił ogrzewanie?!"), TEXT("Jestem dosłownie w ogniu!"), TEXT("Pośladki! Płoną!"), TEXT("Smalec, nie bohater!") },
		/* Parry */ { TEXT("Nie tym razem!"), TEXT("Tarcza mówi: nie."), TEXT("Zwrot do nadawcy!"), TEXT("Czytam cię jak ulotkę!"), TEXT("Za wolno, kolego!"), TEXT("Hop! I po ciosie."), TEXT("Odmawiam bólu!"), TEXT("Ćwiczyłem to przed lustrem!") } };

	const TCHAR* const MobLines[14] = { TEXT("Stój! Bilet do kontroli!"), TEXT("Mam trójkę dzieci!"), TEXT("Płacą mi od ciosu!"), TEXT("Nic osobistego!"), TEXT("Szef patrzy, przepraszam!"), TEXT("Bu!"), TEXT("Za krowę!"),
		TEXT("To mój pierwszy dzień!"), TEXT("Oddawaj kanapkę!"), TEXT("Zaraz będzie bolało!"), TEXT("Ładna peleryna. Była."), TEXT("Mam to w umowie!"), TEXT("Nie patrz tak na mnie!"), TEXT("Uwaga, biję!") };
}

void ATBTowerGame::Quip(uint8 Kind, float Chance, float Cooldown)
{
	if (Kind >= TBQuip::Count || GameTime - LastQuipTime < Cooldown || Random.FRand() > Chance)
	{
		return;
	}
	int32 Line = Random.RandRange(0, 7);
	if (Kind * 8 + Line == LastQuipLine)
	{
		Line = (Line + 1) % 8;   // nigdy dwa razy tego samego pod rząd
	}
	LastQuipLine = Kind * 8 + Line;
	LastQuipTime = GameTime;
	Speak(QuipLines[Kind][Line]);
}

void ATBTowerGame::MobQuip(const FTBEnemy& Enemy)
{
	if (GameTime - MobSpeechTime < 8.f || Enemy.bFriendly || Random.FRand() > 0.22f)
	{
		return;
	}
	MobSpeech = MobLines[Random.RandRange(0, 13)];
	MobSpeechId = Enemy.Id;
	MobSpeechTime = GameTime;
}

float ATBTowerGame::TowerRiseAt(float Seconds)
{
	// sześć szarpnięć co 0,55 s, każde szybko rusza i na chwilę staje
	const float Steps = FMath::Clamp((Seconds - 0.9f) / 0.55f, 0.f, 6.f);
	const float Whole = FMath::FloorToFloat(Steps);
	const float Part = FMath::Clamp((Steps - Whole) / 0.7f, 0.f, 1.f);
	return FMath::Min(1.f, (Whole + Part * Part * (3.f - 2.f * Part)) / 6.f);
}

void ATBTowerGame::UpdateTowerRise(float Dt, int32 Who)
{
	if (SceneId != TBData::SceneIntro || TowerTime < 0.f)
	{
		return;
	}
	const float Before = TowerTime;
	TowerTime += Dt;
	for (int32 Jerk = 0; Jerk < 6; ++Jerk)
	{
		const float Moment = 0.9f + 0.55f * Jerk;
		if (Before < Moment && TowerTime >= Moment)
		{
			SceneShake = 0.9f;
			Sfx(TEXT("boss_slam"), 0.6f, 0.15f);
		}
	}
	if (Before < 4.35f && TowerTime >= 4.35f)
	{
		SceneShake = 1.f;
		Sfx(TEXT("thunder"));
		Sfx(TEXT("boss_roar"), 0.9f);
	}
	// kamera jedzie w górę za krową, ale tylko wtedy, gdy mówi narrator
	const float Climb = FMath::Clamp((TowerRiseAt(TowerTime) - 0.3f) / 0.7f, 0.f, 1.f);
	const float Target = Who == 0 ? Climb : 0.f;
	ScenePan += (Target - ScenePan) * FMath::Min(1.f, Dt * 3.2f);
}
