#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ProjetoGameplayGameMode.generated.h"

class AInimigoActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnEnemiesRemainingChanged, int32, Remaining, int32, Total);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnGateUnlockStateChanged, bool, bUnlocked, int32, CoinsHave, int32, CoinsNeeded, int32, EnemiesLeft);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnStageCoinsUpdated, int32, Collected, int32, Total, bool, bAllCollected);

/** Gameplay GameMode tracking registered enemies, exact stage coins, stage metadata, and portal unlock state. */
UCLASS()
class PROJETOFINAL_API AProjetoGameplayGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AProjetoGameplayGameMode();

	void RegisterEnemy(AInimigoActor* Enemy);
	void UnregisterEnemy(AInimigoActor* Enemy);

	void RegisterExpectedCoins(int32 Amount);
	void NotifyCoinsCollected(int32 NewPlayerTotal);

	UFUNCTION(BlueprintPure, Category="Gameplay")
	int32 GetRemainingEnemies() const;

	UFUNCTION(BlueprintPure, Category="Gameplay")
	int32 GetTotalEnemies() const { return TotalEnemiesSpawned; }

	UFUNCTION(BlueprintPure, Category="Gameplay")
	int32 GetEnemiesDefeated() const { return FMath::Max(0, TotalEnemiesSpawned - GetRemainingEnemies()); }

	UFUNCTION(BlueprintPure, Category="Gameplay")
	int32 GetTotalStageCoins() const { return TotalStageCoins; }

	UFUNCTION(BlueprintPure, Category="Gameplay")
	int32 GetCollectedStageCoins() const { return CollectedStageCoins; }

	UFUNCTION(BlueprintPure, Category="Gameplay")
	bool AreAllStageCoinsCollected() const { return TotalStageCoins > 0 && CollectedStageCoins >= TotalStageCoins; }

	UFUNCTION(BlueprintPure, Category="Gameplay")
	FText GetStageDisplayName() const;

	UFUNCTION(BlueprintPure, Category="Gameplay")
	bool IsPortalUnlocked() const { return GetRemainingEnemies() <= 0; }

	UFUNCTION(BlueprintCallable, Category="Gameplay")
	void RefreshGateUnlockState();

	void SetPortalCoinsNeeded(int32 InCoinsNeeded);

	UPROPERTY(BlueprintAssignable, Category="Events")
	FOnEnemiesRemainingChanged OnEnemiesRemainingChanged;

	UPROPERTY(BlueprintAssignable, Category="Events")
	FOnGateUnlockStateChanged OnGateUnlockStateChanged;

	UPROPERTY(BlueprintAssignable, Category="Events")
	FOnStageCoinsUpdated OnStageCoinsUpdated;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Stage")
	FText OverrideStageDisplayName;

private:
	void PruneInvalidEnemies();

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<AInimigoActor>> ActiveEnemies;

	int32 TotalEnemiesSpawned = 0;
	int32 PortalCoinsNeeded = 0;
	int32 TotalStageCoins = 0;
	int32 CollectedStageCoins = 0;
};
