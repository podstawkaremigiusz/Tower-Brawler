// Tower Brawler – zapis rekordów i ustawień między uruchomieniami gry.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "TBSaveGame.generated.h"

/** Ustawienia z menu (głośność, tekst, efekty). */
USTRUCT()
struct FTBSettings
{
	GENERATED_BODY()

	UPROPERTY() float MasterVolume = 0.8f;
	UPROPERTY() float MusicVolume = 0.55f;
	UPROPERTY() float SfxVolume = 0.8f;
	UPROPERTY() float TextScale = 1.25f;
	UPROPERTY() bool bDamageNumbers = true;
	UPROPERTY() bool bScreenShake = true;
	UPROPERTY() bool bFullscreen = false;
	UPROPERTY() bool bShowHints = true;
	UPROPERTY() bool bCrt = true;          // efekt starego monitora
	UPROPERTY() bool bRetroPixels = true;  // świat w rozdzielczości 480x270
	UPROPERTY() int32 Tutorial = 0;        // 0 jeszcze nie pytano, 1 włączony, 2 wyłączony
	UPROPERTY() int32 LessonsSeen = 0;     // bity: które karty samouczka już były
	UPROPERTY() int32 RunMode = 0;         // 0 bez końca (rekordy), 1 fabuła
	UPROPERTY() int32 Difficulty = 1;      // 0 spacerek, 1 normalny, 2 trudny, 3 szalony
};

UCLASS()
class UTBSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Najwyższe piętro osiągnięte kiedykolwiek. */
	UPROPERTY()
	int32 BestFloor = 0;

	/** Najlepszy wynik (piętra x 10 + suma kwadratów combo). */
	UPROPERTY()
	int32 BestScore = 0;

	UPROPERTY()
	bool bHasSettings = false;

	/** Zapis fabuły z ostatniego punktu kontrolnego (cały ekwipunek, umiejętności, wybory). */
	UPROPERTY()
	TArray<uint8> StoryData;

	UPROPERTY()
	int32 StoryFloor = -1;

	/** Zobaczone zakończenia (bity 0-3). */
	UPROPERTY()
	int32 EndingsSeen = 0;

	UPROPERTY()
	FTBSettings Settings;
};
