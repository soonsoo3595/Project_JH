#pragma once

#include "Player/JHPlayerControllerBase.h"
#include "JHLoginPlayerController.generated.h"

UCLASS()
class JHGAME_API AJHLoginPlayerController : public AJHPlayerControllerBase
{
	GENERATED_BODY()

public:
	AJHLoginPlayerController();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Login")
	TSubclassOf<UJHUserWidgetBase> LoginWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UJHUserWidgetBase> LoginWidget;
};
