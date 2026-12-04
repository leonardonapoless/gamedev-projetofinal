#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "ProjetoMenuButton.generated.h"

/** Button with a visible focus outline for keyboard and gamepad navigation. */
UCLASS()
class PROJETOFINAL_API UProjetoMenuButton : public UButton
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
};
