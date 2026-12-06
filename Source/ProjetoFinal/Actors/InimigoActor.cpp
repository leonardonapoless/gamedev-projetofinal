#include "Actors/InimigoActor.h"

#include "Actors/CoinActor.h"
#include "Actors/EfeitoMorteActor.h"
#include "Actors/HealthPickupActor.h"
#include "Actors/ProjetilActor.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Game/ProjetoGameplayGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "Player/RatinhoCharacter.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AInimigoActor::AInimigoActor()
{
	PrimaryActorTick.bCanEverTick = true;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->InitSphereRadius(46.0f);
	Sphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Sphere->SetGenerateOverlapEvents(true);
	RootComponent = Sphere;

	FlipbookInimigo1 = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("FlipbookInimigo1"));
	FlipbookInimigo1->SetupAttachment(RootComponent);
	FlipbookInimigo1->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	FlipbookInimigo1->SetCollisionProfileName(TEXT("NoCollision"));

	HPBarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HPBarMesh"));
	HPBarMesh->SetupAttachment(RootComponent);
	HPBarMesh->SetRelativeLocation(FVector(-6.0f, 0.0f, 68.0f));
	HPBarMesh->SetRelativeScale3D(FVector(0.04f, 0.65f, 0.06f));
	HPBarMesh->SetCollisionProfileName(TEXT("NoCollision"));
	HPBarMesh->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		HPBarMesh->SetStaticMesh(CubeMeshFinder.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicMatFinder.Succeeded())
	{
		HPBarMesh->SetMaterial(0, BasicMatFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UPaperFlipbook> DefaultEnemyFB(TEXT("/Game/sprites/esqueleto/esqueleto_walk_fb.esqueleto_walk_fb"));
	if (DefaultEnemyFB.Succeeded())
	{
		FlipbookInimigo = DefaultEnemyFB.Object;
		FlipbookInimigo1->SetFlipbook(DefaultEnemyFB.Object);
	}

	static ConstructorHelpers::FObjectFinder<UPaperFlipbook> SkeletonAtkFB(TEXT("/Game/sprites/esqueleto/esqueleto_attack_fb.esqueleto_attack_fb"));
	if (SkeletonAtkFB.Succeeded())
	{
		FlipbookSkeletonAttack = SkeletonAtkFB.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> HitSFX(TEXT("/Game/Audio/SC_SFX_InimigoHit.SC_SFX_InimigoHit"));
	if (HitSFX.Succeeded())
	{
		SomHit = HitSFX.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> DeathSFX(TEXT("/Game/Audio/SC_SFX_InimigoMorte.SC_SFX_InimigoMorte"));
	if (DeathSFX.Succeeded())
	{
		SomMorte = DeathSFX.Object;
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> ExplosionSFX(TEXT("/Game/Audio/raw/MainCharacter/Fire_explosion_medium.Fire_explosion_medium"));
	if (ExplosionSFX.Succeeded())
	{
		SomExplosion = ExplosionSFX.Object;
	}

	EfeitoMorteClass = AEfeitoMorteActor::StaticClass();
}

void AInimigoActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (FlipbookInimigo1 && IsValid(FlipbookInimigo))
	{
		FlipbookInimigo1->SetFlipbook(FlipbookInimigo);
	}
	ResolveArchetype();
	float TargetHeight = 136.0f;
	if (ResolvedArchetype == EEnemyArchetype::Ogre) TargetHeight = 195.0f;
	else if (ResolvedArchetype == EEnemyArchetype::Hellhound) TargetHeight = 96.0f;
	else if (ResolvedArchetype == EEnemyArchetype::Bat) TargetHeight = 84.0f;

	if (IsValid(FlipbookInimigo) && FlipbookInimigo->GetRenderBounds().BoxExtent.Z > 1.0f)
	{
		BaseSpriteScale = TargetHeight / (2.0f * FlipbookInimigo->GetRenderBounds().BoxExtent.Z);
	}
	else
	{
		BaseSpriteScale = (ResolvedArchetype == EEnemyArchetype::Ogre) ? 1.35f : 1.0f;
	}
	if (FlipbookInimigo1)
	{
		FlipbookInimigo1->SetRelativeScale3D(FVector(BaseSpriteScale));
	}
	UpdateSpriteFacing();
}

void AInimigoActor::BeginPlay()
{
	Super::BeginPlay();

	ResolveArchetype();
	MaxVida = FMath::Max(1, Vida);
	float TargetHeight = 136.0f;
	if (ResolvedArchetype == EEnemyArchetype::Ogre) TargetHeight = 195.0f;
	else if (ResolvedArchetype == EEnemyArchetype::Hellhound) TargetHeight = 96.0f;
	else if (ResolvedArchetype == EEnemyArchetype::Bat) TargetHeight = 84.0f;

	if (IsValid(FlipbookInimigo) && FlipbookInimigo->GetRenderBounds().BoxExtent.Z > 1.0f)
	{
		BaseSpriteScale = TargetHeight / (2.0f * FlipbookInimigo->GetRenderBounds().BoxExtent.Z);
	}
	else
	{
		BaseSpriteScale = (ResolvedArchetype == EEnemyArchetype::Ogre) ? 1.35f : 1.0f;
	}
	SpriteScaleMult = FVector2D(1.0f, 1.0f);

	if (IsValid(FlipbookInimigo1))
	{
		if (IsValid(FlipbookInimigo))
		{
			FlipbookInimigo1->SetFlipbook(FlipbookInimigo);
		}
		FlipbookInimigo1->SetRelativeScale3D(FVector(BaseSpriteScale));
	}

	if (IsValid(HPBarMesh))
	{
		HPBarMesh->SetVisibility(false);
		HPBarMesh->SetVectorParameterValueOnMaterials(TEXT("Color"), FVector(0.92f, 0.16f, 0.14f));
	}

	FVector StartLoc = GetActorLocation();
	if (!FMath::IsNearlyEqual(StartLoc.X, 1740.0f, 0.5f))
	{
		StartLoc.X = 1740.0f;
		SetActorLocation(StartLoc, false);
	}
	InitialY = StartLoc.Y;
	InitialZ = StartLoc.Z;
	UpdateSpriteFacing();

	OnActorBeginOverlap.AddDynamic(this, &AInimigoActor::HandleActorBeginOverlap);

	if (AProjetoGameplayGameMode* GM = Cast<AProjetoGameplayGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->RegisterEnemy(this);
		bRegisteredWithGameMode = true;
	}
}

void AInimigoActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(HitFlashTimerHandle);

	if (bRegisteredWithGameMode)
	{
		if (AProjetoGameplayGameMode* GM = Cast<AProjetoGameplayGameMode>(UGameplayStatics::GetGameMode(this)))
		{
			GM->UnregisterEnemy(this);
		}
		bRegisteredWithGameMode = false;
	}

	Super::EndPlay(EndPlayReason);
}

void AInimigoActor::ResolveArchetype()
{
	if (Archetype != EEnemyArchetype::Auto)
	{
		ResolvedArchetype = Archetype;
		return;
	}

	const FString FBName = IsValid(FlipbookInimigo) ? FlipbookInimigo->GetName().ToLower() : FString();
	if (bVoando || FBName.Contains(TEXT("morcego")))
	{
		ResolvedArchetype = EEnemyArchetype::Bat;
	}
	else if (FBName.Contains(TEXT("hell")))
	{
		ResolvedArchetype = EEnemyArchetype::Hellhound;
	}
	else if (FBName.Contains(TEXT("ogre")))
	{
		ResolvedArchetype = EEnemyArchetype::Ogre;
	}
	else
	{
		ResolvedArchetype = EEnemyArchetype::Skeleton;
	}
}

bool AInimigoActor::HasGroundAhead(float MoveDirY) const
{
	if (bVoando || !GetWorld())
	{
		return true;
	}

	const FVector Loc = GetActorLocation();
	const FVector ProbeStart = Loc + FVector(0.0f, MoveDirY * 56.0f, 10.0f);
	const FVector ProbeEnd = ProbeStart - FVector(0.0f, 0.0f, 120.0f);

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyLedgeProbe), false, this);
	return GetWorld()->LineTraceSingleByChannel(Hit, ProbeStart, ProbeEnd, ECC_WorldStatic, Params);
}

bool AInimigoActor::HasWallAhead(float MoveDirY) const
{
	if (!GetWorld())
	{
		return false;
	}

	const FVector Loc = GetActorLocation();
	const FVector ProbeStart = Loc + FVector(0.0f, MoveDirY * 24.0f, 12.0f);
	const FVector ProbeEnd = ProbeStart + FVector(0.0f, MoveDirY * 44.0f, 0.0f);

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyWallProbe), false, this);
	return GetWorld()->LineTraceSingleByChannel(Hit, ProbeStart, ProbeEnd, ECC_WorldStatic, Params);
}

void AInimigoActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDead)
	{
		return;
	}

	ElapsedTime += DeltaSeconds;
	AttackCooldownTimer = FMath::Max(0.0f, AttackCooldownTimer - DeltaSeconds);

	// Settle squash/stretch cleanly back to rest scale
	SpriteScaleMult.X = FMath::FInterpTo(SpriteScaleMult.X, 1.0f, DeltaSeconds, 14.0f);
	SpriteScaleMult.Y = FMath::FInterpTo(SpriteScaleMult.Y, 1.0f, DeltaSeconds, 14.0f);
	if (IsValid(FlipbookInimigo1))
	{
		FlipbookInimigo1->SetRelativeScale3D(FVector(BaseSpriteScale * SpriteScaleMult.X, BaseSpriteScale, BaseSpriteScale * SpriteScaleMult.Y));
	}

	const ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	const bool bPlayerAlive = IsValid(Player) && !Player->IsDead();
	FVector Loc = GetActorLocation();

	if (AIState == EEnemyAIState::Patrol)
	{
		// Check aggression triggers
		if (bPlayerAlive && AttackCooldownTimer <= 0.0f)
		{
			const FVector PlayerLoc = Player->GetActorLocation();
			const float DY = PlayerLoc.Y - Loc.Y;
			const float AbsDY = FMath::Abs(DY);
			const float AbsDZ = FMath::Abs(PlayerLoc.Z - Loc.Z);

			const float DetectRange =
				(ResolvedArchetype == EEnemyArchetype::Hellhound) ? 540.0f :
				(ResolvedArchetype == EEnemyArchetype::Bat) ? 480.0f :
				(ResolvedArchetype == EEnemyArchetype::Ogre) ? 460.0f : 420.0f;

			const bool bVertInRange = (ResolvedArchetype == EEnemyArchetype::Bat) ? (AbsDZ < 280.0f) : (AbsDZ < 110.0f);

			if (AbsDY <= DetectRange && bVertInRange)
			{
				Direction = (DY >= 0.0f) ? 1.0f : -1.0f;
				UpdateSpriteFacing();
				AIState = EEnemyAIState::Telegraph;
				StateTimer = (ResolvedArchetype == EEnemyArchetype::Ogre) ? 0.34f : 0.26f;
				DiveStartLocation = Loc;
				DiveTargetLocation = PlayerLoc;

				if (!bHitFlashActive && IsValid(FlipbookInimigo1))
				{
					const FLinearColor TelegraphColor = (ResolvedArchetype == EEnemyArchetype::Bat)
						? FLinearColor(1.0f, 0.35f, 0.35f, 1.0f)
						: FLinearColor(1.0f, 0.72f, 0.25f, 1.0f);
					FlipbookInimigo1->SetSpriteColor(TelegraphColor);
					if (ResolvedArchetype == EEnemyArchetype::Skeleton && IsValid(FlipbookSkeletonAttack))
					{
						FlipbookInimigo1->SetFlipbook(FlipbookSkeletonAttack);
					}
				}
				return;
			}
		}

		// Standard patrol with ledge and boundary wall probe
		if ((!bVoando && !HasGroundAhead(Direction)) || HasWallAhead(Direction))
		{
			Direction *= -1.0f;
			UpdateSpriteFacing();
		}

		Loc.Y += Velocidade * Direction * DeltaSeconds;
		if (bVoando)
		{
			Loc.Z = InitialZ + FMath::Sin(ElapsedTime * 3.2f) * 48.0f;
		}
		SetActorLocation(Loc, false);

		if (DistanciaPatrulha > 0.0f && (Loc.Y - InitialY) * Direction >= DistanciaPatrulha)
		{
			Direction *= -1.0f;
			UpdateSpriteFacing();
		}
	}
	else if (AIState == EEnemyAIState::Telegraph)
	{
		StateTimer -= DeltaSeconds;
		if (ResolvedArchetype == EEnemyArchetype::Bat)
		{
			Loc.Z += 70.0f * DeltaSeconds;
			SetActorLocation(Loc, false);
		}
		if (StateTimer <= 0.0f)
		{
			AIState = EEnemyAIState::Attack;
			StateTimer = (ResolvedArchetype == EEnemyArchetype::Bat) ? 0.50f :
				(ResolvedArchetype == EEnemyArchetype::Ogre) ? 0.55f : 0.44f;
			SpriteScaleMult = FVector2D(1.22f, 0.84f);
		}
	}
	else if (AIState == EEnemyAIState::Attack)
	{
		StateTimer -= DeltaSeconds;
		if (ResolvedArchetype == EEnemyArchetype::Bat)
		{
			FVector DiveDir = (DiveTargetLocation - Loc);
			DiveDir.X = 0.0f;
			if (!DiveDir.IsNearlyZero())
			{
				DiveDir.Normalize();
				Loc += DiveDir * 560.0f * DeltaSeconds;
				SetActorLocation(Loc, false);
			}
		}
		else
		{
			if (HasGroundAhead(Direction) && !HasWallAhead(Direction))
			{
				const float Mult =
					(ResolvedArchetype == EEnemyArchetype::Hellhound) ? 2.15f :
					(ResolvedArchetype == EEnemyArchetype::Ogre) ? 1.75f : 1.85f;
				Loc.Y += Velocidade * Mult * Direction * DeltaSeconds;
				if (DistanciaPatrulha > 0.0f && FMath::Abs(Loc.Y - InitialY) > DistanciaPatrulha + 180.0f)
				{
					StateTimer = 0.0f;
				}
				else
				{
					SetActorLocation(Loc, false);
				}
			}
			else
			{
				StateTimer = 0.0f;
			}
		}

		if (StateTimer <= 0.0f)
		{
			AIState = EEnemyAIState::Recover;
			StateTimer = 0.45f;
			AttackCooldownTimer = (ResolvedArchetype == EEnemyArchetype::Hellhound) ? 2.1f : 2.5f;
			if (!bHitFlashActive && IsValid(FlipbookInimigo1))
			{
				FlipbookInimigo1->SetSpriteColor(FLinearColor::White);
				if (ResolvedArchetype == EEnemyArchetype::Skeleton && IsValid(FlipbookInimigo))
				{
					FlipbookInimigo1->SetFlipbook(FlipbookInimigo);
				}
			}
		}
	}
	else // EEnemyAIState::Recover
	{
		StateTimer -= DeltaSeconds;
		if (ResolvedArchetype == EEnemyArchetype::Bat)
		{
			Loc.Z = FMath::FInterpTo(Loc.Z, InitialZ, DeltaSeconds, 5.5f);
			SetActorLocation(Loc, false);
		}
		if (StateTimer <= 0.0f)
		{
			AIState = EEnemyAIState::Patrol;
		}
	}
}

void AInimigoActor::HandleActorBeginOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
	if (bDead || !IsValid(OtherActor))
	{
		return;
	}

	if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(OtherActor))
	{
		const float KnockDirY = (Player->GetActorLocation().Y >= GetActorLocation().Y) ? 1.0f : -1.0f;
		Player->TakeDamageHit(1, FVector(0.0f, KnockDirY * 520.0f, 340.0f));
		return;
	}

	if (AProjetilActor* Projectile = Cast<AProjetilActor>(OtherActor))
	{
		const int32 Damage = FMath::Max(1, Projectile->Damage);
		const float HitDirY = (Projectile->GetVelocity().Y >= 0.0f) ? 1.0f : -1.0f;
		Projectile->Destroy();

		ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		Vida -= Damage;

		if (Vida <= 0)
		{
			bDead = true;
			if (SomMorte)
			{
				UGameplayStatics::PlaySound2D(this, SomMorte, 0.95f, FMath::FRandRange(0.92f, 1.08f), 0.0f, nullptr, nullptr, true);
			}
			if (SomExplosion)
			{
				UGameplayStatics::PlaySound2D(this, SomExplosion, 0.55f, FMath::FRandRange(0.95f, 1.10f), 0.0f, nullptr, nullptr, true);
			}
			if (Player)
			{
				Player->TriggerHitStop(0.07f, 0.05f);
				Player->AddCameraTrauma(0.40f);
			}
			if (EfeitoMorteClass && GetWorld())
			{
				FActorSpawnParameters SpawnParams;
				SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				GetWorld()->SpawnActor<AEfeitoMorteActor>(EfeitoMorteClass, GetActorTransform(), SpawnParams);
			}
			BP_OnDefeated();
			Destroy();
		}
		else
		{
			UpdateHealthBar();
			SpriteScaleMult = FVector2D(0.76f, 1.24f);

			const float KnockDist = (ResolvedArchetype == EEnemyArchetype::Ogre) ? 14.0f : 32.0f;
			if (bVoando || HasGroundAhead(HitDirY))
			{
				SetActorLocation(GetActorLocation() + FVector(0.0f, HitDirY * KnockDist, 0.0f), false);
			}

			if (Player)
			{
				Player->TriggerHitStop(0.04f, 0.08f);
				Player->AddCameraTrauma(0.20f);
			}

			if (SomHit)
			{
				UGameplayStatics::PlaySound2D(this, SomHit, 1.0f, FMath::FRandRange(0.92f, 1.08f), 0.0f, nullptr, nullptr, true);
			}
			if (IsValid(FlipbookInimigo1))
			{
				bHitFlashActive = true;
				FlipbookInimigo1->SetSpriteColor(FLinearColor(1.0f, 0.22f, 0.22f, 1.0f));
				GetWorldTimerManager().ClearTimer(HitFlashTimerHandle);
				GetWorldTimerManager().SetTimer(HitFlashTimerHandle, this, &AInimigoActor::RestoreHitFlashColor, 0.12f, false);
			}
			BP_OnHit(Vida);
		}
	}
}

void AInimigoActor::UpdateHealthBar()
{
	if (!IsValid(HPBarMesh) || MaxVida <= 1)
	{
		return;
	}
	const float Ratio = FMath::Clamp(static_cast<float>(Vida) / static_cast<float>(MaxVida), 0.05f, 1.0f);
	HPBarMesh->SetVisibility(true);
	HPBarMesh->SetRelativeScale3D(FVector(0.04f, 0.65f * Ratio, 0.06f));
}

void AInimigoActor::UpdateSpriteFacing()
{
	if (!IsValid(FlipbookInimigo1))
	{
		return;
	}
	const bool bMovingRight = (Direction > 0.0f);
	const bool bFacePositiveY = (bMovingRight != bSpriteOlhaEsquerda);
	FlipbookInimigo1->SetRelativeRotation(FRotator(0.0f, bFacePositiveY ? 90.0f : -90.0f, 0.0f));
}

void AInimigoActor::RestoreHitFlashColor()
{
	bHitFlashActive = false;
	if (IsValid(FlipbookInimigo1))
	{
		FlipbookInimigo1->SetSpriteColor(FLinearColor::White);
	}
}