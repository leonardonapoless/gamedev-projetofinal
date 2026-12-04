#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ProjetoBuildLevelsCommandlet.generated.h"

/** Rebuilds all 4 maps (0-menu, 1-villa, 2-burgo, 3-castelo) with multi-depth scenery, atmospheric lighting, checkpoints, moving platforms, bounce pads, hazards, crates, and curated enemy waves. */
UCLASS()
class UProjetoBuildLevelsCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UProjetoBuildLevelsCommandlet();
	virtual int32 Main(const FString& Params) override;
};