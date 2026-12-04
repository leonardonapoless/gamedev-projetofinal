#include "Actors/MovingPlatformActor.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AMovingPlatformActor::AMovingPlatformActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;

	PlatformMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlatformMesh"));
	PlatformMesh->SetupAttachment(SceneRoot);
	PlatformMesh->SetMobility(EComponentMobility::Movable);
	PlatformMesh->SetCollisionProfileName(TEXT("BlockAll"));
	PlatformMesh->SetRelativeScale3D(PlatformScale);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		PlatformMesh->SetStaticMesh(CubeMeshFinder.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> CobbleMatFinder(TEXT("/Game/ASSETS/Textures/mat_cobble.mat_cobble"));
	if (CobbleMatFinder.Succeeded())
	{
		PlatformMaterial = CobbleMatFinder.Object;
		PlatformMesh->SetMaterial(0, CobbleMatFinder.Object);
	}
}

void AMovingPlatformActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (IsValid(PlatformMesh))
	{
		PlatformMesh->SetRelativeScale3D(PlatformScale);
		if (IsValid(PlatformMaterial))
		{
			PlatformMesh->SetMaterial(0, PlatformMaterial);
		}
	}
}

void AMovingPlatformActor::BeginPlay()
{
	Super::BeginPlay();
	StartLocation = GetActorLocation();
	if (IsValid(PlatformMesh))
	{
		PlatformMesh->SetRelativeScale3D(PlatformScale);
		if (IsValid(PlatformMaterial))
		{
			PlatformMesh->SetMaterial(0, PlatformMaterial);
		}
	}
}

void AMovingPlatformActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ElapsedTime += DeltaSeconds;

	const float T = 0.5f - 0.5f * FMath::Cos(ElapsedTime * MoveSpeed + PhaseOffset);
	SetActorLocation(StartLocation + MoveOffset * T, false);
}