// Tower Brawler – zasady runu: piętra, etapy, wynik, rekordy, koniec gry.
#include "TBGameMode.h"

#include "TBAudio.h"
#include "TBHUD.h"
#include "TBPlayerPawn.h"
#include "TBSaveGame.h"
#include "TBTowerGame.h"

#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UObject/Package.h"

namespace
{
	const TCHAR* TBSaveSlot = TEXT("TowerBrawler_Records");
}

ATBGameMode::ATBGameMode()
{
	DefaultPawnClass = ATBPlayerPawn::StaticClass();
	HUDClass = ATBHUD::StaticClass();
	PrimaryActorTick.bCanEverTick = true;
}

void ATBGameMode::BeginPlay()
{
	Super::BeginPlay();

	LoadRecords();

	Audio = NewObject<UTBAudio>(this);
	Audio->Init(GetWorld());

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	TowerGame = GetWorld()->SpawnActor<ATBTowerGame>(ATBTowerGame::StaticClass(), FTransform::Identity, Params);
	if (TowerGame)
	{
		TowerGame->ScrollStartFloor = ScrollStartFloor;
		// Po "Zagraj jeszcze raz" od razu gramy, w pozostałych przypadkach najpierw menu główne.
		if (!UGameplayStatics::HasOption(OptionsString, TEXT("skiptitle")))
		{
			TowerGame->OpenScreen(ETBMenu::Title);
		}
		else
		{
			TowerGame->LeaveTitle();   // nowy run: od razu wybór pierwszej klasy
		}
	}
	ApplySettings();
}

void ATBGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Audio)
	{
		return;
	}
	Audio->Tick();
	FName Music = TEXT("music_tower");
	if (TowerGame && TowerGame->GetOpenMenu() == ETBMenu::Title)
	{
		Music = TEXT("music_menu");
	}
	else if (TowerGame && (TowerGame->GetOpenMenu() == ETBMenu::Scene || TowerGame->GetOpenMenu() == ETBMenu::Victory))
	{
		Music = TEXT("music_story");
	}
	else if (bGameOver || (TowerGame && TowerGame->GetOpenMenu() == ETBMenu::Death))
	{
		Music = NAME_None;
	}
	else if (TowerGame && TowerGame->IsBossActive())
	{
		Music = TowerGame->GetAllyType() >= 0 ? TEXT("music_final") : TEXT("music_boss");
	}
	else if (TowerGame && (TowerGame->IsInRoom() || TowerGame->GetZone() >= TBData::ZoneShroom))
	{
		Music = TEXT("music_crazy");
	}
	else if (TowerGame && TowerGame->GetZone() >= TBData::ZoneLava)
	{
		Music = TEXT("music_lava");
	}
	Audio->SetMusic(Music);
}

void ATBGameMode::ApplySettings()
{
	if (Audio)
	{
		Audio->SetVolumes(Settings.MasterVolume, Settings.MusicVolume, Settings.SfxVolume);
	}
	// tryb okna zmieniamy tylko w samodzielnej grze (w edytorze okno należy do edytora)
	if (!GIsEditor && GEngine)
	{
		if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
		{
			const EWindowMode::Type Wanted = Settings.bFullscreen ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed;
			if (UserSettings->GetFullscreenMode() != Wanted || !bAppliedWindowMode)
			{
				UserSettings->SetFullscreenMode(Wanted);
				UserSettings->ApplySettings(false);
				bAppliedWindowMode = true;
			}
		}
	}
}

void ATBGameMode::ReturnToTitle()
{
	UGameplayStatics::OpenLevel(this, FName(*UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName())));   // pełna nazwa mapy: działa też w spakowanej grze
}

void ATBGameMode::QuitGame()
{
	SaveRecords();
	UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
}

void ATBGameMode::ReportLanding(int32 Floor)
{
	if (!bGameOver)
	{
		HighestFloor = FMath::Max(HighestFloor, Floor);
	}
}

int32 ATBGameMode::GetScore() const
{
	// trudniejszy poziom = więcej punktów
	const TBData::FDifficultyDef& Def = TBData::Difficulties[FMath::Clamp(Settings.Difficulty, 0, TBData::DifficultyCount - 1)];
	return FMath::RoundToInt((HighestFloor * 10 + ComboScore) * Def.Score);
}

void ATBGameMode::AddComboScore(int32 Combo)
{
	if (!bGameOver)
	{
		ComboScore += Combo * Combo;
	}
}

void ATBGameMode::GameOver()
{
	if (bGameOver)
	{
		return;
	}
	bGameOver = true;
	GameOverTime = GetWorld()->GetTimeSeconds();
	if (Audio)
	{
		Audio->Play(TEXT("gameover"), 1.f, 0.f);
	}

	if (HighestFloor > BestFloor || GetScore() > BestScore)
	{
		bNewRecord = true;
		BestFloor = FMath::Max(BestFloor, HighestFloor);
		BestScore = FMath::Max(BestScore, GetScore());
		SaveRecords();
	}
}

void ATBGameMode::ReviveRun()
{
	// powrót do obozu: rekord zostaje zapisany, a wspinaczka trwa dalej
	bGameOver = false;
	bNewRecord = false;
}

void ATBGameMode::RestartRun()
{
	UGameplayStatics::OpenLevel(this, FName(*UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName())), true, TEXT("skiptitle"));
}

void ATBGameMode::StoreStory(const TArray<uint8>& Data, int32 Floor)
{
	StoryData = Data;
	StoryFloor = Floor;
	SaveRecords();
}

void ATBGameMode::ClearStory()
{
	StoryData.Reset();
	StoryFloor = -1;
	SaveRecords();
}

void ATBGameMode::MarkEnding(int32 Ending)
{
	EndingsSeen |= 1 << Ending;
	SaveRecords();
}

void ATBGameMode::LoadRecords()
{
	if (UTBSaveGame* Save = Cast<UTBSaveGame>(UGameplayStatics::LoadGameFromSlot(TBSaveSlot, 0)))
	{
		BestFloor = Save->BestFloor;
		BestScore = Save->BestScore;
		StoryData = Save->StoryData;
		StoryFloor = Save->StoryFloor;
		EndingsSeen = Save->EndingsSeen;
		if (Save->bHasSettings)
		{
			Settings = Save->Settings;
		}
	}
}

void ATBGameMode::SaveRecords()
{
	if (UTBSaveGame* Save = Cast<UTBSaveGame>(UGameplayStatics::CreateSaveGameObject(UTBSaveGame::StaticClass())))
	{
		Save->BestFloor = BestFloor;
		Save->BestScore = BestScore;
		Save->StoryData = StoryData;
		Save->StoryFloor = StoryFloor;
		Save->EndingsSeen = EndingsSeen;
		Save->bHasSettings = true;
		Save->Settings = Settings;
		UGameplayStatics::SaveGameToSlot(Save, TBSaveSlot, 0);
	}
}
