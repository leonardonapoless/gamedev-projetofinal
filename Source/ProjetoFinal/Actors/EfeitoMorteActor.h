#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EfeitoMorteActor.generated.h"

class UPaperFlipbookComponent;

/** One-shot death burst flipbook spawned when an enemy is defeated. */
UCLASS()
class PROJETOFINAL_API AEfeitoMorteActor : public AActor
{
	GENERATED_BODY()

public:
	AEfeitoMorteActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	UPaperFlipbookComponent* PaperFlipbook;
};
