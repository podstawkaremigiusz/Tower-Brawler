// Tower Brawler – zasady runu: piętra, etapy, wynik, rekordy, koniec gry.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TBSaveGame.h"
#include "TBGameMode.generated.h"

class ATBTowerGame;
class UTBAudio;

UCLASS()
class ATBGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATBGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Od tego piętra ekran zaczyna sam przewijać się w górę. */
	UPROPERTY(EditDefaultsOnly, Category = "Tower")
	int32 ScrollStartFloor = 5;

	/** Liczba pięter w jednym etapie (na końcu etapu w kolejnych krokach będzie boss). */
	UPROPERTY(EditDefaultsOnly, Category = "Tower")
	int32 FloorsPerStage = 100;

	void ReportLanding(int32 Floor);
	void AddComboScore(int32 Combo);
	void GameOver();
	void RestartRun();
	void ReviveRun();
	void ReturnToTitle();
	void QuitGame();

	const FTBSettings& GetSettings() const { return Settings; }
	FTBSettings& EditSettings() { return Settings; }
	void ApplySettings();
	void SaveSettings() { SaveRecords(); }
	UTBAudio* GetAudio() const { return Audio; }

	bool HasStorySave() const { return StoryFloor >= 0 && StoryData.Num() > 0; }
	int32 GetStoryFloor() const { return StoryFloor; }
	const TArray<uint8>& GetStoryData() const { return StoryData; }
	void StoreStory(const TArray<uint8>& Data, int32 Floor);
	void ClearStory();
	void MarkEnding(int32 Ending);
	int32 GetEndingsSeen() const { return EndingsSeen; }

	bool IsGameOver() const { return bGameOver; }
	float GetGameOverTime() const { return GameOverTime; }
	bool HasScrollStarted() const { return HighestFloor >= ScrollStartFloor; }
	int32 GetHighestFloor() const { return HighestFloor; }
	int32 GetStage() const { return HighestFloor / FMath::Max(1, FloorsPerStage) + 1; }
	int32 GetScore() const;
	int32 GetBestFloor() const { return BestFloor; }
	int32 GetBestScore() const { return BestScore; }
	bool IsNewRecord() const { return bNewRecord; }

	ATBTowerGame* GetTowerGame() const { return TowerGame; }

private:
	void LoadRecords();
	void SaveRecords();

	UPROPERTY()
	TObjectPtr<ATBTowerGame> TowerGame;

	UPROPERTY()
	TObjectPtr<UTBAudio> Audio;

	FTBSettings Settings;
	bool bAppliedWindowMode = false;

	int32 HighestFloor = 0;
	int32 ComboScore = 0;
	int32 BestFloor = 0;
	int32 BestScore = 0;
	TArray<uint8> StoryData;
	int32 StoryFloor = -1;
	int32 EndingsSeen = 0;
	bool bGameOver = false;
	bool bNewRecord = false;
	float GameOverTime = 0.f;
};
