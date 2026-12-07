#include "Actors/MenuDioramaControllerActor.h"

#include "Camera/CameraActor.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"

AMenuDioramaControllerActor::AMenuDioramaControllerActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;
}

void AMenuDioramaControllerActor::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		SetActorTickEnabled(false);
		return;
	}

	// Cache Camera_Menu once (no runtime searches in Tick)
	for (TActorIterator<ACameraActor> It(World); It; ++It)
	{
		ACameraActor* Cam = *It;
		if (IsValid(Cam) && (Cam->GetName().Contains(TEXT("Menu")) || !MenuCamera.IsValid()))
		{
			MenuCamera = Cam;
			BaseCameraLocation = Cam->GetActorLocation();
			BaseCameraRotation = Cam->GetActorRotation();
			if (Cam->GetName().Contains(TEXT("Menu")))
			{
				break;
			}
		}
	}

	// Cache warm flickering point lights in the menu diorama
	int32 LightIdx = 0;
	for (TActorIterator<APointLight> It(World); It; ++It)
	{
		APointLight* PL = *It;
		if (!IsValid(PL))
		{
			continue;
		}
		UPointLightComponent* PLC = Cast<UPointLightComponent>(PL->GetLightComponent());
		if (!IsValid(PLC))
		{
			continue;
		}

		const FString Name = PL->GetName();
		const bool bIsBrazier = Name.Contains(TEXT("Brazier"));
		const bool bIsLamp = Name.Contains(TEXT("Lamp")) || Name.Contains(TEXT("Window"));
		if (!bIsBrazier && !bIsLamp)
		{
			continue;
		}

		FFlickerLightEntry Entry;
		Entry.LightComp = PLC;
		Entry.BaseIntensity = PLC->Intensity;
		Entry.FlickerRatio = bIsBrazier ? BrazierFlickerRatio : LampFlickerRatio;
		Entry.Phase = static_cast<float>(LightIdx) * 1.73f;
		FlickerLights.Add(Entry);
		++LightIdx;
	}

	// Cache floating twilight firefly motes
	int32 FlyIdx = 0;
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		AStaticMeshActor* SMA = *It;
		if (!IsValid(SMA) || !SMA->GetName().Contains(TEXT("Menu_Firefly")))
		{
			continue;
		}

		FFireflyEntry Entry;
		Entry.Actor = SMA;
		Entry.BaseLocation = SMA->GetActorLocation();
		Entry.BaseScale = SMA->GetActorScale3D();
		Entry.Phase = static_cast<float>(FlyIdx) * 1.37f;
		Entry.Speed = 0.65f + static_cast<float>(FlyIdx % 4) * 0.18f;
		Entry.AmpY = 18.0f + static_cast<float>(FlyIdx % 3) * 10.0f;
		Entry.AmpZ = 10.0f + static_cast<float>((FlyIdx + 1) % 3) * 6.0f;
		Fireflies.Add(Entry);
		++FlyIdx;
	}

	if (!MenuCamera.IsValid() && FlickerLights.Num() == 0 && Fireflies.Num() == 0)
	{
		SetActorTickEnabled(false);
	}
}

void AMenuDioramaControllerActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ElapsedClock += DeltaSeconds;

	if (ACameraActor* Cam = MenuCamera.Get())
	{
		const float T = ElapsedClock * CameraDriftSpeed;
		const float OffsetY = FMath::Sin(T) * CameraDriftAmplitudeY;
		const float OffsetZ = FMath::Sin(T * 1.618f + 0.7f) * CameraDriftAmplitudeZ;
		const float YawDelta = FMath::Cos(T) * CameraSwayDegrees;
		const float PitchDelta = FMath::Sin(T * 1.3f + 0.4f) * (CameraSwayDegrees * 0.55f);

		Cam->SetActorLocationAndRotation(
			BaseCameraLocation + FVector(0.0f, OffsetY, OffsetZ),
			BaseCameraRotation + FRotator(PitchDelta, YawDelta, 0.0f),
			false);
	}

	for (const FFlickerLightEntry& Entry : FlickerLights)
	{
		if (UPointLightComponent* PLC = Entry.LightComp.Get())
		{
			const float T = ElapsedClock * 3.4f + Entry.Phase;
			const float Wave = 0.55f * FMath::Sin(T) + 0.30f * FMath::Sin(T * 2.37f) + 0.15f * FMath::Sin(T * 5.13f);
			const float NewIntensity = Entry.BaseIntensity * (1.0f + Wave * Entry.FlickerRatio);
			PLC->SetIntensity(FMath::Max(100.0f, NewIntensity));
		}
	}

	for (const FFireflyEntry& Entry : Fireflies)
	{
		if (AStaticMeshActor* SMA = Entry.Actor.Get())
		{
			const float T = ElapsedClock * Entry.Speed + Entry.Phase;
			const float OffsetY = FMath::Sin(T) * Entry.AmpY;
			const float OffsetZ = FMath::Cos(T * 1.43f) * Entry.AmpZ;
			const float Pulse = 0.72f + 0.38f * (0.5f + 0.5f * FMath::Sin(T * 2.6f));

			SMA->SetActorLocation(Entry.BaseLocation + FVector(0.0f, OffsetY, OffsetZ), false);
			SMA->SetActorScale3D(Entry.BaseScale * Pulse);
		}
	}
}
