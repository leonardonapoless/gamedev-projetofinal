#include "Game/ProjetoGameInstance.h"

void UProjetoGameInstance::ResetRunProgress()
{
	bVillaAllCoinsCollected = false;
	bBurgoAllCoinsCollected = false;
	TotalRunCoins = 0;
	TotalRunEnemiesDefeated = 0;
}

void UProjetoGameInstance::RecordStageCleared(const FString& LevelName, int32 CoinsCollected, int32 TotalCoinsInLevel, int32 EnemiesDefeated)
{
	const FString Lower = LevelName.ToLower();
	const bool bAllCoins = (TotalCoinsInLevel > 0) && (CoinsCollected >= TotalCoinsInLevel);

	if (Lower.Contains(TEXT("villa")))
	{
		bVillaAllCoinsCollected = bAllCoins;
	}
	else if (Lower.Contains(TEXT("burgo")))
	{
		bBurgoAllCoinsCollected = bAllCoins;
	}

	TotalRunCoins += FMath::Max(0, CoinsCollected);
	TotalRunEnemiesDefeated += FMath::Max(0, EnemiesDefeated);
}

int32 UProjetoGameInstance::GetMaxHealthForLevel(const FString& LevelName) const
{
	const FString Lower = LevelName.ToLower();
	if (Lower.Contains(TEXT("castelo")) && HasEarnedExtraCasteloLife())
	{
		return 2;
	}
	return 1;
}
