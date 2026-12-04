#include "Game/ProjetoGameplayGameMode.h"

#include "Actors/InimigoActor.h"
#include "Kismet/GameplayStatics.h"
#include "Player/RatinhoCharacter.h"

AProjetoGameplayGameMode::AProjetoGameplayGameMode()
{
	DefaultPawnClass = nullptr;
}

void AProjetoGameplayGameMode::BeginPlay()
{
	Super::BeginPlay();
	RefreshGateUnlockState();
	OnStageCoinsUpdated.Broadcast(CollectedStageCoins, TotalStageCoins, AreAllStageCoinsCollected());
}

void AProjetoGameplayGameMode::RegisterExpectedCoins(int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}
	TotalStageCoins += Amount;
	OnStageCoinsUpdated.Broadcast(CollectedStageCoins, TotalStageCoins, AreAllStageCoinsCollected());
}

void AProjetoGameplayGameMode::NotifyCoinsCollected(int32 NewPlayerTotal)
{
	CollectedStageCoins = FMath::Max(CollectedStageCoins, NewPlayerTotal);
	OnStageCoinsUpdated.Broadcast(CollectedStageCoins, TotalStageCoins, AreAllStageCoinsCollected());
}

void AProjetoGameplayGameMode::RegisterEnemy(AInimigoActor* Enemy)
{
	if (!IsValid(Enemy))
	{
		return;
	}
	PruneInvalidEnemies();

	const bool bAlreadyRegistered = ActiveEnemies.ContainsByPredicate([Enemy](const TWeakObjectPtr<AInimigoActor>& Ptr)
	{
		return Ptr.Get() == Enemy;
	});

	if (!bAlreadyRegistered)
	{
		ActiveEnemies.Add(Enemy);
		++TotalEnemiesSpawned;
		OnEnemiesRemainingChanged.Broadcast(ActiveEnemies.Num(), TotalEnemiesSpawned);
		RefreshGateUnlockState();
	}
}

void AProjetoGameplayGameMode::UnregisterEnemy(AInimigoActor* Enemy)
{
	const int32 PrevCount = ActiveEnemies.Num();
	ActiveEnemies.RemoveAll([Enemy](const TWeakObjectPtr<AInimigoActor>& Ptr)
	{
		return !Ptr.IsValid() || Ptr.Get() == Enemy;
	});

	if (ActiveEnemies.Num() != PrevCount)
	{
		OnEnemiesRemainingChanged.Broadcast(ActiveEnemies.Num(), TotalEnemiesSpawned);
		RefreshGateUnlockState();
	}
}

int32 AProjetoGameplayGameMode::GetRemainingEnemies() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AInimigoActor>& Ptr : ActiveEnemies)
	{
		if (Ptr.IsValid())
		{
			++Count;
		}
	}
	return Count;
}

FText AProjetoGameplayGameMode::GetStageDisplayName() const
{
	if (!OverrideStageDisplayName.IsEmpty())
	{
		return OverrideStageDisplayName;
	}

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true).ToLower();
	if (LevelName.Contains(TEXT("villa")))
	{
		return FText::FromString(TEXT("A VILA"));
	}
	if (LevelName.Contains(TEXT("burgo")))
	{
		return FText::FromString(TEXT("O BURGO"));
	}
	if (LevelName.Contains(TEXT("castelo")))
	{
		return FText::FromString(TEXT("O CASTELO"));
	}
	return FText::FromString(LevelName.ToUpper());
}

void AProjetoGameplayGameMode::SetPortalCoinsNeeded(int32 InCoinsNeeded)
{
	PortalCoinsNeeded = FMath::Max(0, InCoinsNeeded);
	RefreshGateUnlockState();
}

void AProjetoGameplayGameMode::RefreshGateUnlockState()
{
	const int32 Remaining = GetRemainingEnemies();
	int32 CoinsHave = 0;
	if (const ARatinhoCharacter* Player = Cast<ARatinhoCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		CoinsHave = Player->GetCoins();
	}
	const bool bUnlocked = (Remaining <= 0);
	OnGateUnlockStateChanged.Broadcast(bUnlocked, CoinsHave, PortalCoinsNeeded, Remaining);
}

void AProjetoGameplayGameMode::PruneInvalidEnemies()
{
	ActiveEnemies.RemoveAll([](const TWeakObjectPtr<AInimigoActor>& Ptr)
	{
		return !Ptr.IsValid();
	});
}
