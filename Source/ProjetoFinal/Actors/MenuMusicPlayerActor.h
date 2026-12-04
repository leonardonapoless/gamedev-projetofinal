#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Sound/SoundWaveProcedural.h"
#include "MenuMusicPlayerActor.generated.h"

class UAudioComponent;
class USceneComponent;

/** Procedural SoundWave streaming pre-cut 16-bit PCM with zero-gap, equal-power crossfade loop. */
UCLASS()
class PROJETOFINAL_API UMenuLoopSoundWave : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	void InitializeFromWav(
		const TArray<int16>& RawPCM,
		int32 InSampleRate,
		int32 InNumChannels,
		float LoopStartSec,
		float LoopEndSec,
		float CrossfadeSec);

	virtual int32 GeneratePCMData(uint8* PCMData, const int32 SamplesNeeded) override;

private:
	FCriticalSection DataLock;
	TArray<int16> FirstPassSamples;
	TArray<int16> LoopSamples;
	int32 SampleCursor = 0;
	bool bInLoop = false;
	bool bInitialized = false;
};

/** Seamless looping main menu music player reading menu-soundtrack.wav with editable cut points. */
UCLASS(Blueprintable)
class PROJETOFINAL_API AMenuMusicPlayerActor : public AActor
{
	GENERATED_BODY()

public:
	// =========================================================================
	// AJUSTE DO "CUT" DO LOOP DA MUSICA DO MENU (menu-soundtrack.wav - 14.2623s)
	// =========================================================================
	static constexpr float DefaultLoopStartSeconds = 0.000f;
	static constexpr float DefaultLoopEndSeconds   = 13.771f; // Corta a cauda final (14 ciclos exatos @ 122 BPM)
	static constexpr float DefaultCrossfadeSeconds = 0.025f;  // 25ms de micro-crossfade na emenda (zero click)

	AMenuMusicPlayerActor();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	USceneComponent* Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UAudioComponent* AudioComponent;

	UPROPERTY(Transient)
	UMenuLoopSoundWave* LoopSoundWave = nullptr;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Menu Music|Loop", meta=(ClampMin="0.0"))
	float LoopStartSeconds = DefaultLoopStartSeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Menu Music|Loop", meta=(ClampMin="0.1"))
	float LoopEndSeconds = DefaultLoopEndSeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Menu Music|Loop", meta=(ClampMin="0.0", ClampMax="0.5"))
	float CrossfadeSeconds = DefaultCrossfadeSeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Menu Music|Loop", meta=(ClampMin="0.0", ClampMax="2.0"))
	float Volume = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Menu Music|Loop")
	FString WavFileRelativePath = TEXT("menu-soundtrack.wav");
};
