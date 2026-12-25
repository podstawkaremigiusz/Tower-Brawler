// Tower Brawler – dźwięki i muzyka.
#include "TBAudio.h"

#include "TBGameMode.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
	constexpr int32 MaxVoices = 28;

	int32 ReadU32(const TArray<uint8>& Data, int32 Offset)
	{
		return Data[Offset] | (Data[Offset + 1] << 8) | (Data[Offset + 2] << 16) | (Data[Offset + 3] << 24);
	}

	int32 ReadU16(const TArray<uint8>& Data, int32 Offset)
	{
		return Data[Offset] | (Data[Offset + 1] << 8);
	}
}

UTBAudio* UTBAudio::Get(const UObject* WorldContext)
{
	const UWorld* InWorld = WorldContext ? WorldContext->GetWorld() : nullptr;
	const ATBGameMode* GameMode = InWorld ? InWorld->GetAuthGameMode<ATBGameMode>() : nullptr;
	return GameMode ? GameMode->GetAudio() : nullptr;
}

void UTBAudio::Init(UWorld* InWorld)
{
	World = InWorld;
	Random.Initialize(1234);

	const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("GameSounds"));
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Folder / TEXT("*.wav")), true, false);
	for (const FString& File : Files)
	{
		FClip Clip;
		if (LoadWav(Folder / File, Clip))
		{
			Clips.Add(FName(*FPaths::GetBaseFilename(File)), MoveTemp(Clip));
		}
	}
	UE_LOG(LogTemp, Log, TEXT("TowerBrawler: wczytano %d dzwiekow z %s"), Clips.Num(), *Folder);
}

bool UTBAudio::LoadWav(const FString& File, FClip& Out) const
{
	TArray<uint8> Data;
	if (!FFileHelper::LoadFileToArray(Data, *File) || Data.Num() < 44)
	{
		return false;
	}
	if (FMemory::Memcmp(Data.GetData(), "RIFF", 4) != 0 || FMemory::Memcmp(Data.GetData() + 8, "WAVE", 4) != 0)
	{
		return false;
	}
	int32 Offset = 12;
	int32 Bits = 0;
	bool bHasFormat = false;
	while (Offset + 8 <= Data.Num())
	{
		const int32 ChunkSize = ReadU32(Data, Offset + 4);
		const uint8* Id = Data.GetData() + Offset;
		const int32 Body = Offset + 8;
		if (FMemory::Memcmp(Id, "fmt ", 4) == 0 && Body + 16 <= Data.Num())
		{
			const int32 Format = ReadU16(Data, Body);
			Out.Channels = ReadU16(Data, Body + 2);
			Out.SampleRate = ReadU32(Data, Body + 4);
			Bits = ReadU16(Data, Body + 14);
			bHasFormat = Format == 1 && Bits == 16 && Out.Channels >= 1 && Out.Channels <= 2;
		}
		else if (FMemory::Memcmp(Id, "data", 4) == 0 && bHasFormat)
		{
			const int32 Size = FMath::Min(ChunkSize, Data.Num() - Body);
			Out.Pcm.Append(Data.GetData() + Body, Size);
			Out.Duration = static_cast<float>(Size) / (2.f * Out.Channels * Out.SampleRate);
			return Size > 0;
		}
		Offset = Body + ChunkSize + (ChunkSize & 1);
	}
	return false;
}

USoundWaveProcedural* UTBAudio::MakeWave(const FClip& Clip, bool bLoop)
{
	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
	Wave->SetSampleRate(Clip.SampleRate);
	Wave->NumChannels = Clip.Channels;
	Wave->SoundGroup = SOUNDGROUP_Default;
	Wave->bLooping = false;
	if (!bLoop)
	{
		Wave->Duration = Clip.Duration;
	}
	Wave->QueueAudio(Clip.Pcm.GetData(), Clip.Pcm.Num());
	if (bLoop)
	{
		Wave->QueueAudio(Clip.Pcm.GetData(), Clip.Pcm.Num());
	}
	return Wave;
}

void UTBAudio::Play(FName Name, float Volume, float Jitter)
{
	UWorld* InWorld = World.Get();
	const FClip* Clip = Clips.Find(Name);
	if (!InWorld || !Clip || Master * SfxVolume <= 0.001f)
	{
		return;
	}
	// ten sam dźwięk nie częściej niż co 40 ms (np. kilka trafień naraz)
	const double Now = InWorld->GetRealTimeSeconds();
	if (const double* Last = LastPlayed.Find(Name))
	{
		if (Now - *Last < 0.04)
		{
			return;
		}
	}
	Voices.RemoveAll([](const FVoice& Voice) { return !Voice.Component.IsValid(); });
	if (Voices.Num() >= MaxVoices)
	{
		return;
	}
	LastPlayed.Add(Name, Now);

	const float Pitch = 1.f + Random.FRandRange(-Jitter, Jitter);
	USoundWaveProcedural* Wave = MakeWave(*Clip, false);
	UAudioComponent* Component = UGameplayStatics::SpawnSound2D(InWorld, Wave, Volume * Master * SfxVolume, Pitch, 0.f, nullptr, false, true);
	if (Component)
	{
		Voices.Add({ Component, Now + Clip->Duration / FMath::Max(0.5f, Pitch) + 0.1 });
	}
}

void UTBAudio::SetMusic(FName Name)
{
	if (Name == CurrentMusic)
	{
		return;
	}
	CurrentMusic = Name;
	if (MusicComponent)
	{
		MusicComponent->FadeOut(0.6f, 0.f);
		MusicComponent = nullptr;
		MusicWave = nullptr;
	}
	UWorld* InWorld = World.Get();
	const FClip* Clip = Clips.Find(Name);
	if (!InWorld || !Clip)
	{
		return;
	}
	MusicWave = MakeWave(*Clip, true);
	MusicComponent = UGameplayStatics::SpawnSound2D(InWorld, MusicWave, Master * MusicVolume, 1.f, 0.f, nullptr, false, true);
	if (MusicComponent)
	{
		MusicComponent->FadeIn(0.8f, 1.f);
	}
}

void UTBAudio::SetVolumes(float InMaster, float InMusic, float InSfx)
{
	Master = FMath::Clamp(InMaster, 0.f, 1.f);
	MusicVolume = FMath::Clamp(InMusic, 0.f, 1.f);
	SfxVolume = FMath::Clamp(InSfx, 0.f, 1.f);
	if (MusicComponent)
	{
		MusicComponent->SetVolumeMultiplier(Master * MusicVolume);
	}
}

void UTBAudio::Tick()
{
	UWorld* InWorld = World.Get();
	if (!InWorld)
	{
		return;
	}
	// zatrzymanie efektów, które już się skończyły (fala proceduralna sama nie kończy dźwięku)
	const double Now = InWorld->GetRealTimeSeconds();
	for (FVoice& Voice : Voices)
	{
		if (Voice.Component.IsValid() && Now > Voice.EndTime)
		{
			Voice.Component->Stop();
			Voice.Component = nullptr;
		}
	}
	Voices.RemoveAll([](const FVoice& Voice) { return !Voice.Component.IsValid(); });

	// muzyka w pętli: dokładamy kolejny obieg, zanim bufor się skończy
	if (MusicWave && !CurrentMusic.IsNone())
	{
		if (const FClip* Clip = Clips.Find(CurrentMusic))
		{
			if (MusicWave->GetAvailableAudioByteCount() < Clip->SampleRate * 2 * Clip->Channels * 3)
			{
				MusicWave->QueueAudio(Clip->Pcm.GetData(), Clip->Pcm.Num());
			}
		}
	}
}
