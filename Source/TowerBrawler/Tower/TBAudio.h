// Tower Brawler – dźwięki i muzyka. Pliki WAV z folderu GameSounds są wczytywane w trakcie gry
// (bez importu w edytorze) i odtwarzane przez proceduralne fale dźwiękowe.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "TBAudio.generated.h"

class UAudioComponent;
class USoundWaveProcedural;

UCLASS()
class UTBAudio : public UObject
{
	GENERATED_BODY()

public:
	void Init(UWorld* InWorld);
	void Tick();

	/** Efekt dźwiękowy. Jitter = losowa zmiana wysokości (0.05 = ±5%). */
	void Play(FName Name, float Volume = 1.f, float Jitter = 0.04f);

	/** Muzyka w pętli; NAME_None wycisza. */
	void SetMusic(FName Name);

	void SetVolumes(float InMaster, float InMusic, float InSfx);

	static UTBAudio* Get(const UObject* WorldContext);

private:
	struct FClip
	{
		TArray<uint8> Pcm;      // 16 bit, little endian
		int32 SampleRate = 22050;
		int32 Channels = 1;
		float Duration = 0.f;
	};

	bool LoadWav(const FString& File, FClip& Out) const;
	USoundWaveProcedural* MakeWave(const FClip& Clip, bool bLoop);

	TMap<FName, FClip> Clips;
	TMap<FName, double> LastPlayed;

	struct FVoice
	{
		TWeakObjectPtr<UAudioComponent> Component;
		double EndTime = 0.0;
	};
	TArray<FVoice> Voices;

	UPROPERTY()
	TObjectPtr<UAudioComponent> MusicComponent;

	UPROPERTY()
	TObjectPtr<USoundWaveProcedural> MusicWave;

	FName CurrentMusic;
	TWeakObjectPtr<UWorld> World;
	float Master = 0.8f;
	float MusicVolume = 0.6f;
	float SfxVolume = 0.8f;
	FRandomStream Random;
};
