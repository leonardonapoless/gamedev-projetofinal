#include "Actors/CoinActor.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "Game/ProjetoGameplayGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "Player/RatinhoCharacter.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

ACoinActor::ACoinActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;

	PaperFlipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("PaperFlipbook"));
	PaperFlipbook->SetupAttachment(SceneRoot);
	PaperFlipbook->SetRelativeScale3D(FVector(3.8f, 3.8f, 3.8f));
	PaperFlipbook->SetCollisionProfileName(TEXT("NoCollision"));

	static ConstructorHelpers::FObjectFinder<UPaperFlipbook> CoinFB(TEXT("/Game/sprites/coin/coin_fb.coin_fb"));
	if (CoinFB.Succeeded())
	{
		PaperFlipbook->SetFlipbook(CoinFB.Object);
	}

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->SetupAttachment(SceneRoot);
	Sphere->InitSphereRadius(44.0f);
	Sphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Sphere->SetGenerateOverlapEvents(true);

	static ConstructorHelpers::FObjectFinder<USoundBase> CoinSFX(TEXT("/Game/Audio/SC_SFX_Moeda.SC_SFX_Moeda"));
	if (CoinSFX.Succeeded())
	{
		SomMoeda = CoinSFX.Object;
	}
}

void ACoinActor::LaunchPop(const FVector& InitialVelocity, float FloorZ)
{
	bPopping = true;
	PopVelocity = InitialVelocity;
	PopFloorZ = FloorZ;
	PickupDelayTimer = 0.24f;
}

void ACoinActor::BeginPlay()
{
	Super::BeginPlay();
	if (bCountInStageTotal)
	{
		if (AProjetoGameplayGameMode* GM = Cast<AProjetoGameplayGameMode>(UGameplayStatics::GetGameMode(this)))
		{
			GM->RegisterExpectedCoins(Value);
		}
	}
	if (IsValid(Sphere))
	{
		Sphere->OnComponentBeginOverlap.AddDynamic(this, &ACoinActor::HandleSphereBeginOverlap);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("ACoinActor(%s): Sphere component invalid at BeginPlay"), *GetName());
	}
}

void ACoinActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TempoBob += DeltaSeconds;
	if (PickupDelayTimer > 0.0f)
	{
		PickupDelayTimer = FMath::Max(0.0f, PickupDelayTimer - DeltaSeconds);
	}

	if (bPopping)
	{
		PopVelocity.Z -= 1480.0f * DeltaSeconds;
		FVector NextLoc = GetActorLocation() + PopVelocity * DeltaSeconds;
		if (NextLoc.Z <= PopFloorZ && PopVelocity.Z < 0.0f)
		{
			NextLoc.Z = PopFloorZ;
			bPopping = false;
			PopVelocity = FVector::ZeroVector;
		}
		SetActorLocation(NextLoc, false);
	}
	else if (IsValid(PaperFlipbook))
	{
		const float OffsetZ = FMath::Sin(TempoBob * BobSpeed) * BobAmplitude;
		PaperFlipbook->SetRelativeLocation(FVector(0.0f, 0.0f, OffsetZ));
	}

	// Subtle magnetic pull when player approaches within 145 cm (after pop delay settles)
	if (!bCollected && PickupDelayTimer <= 0.0f && GetWorld())
	{
		if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			if (!Player->IsDead())
			{
				const FVector PlayerLoc = Player->GetActorLocation();
				FVector Delta = PlayerLoc - GetActorLocation();
				Delta.X = 0.0f;
				const float DistSq = Delta.SizeSquared();
				if (DistSq > 1.0f && DistSq <= (145.0f * 145.0f))
				{
					bPopping = false;
					SetActorLocation(GetActorLocation() + Delta.GetSafeNormal() * 680.0f * DeltaSeconds, false);
				}
			}
		}
	}
}

void ACoinActor::HandleSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bCollected || PickupDelayTimer > 0.0f || !IsValid(OtherActor))
	{
		return;
	}

	if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(OtherActor))
	{
		bCollected = true;
		Player->AddCoins(Value);

		static double LastCoinPickupRealTime = -10.0;
		static int32 ComboPitchStep = 0;
		const double Now = FPlatformTime::Seconds();
		if (Now - LastCoinPickupRealTime < 0.70)
		{
			ComboPitchStep = FMath::Min(ComboPitchStep + 1, 7);
		}
		else
		{
			ComboPitchStep = 0;
		}
		LastCoinPickupRealTime = Now;

		if (SomMoeda)
		{
			const float Pitch = 1.0f + static_cast<float>(ComboPitchStep) * 0.05f;
			UGameplayStatics::PlaySound2D(this, SomMoeda, 0.95f, Pitch, 0.0f, nullptr, nullptr, true);
		}
		BP_OnCollected(Player);
		Destroy();
	}
}