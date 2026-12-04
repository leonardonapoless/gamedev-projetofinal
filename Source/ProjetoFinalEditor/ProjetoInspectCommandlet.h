#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ProjetoInspectCommandlet.generated.h"

UCLASS()
class UProjetoInspectCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UProjetoInspectCommandlet();
	virtual int32 Main(const FString& Params) override;
};
