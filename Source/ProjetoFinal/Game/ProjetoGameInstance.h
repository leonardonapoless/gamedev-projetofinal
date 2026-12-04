#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "ProjetoGameInstance.generated.h"

/** Persistent run state across level transitions: tracks 100% coin mastery in Villa & Burgo for Castelo's bonus life. */
UCLASS()
class PROJETOFINAL_API UProjetoGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Progression")
	void ResetRunProgress();

	UFUNCTION(BlueprintCallable, Category="Progression")
	void RecordStageCleared(const FString& LevelName, int32 CoinsCollected, int32 TotalCoinsInLevel, int32 EnemiesDefeated);

	UFUNCTION(BlueprintPure, Category="Progression")
	bool HasEarnedExtraCasteloLife() const { return bVillaAllCoinsCollected && bBurgoAllCoinsCollected; }

	UFUNCTION(BlueprintPure, Category="Progression")
	int32 GetMaxHealthForLevel(const FString& LevelName) const;

	UFUNCTION(BlueprintPure, Category="Progression")
	bool IsVillaAllCoinsCollected() const { return bVillaAllCoinsCollected; }

	UFUNCTION(BlueprintPure, Category="Progression")
	bool IsBurgoAllCoinsCollected() const { return bBurgoAllCoinsCollected; }

	UFUNCTION(BlueprintPure, Category="Progression")
	int32 GetTotalRunCoins() const { return TotalRunCoins; }

	UFUNCTION(BlueprintPure, Category="Progression")
	int32 GetTotalRunEnemiesDefeated() const { return TotalRunEnemiesDefeated; }

private:
	UPROPERTY()
	bool bVillaAllCoinsCollected = false;

	UPROPERTY()
	bool bBurgoAllCoinsCollected = false;

	UPROPERTY()
	int32 TotalRunCoins = 0;

	UPROPERTY()
	int32 TotalRunEnemiesDefeated = 0;
};
