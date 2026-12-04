#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ProjetoVerifyCommandlet.generated.h"

/** End-to-end verification of C++ Blueprint parents, UI constraints, and level actor integrity. */
UCLASS()
class UProjetoVerifyCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UProjetoVerifyCommandlet();
	virtual int32 Main(const FString& Params) override;
};
