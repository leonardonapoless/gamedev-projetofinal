#include "Actors/MenuMusicPlayerActor.h"

#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"

namespace
{
	bool ParsePcmWav16(const TArray<uint8>& Bytes, TArray<int16>& OutSamples, int32& OutSampleRate, int32& OutNumChannels)
	{
		if (Bytes.Num() < 44)
		{
			return false;
		}
		const uint8* Data = Bytes.GetData();
		if (FMemory::Memcmp(Data, "RIFF", 4) != 0 || FMemory::Memcmp(Data + 8, "WAVE", 4) != 0)
		{
			return false;
		}

		bool bFoundFmt = false;
		bool bFoundData = false;
		uint16 AudioFormat = 0;
		uint16 NumCh = 0;
		uint32 SampleRate = 0;
		uint16 BitsPerSample = 0;
		int32 DataOffset = 0;
		int32 DataSize = 0;

		int32 Offset = 12;
		while (Offset + 8 <= Bytes.Num())
		{
			uint32 ChunkSize = 0;
			FMemory::Memcpy(&ChunkSize, Data + Offset + 4, sizeof(uint32));
			const int32 PayloadStart = Offset + 8;
			const int32 SafeSize = FMath::Min<int32>(static_cast<int32>(ChunkSize), Bytes.Num() - PayloadStart);

			if (FMemory::Memcmp(Data + Offset, "fmt ", 4) == 0 && SafeSize >= 16)
			{
				FMemory::Memcpy(&AudioFormat, Data + PayloadStart, sizeof(uint16));
				FMemory::Memcpy(&NumCh, Data + PayloadStart + 2, sizeof(uint16));
				FMemory::Memcpy(&SampleRate, Data + PayloadStart + 4, sizeof(uint32));
				FMemory::Memcpy(&BitsPerSample, Data + PayloadStart + 14, sizeof(uint16));
				bFoundFmt = true;
			}
			else if (FMemory::Memcmp(Data + Offset, "data", 4) == 0 && SafeSize > 0)
			{
				DataOffset = PayloadStart;
				DataSize = SafeSize;
				bFoundData = true;
			}

			const int32 Advance = static_cast<int32>(ChunkSize) + (static_cast<int32>(ChunkSize) & 1);
			if (Advance <= 0)
			{
				break;
			}
			Offset = PayloadStart + Advance;
		}

		if (!bFoundFmt || !bFoundData || AudioFormat != 1 || BitsPerSample != 16 || NumCh == 0 || SampleRate == 0)
		{
			return false;
		}

		const int32 SampleCount = DataSize / static_cast<int32>(sizeof(int16));
		OutSamples.SetNumUninitialized(SampleCount);
		FMemory::Memcpy(OutSamples.GetData(), Data + DataOffset, SampleCount * static_cast<int32>(sizeof(int16)));
		OutSampleRate = static_cast<int32>(SampleRate);
		OutNumChannels = static_cast<int32>(NumCh);
		return SampleCount > 0;
	}
}

void UMenuLoopSoundWave::InitializeFromWav(
	const TArray<int16>& RawPCM,
	int32 InSampleRate,
	int32 InNumChannels,
	float LoopStartSec,
	float LoopEndSec,
	float CrossfadeSec)
{
	FScopeLock Lock(&DataLock);

	FirstPassSamples.Reset();
	LoopSamples.Reset();
	SampleCursor = 0;
	bInLoop = false;
	bInitialized = false;

	if (RawPCM.Num() == 0 || InSampleRate <= 0 || InNumChannels <= 0)
	{
		return;
	}

	const int32 TotalFrames = RawPCM.Num() / InNumChannels;
	if (TotalFrames < 4)
	{
		return;
	}

	const int32 StartFrame = FMath::Clamp(FMath::RoundToInt(LoopStartSec * static_cast<float>(InSampleRate)), 0, TotalFrames - 2);
	const int32 EndFrame = FMath::Clamp(FMath::RoundToInt(LoopEndSec * static_cast<float>(InSampleRate)), StartFrame + 1, TotalFrames);
	const int32 LoopFrames = EndFrame - StartFrame;

	// Use audio just past EndFrame to equal-power crossfade cleanly into LoopStart without tempo drift
	const int32 AvailableTailFrames = TotalFrames - EndFrame;
	const int32 DesiredFadeFrames = FMath::RoundToInt(FMath::Max(0.0f, CrossfadeSec) * static_cast<float>(InSampleRate));
	const int32 FadeFrames = FMath::Clamp(DesiredFadeFrames, 0, FMath::Min(LoopFrames / 4, AvailableTailFrames));

	FirstPassSamples.SetNumUninitialized(EndFrame * InNumChannels);
	FMemory::Memcpy(FirstPassSamples.GetData(), RawPCM.GetData(), FirstPassSamples.Num() * sizeof(int16));

	LoopSamples.SetNumUninitialized(LoopFrames * InNumChannels);
	FMemory::Memcpy(LoopSamples.GetData(), RawPCM.GetData() + (StartFrame * InNumChannels), LoopSamples.Num() * sizeof(int16));

	for (int32 Frame = 0; Frame < FadeFrames; ++Frame)
	{
		const float Alpha = (static_cast<float>(Frame) + 0.5f) / static_cast<float>(FadeFrames);
		const float InGain = FMath::Sin(Alpha * HALF_PI);
		const float OutGain = FMath::Cos(Alpha * HALF_PI);

		for (int32 Ch = 0; Ch < InNumChannels; ++Ch)
		{
			const float HeadSample = static_cast<float>(RawPCM[(StartFrame + Frame) * InNumChannels + Ch]);
			const float TailSample = static_cast<float>(RawPCM[(EndFrame + Frame) * InNumChannels + Ch]);
			const int32 Mixed = FMath::RoundToInt(HeadSample * InGain + TailSample * OutGain);
			LoopSamples[Frame * InNumChannels + Ch] = static_cast<int16>(FMath::Clamp(Mixed, -32768, 32767));
		}
	}

	SetSampleRate(InSampleRate);
	NumChannels = InNumChannels;
	Duration = INDEFINITELY_LOOPING_DURATION;
	SoundGroup = SOUNDGROUP_Music;
	bLooping = false;
	bProcedural = true;
	bInitialized = true;
}

int32 UMenuLoopSoundWave::GeneratePCMData(uint8* PCMData, const int32 SamplesNeeded)
{
	if (!PCMData || SamplesNeeded <= 0)
	{
		return 0;
	}

	FScopeLock Lock(&DataLock);
	if (!bInitialized || LoopSamples.Num() == 0)
	{
		FMemory::Memzero(PCMData, SamplesNeeded * sizeof(int16));
		return SamplesNeeded * sizeof(int16);
	}

	int16* OutPtr = reinterpret_cast<int16*>(PCMData);
	int32 Remaining = SamplesNeeded;

	while (Remaining > 0)
	{
		const TArray<int16>& ActiveBuf = bInLoop ? LoopSamples : FirstPassSamples;
		if (ActiveBuf.Num() == 0)
		{
			bInLoop = true;
			SampleCursor = 0;
			continue;
		}

		const int32 Available = ActiveBuf.Num() - SampleCursor;
		const int32 Chunk = FMath::Min(Remaining, Available);
		if (Chunk > 0)
		{
			FMemory::Memcpy(OutPtr, ActiveBuf.GetData() + SampleCursor, Chunk * sizeof(int16));
			OutPtr += Chunk;
			SampleCursor += Chunk;
			Remaining -= Chunk;
		}

		if (SampleCursor >= ActiveBuf.Num())
		{
			bInLoop = true;
			SampleCursor = 0;
		}
	}

	return SamplesNeeded * sizeof(int16);
}

AMenuMusicPlayerActor::AMenuMusicPlayerActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	AudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("AudioComponent"));
	AudioComponent->SetupAttachment(Root);
	AudioComponent->bAutoActivate = false;
	AudioComponent->bIsUISound = true;
}

void AMenuMusicPlayerActor::BeginPlay()
{
	Super::BeginPlay();

	if (!AudioComponent)
	{
		return;
	}

	FString ResolvedPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), WavFileRelativePath));
	if (!FPaths::FileExists(ResolvedPath))
	{
		const FString FallbackPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Audio"), FPaths::GetCleanFilename(WavFileRelativePath)));
		if (FPaths::FileExists(FallbackPath))
		{
			ResolvedPath = FallbackPath;
		}
	}

	TArray<uint8> WavBytes;
	if (!FFileHelper::LoadFileToArray(WavBytes, *ResolvedPath))
	{
		UE_LOG(LogTemp, Error, TEXT("MenuMusicPlayer: Could not read WAV file at '%s'"), *ResolvedPath);
		return;
	}

	TArray<int16> RawPCM;
	int32 SampleRate = 0;
	int32 NumChannels = 0;
	if (!ParsePcmWav16(WavBytes, RawPCM, SampleRate, NumChannels))
	{
		UE_LOG(LogTemp, Error, TEXT("MenuMusicPlayer: Unsupported or corrupt 16-bit PCM WAV '%s'"), *ResolvedPath);
		return;
	}

	LoopSoundWave = NewObject<UMenuLoopSoundWave>(this);
	if (!LoopSoundWave)
	{
		return;
	}

	if (USoundClass* MusicClass = LoadObject<USoundClass>(nullptr, TEXT("/Game/Audio/SC_Class_Musica.SC_Class_Musica")))
	{
		LoopSoundWave->SoundClassObject = MusicClass;
	}

	LoopSoundWave->InitializeFromWav(RawPCM, SampleRate, NumChannels, LoopStartSeconds, LoopEndSeconds, CrossfadeSeconds);

	AudioComponent->SetSound(LoopSoundWave);
	AudioComponent->SetVolumeMultiplier(Volume);
	AudioComponent->Play(0.0f);

	const float RawDuration = static_cast<float>(RawPCM.Num() / FMath::Max(1, NumChannels)) / static_cast<float>(FMath::Max(1, SampleRate));
	UE_LOG(LogTemp, Display, TEXT("MenuMusicPlayer: Loaded '%s' (%.3fs, %dHz, %dch) | Cut [%.3fs -> %.3fs] | Crossfade %.0fms"),
		*FPaths::GetCleanFilename(ResolvedPath), RawDuration, SampleRate, NumChannels, LoopStartSeconds, LoopEndSeconds, CrossfadeSeconds * 1000.0f);
}

void AMenuMusicPlayerActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(AudioComponent) && AudioComponent->IsPlaying())
	{
		AudioComponent->Stop();
	}
	Super::EndPlay(EndPlayReason);
}
