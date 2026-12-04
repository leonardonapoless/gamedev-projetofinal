#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ProjetoBuildUICommandlet.generated.h"

/** Imports pixel-art UI textures/fonts and rebuilds all 5 WBP_* widgets with C++ parents. */
UCLASS()
class UProjetoBuildUICommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UProjetoBuildUICommandlet();
	virtual int32 Main(const FString& Params) override;
};
