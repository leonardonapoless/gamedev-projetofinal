#include "Actors/DestructibleCrateActor.h"

#include "Actors/CoinActor.h"
#include "Actors/EfeitoMorteActor.h"
#include "Actors/ProjetilActor.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Game/ProjetoGameplayGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "Player/RatinhoCharacter.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float ChestHalfHeightCm = ADestructibleCrateActor::DefaultWorldHeightCm * 0.5f;

	float GetChestSpriteBaseScale(const UPaperSprite* Sprite)
	{
		if (!Sprite)
		{
			return 0.55f;
		}

		const float SpriteHalfHeight = FMath::Max(1.0f, Sprite->GetRenderBounds().BoxExtent.Z);
		return ChestHalfHeightCm / SpriteHalfHeight;
	}
}

ADestructibleCrateActor::ADestructibleCrateActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;

	CrateSprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("CrateSprite"));
	CrateSprite->SetupAttachment(SceneRoot);
	CrateSprite->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	CrateSprite->SetRelativeScale3D(FVector(0.55f, 0.55f, 0.55f));
	CrateSprite->SetSpriteColor(FLinearColor(1.0f, 0.96f, 0.88f, 1.0f));
	CrateSprite->SetCollisionProfileName(TEXT("NoCollision"));

	static ConstructorHelpers::FObjectFinder<UPaperSprite> TreasureFinder(TEXT("/Game/ASSETS/Textures/castle-treasure_Sprite.castle-treasure_Sprite"));
	if (TreasureFinder.Succeeded())
	{
		CrateSprite->SetSprite(TreasureFinder.Object);
	}
	else
	{
		static ConstructorHelpers::FObjectFinder<UPaperSprite> CrateFinder(TEXT("/Game/ASSETS/Textures/crate_Sprite.crate_Sprite"));
		if (CrateFinder.Succeeded())
		{
			CrateSprite->SetSprite(CrateFinder.Object);
		}
	}
	CrateSprite->SetRelativeScale3D(FVector(GetChestSpriteBaseScale(CrateSprite->GetSprite())));

	ChestGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("ChestGlow"));
	ChestGlow->SetupAttachment(SceneRoot);
	ChestGlow->SetRelativeLocation(FVector(-16.0f, 0.0f, 9.0f));
	ChestGlow->SetAttenuationRadius(110.0f);
	ChestGlow->SetIntensity(800.0f);
	ChestGlow->SetLightColor(FLinearColor(1.0f, 0.80f, 0.34f, 1.0f), true);
	ChestGlow->CastShadows = false;

	HitBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HitBox"));
	HitBox->SetupAttachment(SceneRoot);
	HitBox->InitBoxExtent(FVector(26.0f, 19.0f, ChestHalfHeightCm));
	HitBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	HitBox->SetGenerateOverlapEvents(true);

	static ConstructorHelpers::FObjectFinder<USoundBase> BreakSFXFinder(TEXT("/Game/Audio/SC_SFX_Moeda.SC_SFX_Moeda"));
	if (BreakSFXFinder.Succeeded())
	{
		SomBreak = BreakSFXFinder.Object;
	}
	static ConstructorHelpers::FObjectFinder<USoundBase> OpenSFXFinder(TEXT("/Game/Audio/raw/MainCharacter/Landing.Landing"));
	if (OpenSFXFinder.Succeeded())
	{
		SomOpen = OpenSFXFinder.Object;
	}
}

void ADestructibleCrateActor::BeginPlay()
{
	Super::BeginPlay();
	if (CoinDropCount > 0)
	{
		if (AProjetoGameplayGameMode* GM = Cast<AProjetoGameplayGameMode>(UGameplayStatics::GetGameMode(this)))
		{
			GM->RegisterExpectedCoins(CoinDropCount);
		}
	}
	if (IsValid(HitBox))
	{
		HitBox->OnComponentBeginOverlap.AddDynamic(this, &ADestructibleCrateActor::HandleHitOverlap);
	}
}

void ADestructibleCrateActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bBroken)
	{
		SetActorTickEnabled(false);
		return;
	}

	OpenAnimTimer += DeltaSeconds;
	const float Alpha = FMath::Clamp(OpenAnimTimer / 0.28f, 0.0f, 1.0f);
	const float Bounce = FMath::Sin(Alpha * PI) * 0.22f;
	const float BaseScale = IsValid(CrateSprite) ? GetChestSpriteBaseScale(CrateSprite->GetSprite()) : 0.55f;
	const float ScaleX = BaseScale * (1.0f + Bounce);
	const float ScaleZ = BaseScale * FMath::Lerp(1.12f, 0.78f, Alpha);

	if (IsValid(CrateSprite))
	{
		CrateSprite->SetRelativeScale3D(FVector(ScaleX, BaseScale, ScaleZ));
		CrateSprite->SetRelativeLocation(FVector(0.0f, 0.0f, Bounce * 8.0f - 3.0f * Alpha));
	}

	if (Alpha >= 1.0f)
	{
		SetActorTickEnabled(false);
	}
}

void ADestructibleCrateActor::HandleHitOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bBroken || !IsValid(OtherActor))
	{
		return;
	}

	bool bShouldOpen = false;
	ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(OtherActor);
	if (AProjetilActor* Projectile = Cast<AProjetilActor>(OtherActor))
	{
		Projectile->Destroy();
		bShouldOpen = true;
	}
	else if (Player && !Player->IsDead())
	{
		bShouldOpen = true;
	}

	if (!bShouldOpen)
	{
		return;
	}

	bBroken = true;
	OpenAnimTimer = 0.0f;
	SetActorTickEnabled(true);

	if (IsValid(HitBox))
	{
		HitBox->SetGenerateOverlapEvents(false);
		HitBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (IsValid(ChestGlow))
	{
		ChestGlow->SetIntensity(0.0f);
	}
	if (IsValid(CrateSprite))
	{
		CrateSprite->SetSpriteColor(FLinearColor(0.42f, 0.38f, 0.36f, 0.82f));
	}

	if (SomOpen)
	{
		UGameplayStatics::PlaySound2D(this, SomOpen, 0.72f, 1.15f, 0.0f, nullptr, nullptr, true);
	}
	if (SomBreak)
	{
		UGameplayStatics::PlaySound2D(this, SomBreak, 0.65f, 1.32f, 0.0f, nullptr, nullptr, true);
	}

	ARatinhoCharacter* ActivePlayer = Player ? Player : Cast<ARatinhoCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (ActivePlayer)
	{
		ActivePlayer->AddCameraTrauma(0.18f);
		if (bDropsHeart && ActivePlayer->GetCurrentHealth() < ActivePlayer->GetMaxHealth())
		{
			ActivePlayer->Heal(1);
		}
	}

	if (GetWorld())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		UClass* CoinCls = LoadClass<ACoinActor>(nullptr, TEXT("/Game/blueprints/coin_bp.coin_bp_C"));
		if (!CoinCls)
		{
			CoinCls = ACoinActor::StaticClass();
		}

		const FVector Center = GetActorLocation();
		const float FloorZ = Center.Z + 12.0f;
		for (int32 i = 0; i < CoinDropCount; ++i)
		{
			const float Normalized = (CoinDropCount > 1)
				? (static_cast<float>(i) / static_cast<float>(CoinDropCount - 1) - 0.5f) * 2.0f
				: 0.0f;
			if (ACoinActor* Coin = GetWorld()->SpawnActor<ACoinActor>(CoinCls, FTransform(Center + FVector(0.0f, Normalized * 16.0f, 22.0f)), Params))
			{
				Coin->bCountInStageTotal = false;
				const float VelY = Normalized * 195.0f;
				const float VelZ = 470.0f + (1.0f - FMath::Abs(Normalized)) * 90.0f;
				Coin->LaunchPop(FVector(0.0f, VelY, VelZ), FloorZ);
			}
		}
	}
}
