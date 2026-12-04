#include "Player/RatinhoCharacter.h"

#include "Actors/ProjetilActor.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/World.h"
#include "Game/ProjetoGameInstance.h"
#include "Game/ProjetoGameplayGameMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "PaperFlipbook.h"
#include "PaperFlipbookComponent.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UI/ProjetoMenuWidgetBase.h"
#include "UObject/ConstructorHelpers.h"

ARatinhoCharacter::ARatinhoCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationYaw = false;
	AutoPossessPlayer = EAutoReceiveInput::Player0;
	JumpMaxCount = 2;

	GetCapsuleComponent()->InitCapsuleSize(30.0f, 76.0f);

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->GravityScale = 2.4f;
	MoveComp->JumpZVelocity = 960.0f;
	MoveComp->MaxWalkSpeed = 580.0f;
	MoveComp->MaxAcceleration = 3400.0f;
	MoveComp->BrakingDecelerationWalking = 3200.0f;
	MoveComp->AirControl = 0.85f;
	MoveComp->FallingLateralFriction = 2.4f;
	MoveComp->bConstrainToPlane = true;
	MoveComp->bSnapToPlaneAtStart = true;
	MoveComp->SetPlaneConstraintNormal(FVector(1.0f, 0.0f, 0.0f));
	MoveComp->SetPlaneConstraintOrigin(FVector(1740.0f, 0.0f, 0.0f));

	PaperFlipbook = CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("PaperFlipbook"));
	PaperFlipbook->SetupAttachment(GetCapsuleComponent());
	PaperFlipbook->SetRelativeLocation(FVector(0.0f, 0.0f, 6.0f));
	PaperFlipbook->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	PaperFlipbook->SetRelativeScale3D(FVector(4.8f, 4.8f, 4.8f));
	PaperFlipbook->SetCollisionProfileName(TEXT("NoCollision"));

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(GetCapsuleComponent());
	SpringArm->TargetArmLength = 1120.0f;
	SpringArm->TargetOffset = FVector(0.0f, 0.0f, 95.0f);
	SpringArm->SocketOffset = FVector(0.0f, 130.0f, 0.0f);
	SpringArm->SetRelativeRotation(FRotator(-4.0f, 0.0f, 0.0f));
	SpringArm->bDoCollisionTest = false;
	SpringArm->bInheritPitch = false;
	SpringArm->bInheritYaw = false;
	SpringArm->bInheritRoll = false;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 9.0f;
	SpringArm->CameraLagMaxDistance = 220.0f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);
	Camera->FieldOfView = 50.0f;

	auto LoadFB = [](const TCHAR* Path, UPaperFlipbook*& Target)
	{
		ConstructorHelpers::FObjectFinder<UPaperFlipbook> Finder(Path);
		if (Finder.Succeeded()) Target = Finder.Object;
	};
	LoadFB(TEXT("/Game/sprites/adventurer/adventurer_idle_fb.adventurer_idle_fb"), FlipbookIdle);
	LoadFB(TEXT("/Game/sprites/adventurer/adventurer_run_fb.adventurer_run_fb"), FlipbookRun);
	LoadFB(TEXT("/Game/sprites/adventurer/adventurer_jump_fb.adventurer_jump_fb"), FlipbookJump);
	LoadFB(TEXT("/Game/sprites/adventurer/adventurer_fall_fb.adventurer_fall_fb"), FlipbookFall);
	LoadFB(TEXT("/Game/sprites/adventurer/adventurer_slide_fb.adventurer_slide_fb"), FlipbookSlide);
	LoadFB(TEXT("/Game/sprites/adventurer/adventurer_attack_fb.adventurer_attack_fb"), FlipbookAttack);
	LoadFB(TEXT("/Game/sprites/adventurer/adventurer_somersault_fb.adventurer_somersault_fb"), FlipbookSomersault);
	LoadFB(TEXT("/Game/sprites/adventurer/adventurer_die_fb.adventurer_die_fb"), FlipbookDie);

	if (FlipbookIdle)
	{
		PaperFlipbook->SetFlipbook(FlipbookIdle);
	}

	auto LoadSFX = [](const TCHAR* Path, USoundBase*& Target)
	{
		ConstructorHelpers::FObjectFinder<USoundBase> Finder(Path);
		if (Finder.Succeeded()) Target = Finder.Object;
	};
	LoadSFX(TEXT("/Game/Audio/SC_SFX_Pulo.SC_SFX_Pulo"), SomPulo);
	LoadSFX(TEXT("/Game/Audio/SC_SFX_Slide.SC_SFX_Slide"), SomSlide);
	LoadSFX(TEXT("/Game/Audio/SC_SFX_Tiro.SC_SFX_Tiro"), SomTiro);
	LoadSFX(TEXT("/Game/Audio/SC_SFX_MorteJogador.SC_SFX_MorteJogador"), SomMorte);
	LoadSFX(TEXT("/Game/Audio/raw/MainCharacter/Hit.Hit"), SomHit);
	LoadSFX(TEXT("/Game/Audio/raw/MainCharacter/Landing.Landing"), SomLanding);
	LoadSFX(TEXT("/Game/Audio/raw/MainCharacter/Step_grass.Step_grass"), SomStepGrass);
	LoadSFX(TEXT("/Game/Audio/raw/MainCharacter/Step_rock.Step_rock"), SomStepRock);
	LoadSFX(TEXT("/Game/Audio/raw/MainCharacter/Step_wood.Step_wood"), SomStepWood);

	ProjetilClass = AProjetilActor::StaticClass();
}

void ARatinhoCharacter::BeginPlay()
{
	Super::BeginPlay();

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	if (const UProjetoGameInstance* GI = Cast<UProjetoGameInstance>(UGameplayStatics::GetGameInstance(this)))
	{
		MaxHealth = FMath::Max(1, GI->GetMaxHealthForLevel(LevelName));
	}
	else
	{
		MaxHealth = 1;
	}
	CurrentHealth = MaxHealth;
	SafeRespawnLocation = GetActorLocation();
	bCanAirDash = true;
	bInvulnerable = false;
	bDashInvulnerable = false;
	SpriteScaleMult = FVector2D(1.0f, 1.0f);

	if (GetWorld())
	{
		UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
	}

	if (!HUDWidgetClass)
	{
		HUDWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_HUD.WBP_HUD_C"));
	}
	if (!PauseWidgetClass)
	{
		PauseWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_PauseMenu.WBP_PauseMenu_C"));
	}
	if (!GameOverWidgetClass)
	{
		GameOverWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_GameOver.WBP_GameOver_C"));
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->bShowMouseCursor = false;
		FInputModeGameOnly InputMode;
		PC->SetInputMode(InputMode);

		if (HUDWidgetClass)
		{
			HUDWidget = CreateWidget<UUserWidget>(PC, HUDWidgetClass);
			if (HUDWidget)
			{
				HUDWidget->AddToViewport(0);
			}
		}
	}

	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

	if (GetCharacterMovement() && !GetCharacterMovement()->IsFalling())
	{
		LastGroundedTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	}
}

void ARatinhoCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bHitStopActive && GetWorld())
	{
		UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
		bHitStopActive = false;
	}

	FTimerManager& TM = GetWorldTimerManager();
	TM.ClearTimer(SlideEndTimerHandle);
	TM.ClearTimer(SlideCooldownTimerHandle);
	TM.ClearTimer(AttackEndTimerHandle);
	TM.ClearTimer(ShootCooldownTimerHandle);
	TM.ClearTimer(InvulnerabilityTimerHandle);
	TM.ClearTimer(GameOverTimerHandle);
	Super::EndPlay(EndPlayReason);
}

void ARatinhoCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Restore hit-stop strictly using wall-clock real time so overlapping freezes never lock time
	if (bHitStopActive && FPlatformTime::Seconds() >= HitStopEndRealTime)
	{
		if (GetWorld())
		{
			UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
		}
		bHitStopActive = false;
	}

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (MoveComp && GetWorld())
	{
		const FVector Vel = MoveComp->Velocity;

		if (!MoveComp->IsFalling())
		{
			if (Vel.Z <= 1.0f)
			{
				LastGroundedTime = GetWorld()->GetTimeSeconds();
			}
			// Record safe non-moving floor spot for pit recovery
			if (MoveComp->CurrentFloor.bWalkableFloor)
			{
				if (const AActor* FloorActor = MoveComp->CurrentFloor.HitResult.GetActor())
				{
					if (FloorActor->GetRootComponent() && FloorActor->GetRootComponent()->Mobility != EComponentMobility::Movable)
					{
						SafeRespawnLocation = GetActorLocation();
					}
				}
			}
		}

		// Platformer feel core: asymmetric gravity, apex hang, and terminal fall speed cap
		if (MoveComp->IsFalling())
		{
			if (Vel.Z < -30.0f)
			{
				MoveComp->GravityScale = 3.8f;
			}
			else if (bJumpHeld && FMath::Abs(Vel.Z) < 180.0f)
			{
				MoveComp->GravityScale = 1.3f;
			}
			else
			{
				MoveComp->GravityScale = 2.4f;
			}

			if (MoveComp->Velocity.Z < -1350.0f)
			{
				MoveComp->Velocity.Z = -1350.0f;
			}
		}
		else
		{
			MoveComp->GravityScale = 2.4f;
			if (!bMorto && FMath::Abs(Vel.Y) > 120.0f && !bDeslizando)
			{
				FootstepTimer -= DeltaSeconds;
				if (FootstepTimer <= 0.0f)
				{
					PlayFootstepSFX();
					FootstepTimer = 0.25f;
				}
			}
			else
			{
				FootstepTimer = 0.06f;
			}
		}
	}

	UpdateCameraAndFeel(DeltaSeconds);
	UpdateAnimation();

	// Hard-clamp actor Y within scenario bounds so player can never escape the map
	if (!bMorto && LevelMaxY > LevelMinY)
	{
		FVector CurLoc = GetActorLocation();
		if (CurLoc.Y < LevelMinY || CurLoc.Y > LevelMaxY)
		{
			CurLoc.Y = FMath::Clamp(CurLoc.Y, LevelMinY, LevelMaxY);
			SetActorLocation(CurLoc, false);
			if (MoveComp && ((CurLoc.Y <= LevelMinY && MoveComp->Velocity.Y < 0.0f) || (CurLoc.Y >= LevelMaxY && MoveComp->Velocity.Y > 0.0f)))
			{
				MoveComp->Velocity.Y = 0.0f;
			}
		}
	}

	// Pit fall handling: recover to checkpoint if HP remains, otherwise trigger fatal fall
	if (!bMorto && GetActorLocation().Z < KillPlaneZ)
	{
		CurrentHealth = FMath::Max(0, CurrentHealth - 1);
		OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
		AddCameraTrauma(0.55f);

		if (SomHit)
		{
			UGameplayStatics::PlaySound2D(this, SomHit, 0.9f, 0.9f, 0.0f, nullptr, nullptr, true);
		}

		if (CurrentHealth <= 0)
		{
			Morrer();
		}
		else
		{
			if (MoveComp)
			{
				MoveComp->StopMovementImmediately();
			}
			SetActorLocation(SafeRespawnLocation + FVector(0.0f, 0.0f, 28.0f), false, nullptr, ETeleportType::TeleportPhysics);
			bInvulnerable = true;
			GetWorldTimerManager().ClearTimer(InvulnerabilityTimerHandle);
			GetWorldTimerManager().SetTimer(InvulnerabilityTimerHandle, this, &ARatinhoCharacter::EndInvulnerability, 1.2f, false);
		}
	}
}

void ARatinhoCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	check(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("Horizontal Movement!"), this, &ARatinhoCharacter::MoveHorizontal);
	PlayerInputComponent->BindAxis(TEXT("AimUp"), this, &ARatinhoCharacter::UpdateAimUpAxis);

	PlayerInputComponent->BindAction(TEXT("Jump!"), IE_Pressed, this, &ARatinhoCharacter::HandleJumpPressed);
	PlayerInputComponent->BindAction(TEXT("Jump!"), IE_Released, this, &ARatinhoCharacter::HandleJumpReleased);
	PlayerInputComponent->BindAction(TEXT("Slide!"), IE_Pressed, this, &ARatinhoCharacter::HandleSlidePressed);
	PlayerInputComponent->BindAction(TEXT("Attack"), IE_Pressed, this, &ARatinhoCharacter::HandleAttackPressed);

	FInputActionBinding& PauseBinding = PlayerInputComponent->BindAction(TEXT("Pause"), IE_Pressed, this, &ARatinhoCharacter::TogglePause);
	PauseBinding.bExecuteWhenPaused = true;
}

void ARatinhoCharacter::MoveHorizontal(float Value)
{
	if (bMorto)
	{
		return;
	}

	if (FMath::Abs(Value) > 0.05f)
	{
		if (!bHasMovedOnce)
		{
			bHasMovedOnce = true;
			OnFirstMovement.Broadcast();
		}

		AddMovementInput(FVector(0.0f, 1.0f, 0.0f), Value, false);

		if (Value > 0.05f)
		{
			bOlhandoDireita = true;
			if (PaperFlipbook)
			{
				PaperFlipbook->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
			}
		}
		else if (Value < -0.05f)
		{
			bOlhandoDireita = false;
			if (PaperFlipbook)
			{
				PaperFlipbook->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
			}
		}
	}
}

void ARatinhoCharacter::UpdateAimUpAxis(float Value)
{
	AimUpValue = Value;
}

void ARatinhoCharacter::HandleJumpPressed()
{
	if (bMorto || !GetWorld())
	{
		return;
	}

	bJumpHeld = true;
	const float Now = GetWorld()->GetTimeSeconds();
	LastJumpPressTime = Now;

	if (CanJump())
	{
		Jump();
		LastJumpPressTime = -10.0f;
		LastGroundedTime = -10.0f;
		TriggerSpriteSquash(0.84f, 1.22f);
		if (SomPulo)
		{
			UGameplayStatics::PlaySound2D(this, SomPulo, 0.9f, FMath::FRandRange(0.96f, 1.06f), 0.0f, nullptr, nullptr, true);
		}
		BP_OnJump();
	}
	else if (JumpCurrentCount == 0 && (Now - LastGroundedTime) <= CoyoteTimeSeconds)
	{
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			LaunchCharacter(FVector(0.0f, 0.0f, MoveComp->JumpZVelocity), false, true);
			JumpCurrentCount = 1;
			LastGroundedTime = -10.0f;
			LastJumpPressTime = -10.0f;
			TriggerSpriteSquash(0.84f, 1.22f);
			if (SomPulo)
			{
				UGameplayStatics::PlaySound2D(this, SomPulo, 0.9f, FMath::FRandRange(0.96f, 1.06f), 0.0f, nullptr, nullptr, true);
			}
			BP_OnJump();
		}
	}
}

void ARatinhoCharacter::HandleJumpReleased()
{
	bJumpHeld = false;
	StopJumping();

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		if (MoveComp->Velocity.Z > 220.0f)
		{
			MoveComp->Velocity.Z *= 0.45f;
		}
	}
}

void ARatinhoCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	bCanAirDash = true;

	const float ImpactSpeed = GetCharacterMovement() ? FMath::Abs(GetCharacterMovement()->Velocity.Z) : 400.0f;
	const float ImpactRatio = FMath::Clamp(ImpactSpeed / 900.0f, 0.35f, 1.0f);
	TriggerSpriteSquash(1.0f + 0.28f * ImpactRatio, 1.0f - 0.24f * ImpactRatio);

	if (SomLanding)
	{
		UGameplayStatics::PlaySound2D(this, SomLanding, 0.45f * ImpactRatio, FMath::FRandRange(0.95f, 1.05f), 0.0f, nullptr, nullptr, true);
	}

	if (!bMorto && GetWorld())
	{
		const float Now = GetWorld()->GetTimeSeconds();
		if ((Now - LastJumpPressTime) <= JumpBufferSeconds && CanJump())
		{
			Jump();
			LastJumpPressTime = -10.0f;
			LastGroundedTime = -10.0f;
			TriggerSpriteSquash(0.84f, 1.22f);
			if (SomPulo)
			{
				UGameplayStatics::PlaySound2D(this, SomPulo, 0.9f, FMath::FRandRange(0.96f, 1.06f), 0.0f, nullptr, nullptr, true);
			}
			BP_OnJump();
		}
	}
}

void ARatinhoCharacter::HandleSlidePressed()
{
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (bMorto || !bPodeDeslizar || !MoveComp)
	{
		return;
	}

	const bool bAirborne = MoveComp->IsFalling();
	if (bAirborne && !bCanAirDash)
	{
		return;
	}
	if (bAirborne)
	{
		bCanAirDash = false;
	}

	bPodeDeslizar = false;
	bDeslizando = true;
	bDashInvulnerable = true;

	TriggerSpriteSquash(1.28f, 0.78f);
	AddCameraTrauma(0.14f);

	if (SomSlide)
	{
		UGameplayStatics::PlaySound2D(this, SomSlide, 0.95f, FMath::FRandRange(0.96f, 1.05f), 0.0f, nullptr, nullptr, true);
	}

	const float DirY = bOlhandoDireita ? 920.0f : -920.0f;
	LaunchCharacter(FVector(0.0f, DirY, 0.0f), true, true);
	BP_OnSlide();

	FTimerManager& TM = GetWorldTimerManager();
	TM.ClearTimer(SlideEndTimerHandle);
	TM.ClearTimer(SlideCooldownTimerHandle);
	TM.SetTimer(SlideEndTimerHandle, this, &ARatinhoCharacter::FinishSlide, 0.26f, false);
	TM.SetTimer(SlideCooldownTimerHandle, this, &ARatinhoCharacter::ResetSlideCooldown, 0.58f, false);
}

void ARatinhoCharacter::FinishSlide()
{
	bDeslizando = false;
	bDashInvulnerable = false;
}

void ARatinhoCharacter::ResetSlideCooldown()
{
	bPodeDeslizar = true;
}

void ARatinhoCharacter::HandleAttackPressed()
{
	if (AimUpValue > 0.5f)
	{
		HandleShootUp();
	}
	else
	{
		HandleShootHorizontal();
	}
}

void ARatinhoCharacter::HandleShootHorizontal()
{
	const FVector Offset(0.0f, bOlhandoDireita ? 55.0f : -55.0f, 10.0f);
	const FRotator Rot(0.0f, bOlhandoDireita ? 90.0f : -90.0f, 0.0f);
	ExecuteShoot(Offset, Rot);
}

void ARatinhoCharacter::HandleShootUp()
{
	const FVector Offset(0.0f, 0.0f, 75.0f);
	const FRotator Rot(90.0f, 90.0f, 0.0f);
	ExecuteShoot(Offset, Rot);
}

void ARatinhoCharacter::ExecuteShoot(const FVector& SpawnOffset, const FRotator& SpawnRotation)
{
	if (bMorto || !bPodeAtirar || !GetWorld())
	{
		return;
	}

	bPodeAtirar = false;
	bAtacando = true;

	TriggerSpriteSquash(1.14f, 0.90f);
	AddCameraTrauma(0.10f);

	if (SomTiro)
	{
		UGameplayStatics::PlaySound2D(this, SomTiro, 0.85f, FMath::FRandRange(0.95f, 1.06f), 0.0f, nullptr, nullptr, true);
	}

	if (ProjetilClass)
	{
		const FTransform SpawnTransform(SpawnRotation, GetActorLocation() + SpawnOffset, FVector::OneVector);
		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.Instigator = this;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AProjetilActor>(ProjetilClass, SpawnTransform, Params);
	}

	BP_OnShoot();

	FTimerManager& TM = GetWorldTimerManager();
	TM.ClearTimer(AttackEndTimerHandle);
	TM.ClearTimer(ShootCooldownTimerHandle);
	TM.SetTimer(AttackEndTimerHandle, this, &ARatinhoCharacter::FinishAttack, 0.16f, false);
	TM.SetTimer(ShootCooldownTimerHandle, this, &ARatinhoCharacter::ResetShootCooldown, 0.24f, false);
}

void ARatinhoCharacter::FinishAttack()
{
	bAtacando = false;
}

void ARatinhoCharacter::ResetShootCooldown()
{
	bPodeAtirar = true;
}

void ARatinhoCharacter::AddCoins(int32 Amount)
{
	if (Amount == 0)
	{
		return;
	}
	Bank += Amount;
	OnCoinsChanged.Broadcast(Bank);
	BP_OnCoinCollected(Bank);

	if (AProjetoGameplayGameMode* GM = Cast<AProjetoGameplayGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->NotifyCoinsCollected(Bank);
		GM->RefreshGateUnlockState();
	}
}

void ARatinhoCharacter::TakeDamageHit(int32 Damage, const FVector& KnockbackImpulse)
{
	if (bMorto || bInvulnerable || bDashInvulnerable || Damage <= 0)
	{
		return;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth - Damage, 0, MaxHealth);
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

	if (SomHit)
	{
		UGameplayStatics::PlaySound2D(this, SomHit, 1.0f, FMath::FRandRange(0.94f, 1.06f), 0.0f, nullptr, nullptr, true);
	}

	TriggerHitStop(0.055f, 0.08f);
	AddCameraTrauma(0.55f);
	TriggerSpriteSquash(0.75f, 1.30f);

	if (CurrentHealth <= 0)
	{
		Morrer();
		return;
	}

	if (!KnockbackImpulse.IsNearlyZero())
	{
		LaunchCharacter(KnockbackImpulse, true, true);
	}

	bInvulnerable = true;
	GetWorldTimerManager().ClearTimer(InvulnerabilityTimerHandle);
	GetWorldTimerManager().SetTimer(InvulnerabilityTimerHandle, this, &ARatinhoCharacter::EndInvulnerability, 1.15f, false);
}

bool ARatinhoCharacter::Heal(int32 Amount)
{
	if (bMorto || Amount <= 0 || CurrentHealth >= MaxHealth)
	{
		return false;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0, MaxHealth);
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
	TriggerSpriteSquash(1.16f, 0.88f);
	return true;
}

void ARatinhoCharacter::SetCheckpointLocation(const FVector& NewLoc)
{
	SafeRespawnLocation = NewLoc;
}

void ARatinhoCharacter::EndInvulnerability()
{
	bInvulnerable = false;
	if (IsValid(PaperFlipbook))
	{
		PaperFlipbook->SetSpriteColor(FLinearColor::White);
	}
}

void ARatinhoCharacter::AddCameraTrauma(float Amount)
{
	CameraTrauma = FMath::Clamp(CameraTrauma + Amount, 0.0f, 1.0f);
}

void ARatinhoCharacter::TriggerHitStop(float DurationSeconds, float TimeDilation)
{
	if (!GetWorld() || DurationSeconds <= 0.0f || UGameplayStatics::IsGamePaused(this))
	{
		return;
	}

	++HitStopToken;
	bHitStopActive = true;
	HitStopEndRealTime = FPlatformTime::Seconds() + static_cast<double>(DurationSeconds);
	UGameplayStatics::SetGlobalTimeDilation(this, FMath::Clamp(TimeDilation, 0.02f, 1.0f));
}

void ARatinhoCharacter::TriggerSpriteSquash(float ScaleHoriz, float ScaleVert)
{
	SpriteScaleMult = FVector2D(ScaleHoriz, ScaleVert);
}

void ARatinhoCharacter::UpdateCameraAndFeel(float DeltaSeconds)
{
	const float TimeDilation = GetWorld() ? FMath::Max(UGameplayStatics::GetGlobalTimeDilation(this), 0.001f) : 1.0f;
	const float UnscaledDelta = DeltaSeconds / TimeDilation;

	// Dynamic horizontal look-ahead on SpringArm clamped inside level bounds so camera never shows outer void
	if (IsValid(SpringArm))
	{
		float TargetOffsetY = bOlhandoDireita ? 130.0f : -130.0f;
		if (LevelMaxY - LevelMinY > CameraEdgeMarginY * 2.0f)
		{
			const float ActorY = GetActorLocation().Y;
			const float ClampedCenterY = FMath::Clamp(ActorY + TargetOffsetY, LevelMinY + CameraEdgeMarginY, LevelMaxY - CameraEdgeMarginY);
			TargetOffsetY = ClampedCenterY - ActorY;
		}
		SpringArm->SocketOffset.Y = FMath::FInterpTo(SpringArm->SocketOffset.Y, TargetOffsetY, UnscaledDelta, 4.5f);
	}

	// Decaying trauma shake on Camera offset (never shakes the collision capsule)
	if (IsValid(Camera))
	{
		if (CameraTrauma > 0.0f)
		{
			CameraTrauma = FMath::Max(0.0f, CameraTrauma - 2.2f * UnscaledDelta);
			const float Shake = CameraTrauma * CameraTrauma;
			ShakeClock += UnscaledDelta * 36.0f;

			const float OffY = 24.0f * Shake * FMath::Sin(ShakeClock * 1.7f);
			const float OffZ = 18.0f * Shake * FMath::Sin(ShakeClock * 2.3f);
			const float Roll = 1.8f * Shake * FMath::Sin(ShakeClock * 1.1f);

			Camera->SetRelativeLocation(FVector(0.0f, OffY, OffZ));
			Camera->SetRelativeRotation(FRotator(0.0f, 0.0f, Roll));
		}
		else
		{
			Camera->SetRelativeLocation(FVector::ZeroVector);
			Camera->SetRelativeRotation(FRotator::ZeroRotator);
		}
	}

	// Squash/stretch settle back to (1,1) + i-frames blink feedback
	SpriteScaleMult.X = FMath::FInterpTo(SpriteScaleMult.X, 1.0f, UnscaledDelta, 15.0f);
	SpriteScaleMult.Y = FMath::FInterpTo(SpriteScaleMult.Y, 1.0f, UnscaledDelta, 15.0f);
	if (IsValid(PaperFlipbook))
	{
		constexpr float BaseScale = 4.8f;
		PaperFlipbook->SetRelativeScale3D(FVector(BaseScale * SpriteScaleMult.X, BaseScale, BaseScale * SpriteScaleMult.Y));

		if (bInvulnerable && GetWorld())
		{
			const float PulseAlpha = 0.68f + 0.30f * FMath::Cos(GetWorld()->GetTimeSeconds() * 12.0f);
			PaperFlipbook->SetSpriteColor(FLinearColor(1.0f, 0.72f, 0.72f, PulseAlpha));
		}
		else if (bDashInvulnerable)
		{
			PaperFlipbook->SetSpriteColor(FLinearColor(0.82f, 0.95f, 1.0f, 0.90f));
		}
		else
		{
			PaperFlipbook->SetSpriteColor(FLinearColor::White);
		}
	}
}

void ARatinhoCharacter::PlayFootstepSFX()
{
	USoundBase* StepSound = SomStepGrass;
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true).ToLower();
	if (LevelName.Contains(TEXT("burgo")))
	{
		StepSound = SomStepWood ? SomStepWood : SomStepRock;
	}
	else if (LevelName.Contains(TEXT("castelo")))
	{
		StepSound = SomStepRock;
	}

	if (StepSound)
	{
		UGameplayStatics::PlaySound2D(this, StepSound, 0.30f, FMath::FRandRange(0.90f, 1.12f), 0.0f, nullptr, nullptr, true);
	}
}

void ARatinhoCharacter::TogglePause()
{
	if (bMorto)
	{
		return;
	}

	if (bHitStopActive && GetWorld())
	{
		UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
		bHitStopActive = false;
	}

	if (UGameplayStatics::IsGamePaused(this))
	{
		ResumeFromPause();
	}
	else
	{
		UGameplayStatics::SetGamePaused(this, true);
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			if (PauseWidgetClass)
			{
				PauseWidget = CreateWidget<UUserWidget>(PC, PauseWidgetClass);
				if (PauseWidget)
				{
					PauseWidget->AddToViewport(10);
				}
			}
			PC->bShowMouseCursor = true;
			FInputModeGameAndUI InputMode;
			if (PauseWidget)
			{
				if (UProjetoMenuWidgetBase* MenuWidget = Cast<UProjetoMenuWidgetBase>(PauseWidget))
				{
					if (UWidget* FocusWidget = MenuWidget->GetInitialFocusWidget())
					{
						InputMode.SetWidgetToFocus(FocusWidget->TakeWidget());
					}
					else
					{
						InputMode.SetWidgetToFocus(PauseWidget->TakeWidget());
					}
				}
				else
				{
					InputMode.SetWidgetToFocus(PauseWidget->TakeWidget());
				}
			}
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PC->SetInputMode(InputMode);
		}
		OnPauseStateChanged.Broadcast(true);
	}
}

void ARatinhoCharacter::ResumeFromPause()
{
	if (IsValid(PauseWidget))
	{
		PauseWidget->RemoveFromParent();
		PauseWidget = nullptr;
	}
	UGameplayStatics::SetGamePaused(this, false);
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->bShowMouseCursor = false;
		FInputModeGameOnly InputMode;
		PC->SetInputMode(InputMode);
	}
	OnPauseStateChanged.Broadcast(false);
}

void ARatinhoCharacter::Morrer()
{
	if (bMorto)
	{
		return;
	}
	bMorto = true;
	CurrentHealth = 0;
	OnHealthChanged.Broadcast(0, MaxHealth);

	if (bHitStopActive && GetWorld())
	{
		UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
		bHitStopActive = false;
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
	}

	AddCameraTrauma(0.85f);

	if (SomMorte)
	{
		UGameplayStatics::PlaySound2D(this, SomMorte, 1.0f, 1.0f, 0.0f, nullptr, nullptr, true);
	}

	OnPlayerDied.Broadcast();
	BP_OnDied();

	GetWorldTimerManager().ClearTimer(GameOverTimerHandle);
	GetWorldTimerManager().SetTimer(GameOverTimerHandle, this, &ARatinhoCharacter::ShowGameOverScreen, 0.85f, false);
}

void ARatinhoCharacter::ShowGameOverScreen()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		PC = UGameplayStatics::GetPlayerController(this, 0);
	}
	if (!PC)
	{
		return;
	}

	if (GameOverWidgetClass)
	{
		if (UUserWidget* GameOverWidget = CreateWidget<UUserWidget>(PC, GameOverWidgetClass))
		{
			GameOverWidget->AddToViewport(10);
			FInputModeUIOnly InputMode;
			if (UProjetoMenuWidgetBase* MenuWidget = Cast<UProjetoMenuWidgetBase>(GameOverWidget))
			{
				if (UWidget* FocusWidget = MenuWidget->GetInitialFocusWidget())
				{
					InputMode.SetWidgetToFocus(FocusWidget->TakeWidget());
				}
				else
				{
					InputMode.SetWidgetToFocus(GameOverWidget->TakeWidget());
				}
			}
			else
			{
				InputMode.SetWidgetToFocus(GameOverWidget->TakeWidget());
			}
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PC->SetInputMode(InputMode);
		}
	}
	PC->bShowMouseCursor = true;
}

void ARatinhoCharacter::UpdateAnimation()
{
	if (!PaperFlipbook)
	{
		return;
	}

	UPaperFlipbook* DesiredFlipbook = FlipbookIdle;
	bool bShouldLoop = true;

	if (bMorto)
	{
		DesiredFlipbook = FlipbookDie;
		bShouldLoop = false;
	}
	else if (bAtacando)
	{
		DesiredFlipbook = FlipbookAttack;
		bShouldLoop = false;
	}
	else if (bDeslizando)
	{
		DesiredFlipbook = FlipbookSlide;
		bShouldLoop = true;
	}
	else if (GetCharacterMovement() && GetCharacterMovement()->IsFalling())
	{
		const FVector Vel = GetVelocity();
		if (Vel.Z > 0.0f)
		{
			DesiredFlipbook = (JumpCurrentCount >= 2 && FlipbookSomersault) ? FlipbookSomersault : FlipbookJump;
		}
		else
		{
			DesiredFlipbook = FlipbookFall;
		}
		bShouldLoop = true;
	}
	else
	{
		const FVector Vel = GetVelocity();
		DesiredFlipbook = (FMath::Abs(Vel.Y) > 10.0f) ? FlipbookRun : FlipbookIdle;
		bShouldLoop = true;
	}

	if (DesiredFlipbook && PaperFlipbook->GetFlipbook() != DesiredFlipbook)
	{
		PaperFlipbook->SetLooping(bShouldLoop);
		PaperFlipbook->SetFlipbook(DesiredFlipbook);
		PaperFlipbook->PlayFromStart();
	}
	else
	{
		PaperFlipbook->SetLooping(bShouldLoop);
	}
}
