#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ProjetoMigrateCommandlet.generated.h"

/** Migrates Gameplay Blueprints to C++ base classes and restores all level instance overrides. */
UCLASS()
class UProjetoMigrateCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UProjetoMigrateCommandlet();
	virtual int32 Main(const FString& Params) override;
};
