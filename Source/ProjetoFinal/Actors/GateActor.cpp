#include "Actors/GateActor.h"

#include "Blueprint/UserWidget.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Game/ProjetoGameInstance.h"
#include "Game/ProjetoGameplayGameMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UI/ProjetoMenuWidgetBase.h"
#include "PaperSprite.h"
#include "PaperSpriteComponent.h"
#include "Player/RatinhoCharacter.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AGateActor::AGateActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	RootComponent = SceneRoot;

	GateArchSprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("GateArchSprite"));
	GateArchSprite->SetupAttachment(SceneRoot);
	GateArchSprite->SetRelativeLocation(FVector(4.0f, 0.0f, PortcullisBaseZ));
	GateArchSprite->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	GateArchSprite->SetRelativeScale3D(FVector(DoorBaseScale, DoorBaseScale, DoorBaseScale));
	GateArchSprite->SetCollisionProfileName(TEXT("NoCollision"));
	GateArchSprite->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UPaperSprite> ArchSpriteFinder(TEXT("/Game/ASSETS/Overhaul/Sprites/S_TransitionDoor_Opened.S_TransitionDoor_Opened"));
	if (ArchSpriteFinder.Succeeded())
	{
		GateArchSprite->SetSprite(ArchSpriteFinder.Object);
	}
	else
	{
		static ConstructorHelpers::FObjectFinder<UPaperSprite> FallbackArchFinder(TEXT("/Game/ASSETS/Textures/castle-arch_Sprite.castle-arch_Sprite"));
		if (FallbackArchFinder.Succeeded())
		{
			GateArchSprite->SetSprite(FallbackArchFinder.Object);
		}
	}

	GatePortcullisSprite = CreateDefaultSubobject<UPaperSpriteComponent>(TEXT("GatePortcullisSprite"));
	GatePortcullisSprite->SetupAttachment(SceneRoot);
	GatePortcullisSprite->SetRelativeLocation(FVector(-4.0f, 0.0f, PortcullisBaseZ));
	GatePortcullisSprite->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	GatePortcullisSprite->SetRelativeScale3D(FVector(DoorBaseScale, DoorBaseScale, DoorBaseScale));
	GatePortcullisSprite->SetCollisionProfileName(TEXT("NoCollision"));
	GatePortcullisSprite->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UPaperSprite> PortcullisSpriteFinder(TEXT("/Game/ASSETS/Overhaul/Sprites/S_TransitionDoor_Closed.S_TransitionDoor_Closed"));
	if (PortcullisSpriteFinder.Succeeded())
	{
		GatePortcullisSprite->SetSprite(PortcullisSpriteFinder.Object);
	}
	else
	{
		static ConstructorHelpers::FObjectFinder<UPaperSprite> FallbackDoorFinder(TEXT("/Game/ASSETS/Textures/castle-portcullis_Sprite.castle-portcullis_Sprite"));
		if (FallbackDoorFinder.Succeeded())
		{
			GatePortcullisSprite->SetSprite(FallbackDoorFinder.Object);
		}
	}

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetupAttachment(SceneRoot);
	Box->InitBoxExtent(FVector(160.0f, 90.0f, 120.0f));
	Box->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	Box->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Box->SetGenerateOverlapEvents(true);

	LuzPortal = CreateDefaultSubobject<UPointLightComponent>(TEXT("LuzPortal"));
	LuzPortal->SetupAttachment(SceneRoot);
	LuzPortal->SetRelativeLocation(FVector(-40.0f, 0.0f, 110.0f));
	LuzPortal->SetAttenuationRadius(480.0f);
	LuzPortal->SetIntensity(6500.0f);
	LuzPortal->SetLightColor(FLinearColor(1.0f, 0.16f, 0.14f, 1.0f), true);

	static ConstructorHelpers::FObjectFinder<USoundBase> VictorySFX(TEXT("/Game/Audio/SC_SFX_Vitoria.SC_SFX_Vitoria"));
	if (VictorySFX.Succeeded())
	{
		SomVitoria = VictorySFX.Object;
	}
}

void AGateActor::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(Box))
	{
		Box->OnComponentBeginOverlap.AddDynamic(this, &AGateActor::HandleBoxBeginOverlap);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("AGateActor(%s): Box component invalid at BeginPlay"), *GetName());
	}

	if (AProjetoGameplayGameMode* GM = Cast<AProjetoGameplayGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->OnGateUnlockStateChanged.AddDynamic(this, &AGateActor::HandleGateStateChanged);
		GM->SetPortalCoinsNeeded(MoedasNecessarias);
		bWasUnlocked = GM->IsPortalUnlocked();
		PortcullisOpenAlpha = bWasUnlocked ? 1.0f : 0.0f;
		ApplyDoorOpenVisual(PortcullisOpenAlpha);
		UpdatePortalLight(bWasUnlocked);
	}
}

void AGateActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AProjetoGameplayGameMode* GM = Cast<AProjetoGameplayGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->OnGateUnlockStateChanged.RemoveDynamic(this, &AGateActor::HandleGateStateChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void AGateActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float TargetAlpha = bWasUnlocked ? 1.0f : 0.0f;
	if (!FMath::IsNearlyEqual(PortcullisOpenAlpha, TargetAlpha, 0.002f))
	{
		PortcullisOpenAlpha = FMath::FInterpTo(PortcullisOpenAlpha, TargetAlpha, DeltaSeconds, 3.6f);
		ApplyDoorOpenVisual(PortcullisOpenAlpha);
	}
}

void AGateActor::ApplyDoorOpenVisual(float Alpha)
{
	if (!IsValid(GatePortcullisSprite))
	{
		return;
	}
	// Smooth hinged door swing reveal: narrow horizontally toward left hinge and fade as doorway opens
	const float ClampedAlpha = FMath::Clamp(Alpha, 0.0f, 1.0f);
	const float ScaleX = FMath::Lerp(DoorBaseScale, 0.25f, ClampedAlpha);
	const float HingeShiftY = -48.0f * ClampedAlpha;
	GatePortcullisSprite->SetRelativeLocation(FVector(-4.0f, HingeShiftY, PortcullisBaseZ));
	GatePortcullisSprite->SetRelativeScale3D(FVector(ScaleX, DoorBaseScale, DoorBaseScale));
	GatePortcullisSprite->SetSpriteColor(FLinearColor(1.0f, 1.0f, 1.0f, 1.0f - ClampedAlpha));
	GatePortcullisSprite->SetVisibility(ClampedAlpha < 0.98f);
}

void AGateActor::HandleGateStateChanged(bool bUnlocked, int32 CoinsHave, int32 CoinsNeeded, int32 EnemiesLeft)
{
	UpdatePortalLight(bUnlocked);
	if (bUnlocked && !bWasUnlocked)
	{
		bWasUnlocked = true;
		if (SomVitoria)
		{
			UGameplayStatics::PlaySound2D(this, SomVitoria, 0.65f, 1.15f, 0.0f, nullptr, nullptr, true);
		}
		if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Player->AddCameraTrauma(0.32f);
		}
		BP_OnPortalUnlocked();

		// If the player was already standing inside the doorway when the final enemy died, trigger completion now.
		if (!bTriggered && IsValid(Box))
		{
			if (ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
			{
				if (!Player->IsDead() && Box->IsOverlappingActor(Player))
				{
					FHitResult DummyHit;
					HandleBoxBeginOverlap(Box, Player, nullptr, 0, false, DummyHit);
				}
			}
		}
	}
}

void AGateActor::UpdatePortalLight(bool bUnlocked)
{
	if (!IsValid(LuzPortal))
	{
		return;
	}
	const FLinearColor LightColor = bUnlocked
		? FLinearColor(0.28f, 1.0f, 0.56f, 1.0f)
		: FLinearColor(1.0f, 0.16f, 0.14f, 1.0f);
	LuzPortal->SetLightColor(LightColor, true);
	LuzPortal->SetIntensity(bUnlocked ? 12000.0f : 5200.0f);
}

void AGateActor::HandleBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bTriggered || !IsValid(OtherActor))
	{
		return;
	}

	ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(OtherActor);
	if (!Player || Player->IsDead())
	{
		return;
	}

	AProjetoGameplayGameMode* GM = Cast<AProjetoGameplayGameMode>(UGameplayStatics::GetGameMode(this));
	if (GM && !GM->IsPortalUnlocked())
	{
		return;
	}

	bTriggered = true;

	if (UProjetoGameInstance* GI = Cast<UProjetoGameInstance>(UGameplayStatics::GetGameInstance(this)))
	{
		const FString CurrentLevel = UGameplayStatics::GetCurrentLevelName(this, true);
		const int32 Collected = GM ? GM->GetCollectedStageCoins() : Player->GetCoins();
		const int32 TotalCoins = GM ? GM->GetTotalStageCoins() : Collected;
		const int32 EnemiesDefeated = GM ? GM->GetEnemiesDefeated() : 0;
		GI->RecordStageCleared(CurrentLevel, Collected, TotalCoins, EnemiesDefeated);
	}

	if (SomVitoria)
	{
		UGameplayStatics::PlaySound2D(this, SomVitoria, 1.0f, 1.0f, 0.0f, nullptr, nullptr, true);
	}

	if (bUltimoNivel)
	{
		if (UCharacterMovementComponent* MoveComp = Player->GetCharacterMovement())
		{
			MoveComp->DisableMovement();
		}
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (!VictoryWidgetClass)
			{
				VictoryWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/UI/WBP_Victory.WBP_Victory_C"));
			}
			if (VictoryWidgetClass)
			{
				if (UUserWidget* VictoryWidget = CreateWidget<UUserWidget>(PC, VictoryWidgetClass))
				{
					VictoryWidget->AddToViewport(10);
					FInputModeUIOnly InputMode;
					if (UProjetoMenuWidgetBase* MenuWidget = Cast<UProjetoMenuWidgetBase>(VictoryWidget))
					{
						if (UWidget* FocusWidget = MenuWidget->GetInitialFocusWidget())
						{
							InputMode.SetWidgetToFocus(FocusWidget->TakeWidget());
						}
						else
						{
							InputMode.SetWidgetToFocus(VictoryWidget->TakeWidget());
						}
					}
					else
					{
						InputMode.SetWidgetToFocus(VictoryWidget->TakeWidget());
					}
					InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
					PC->SetInputMode(InputMode);
				}
			}
			PC->bShowMouseCursor = true;
		}
	}
	else if (!ProximoNivel.IsNone())
	{
		UGameplayStatics::OpenLevel(this, ProximoNivel, true);
	}
}
