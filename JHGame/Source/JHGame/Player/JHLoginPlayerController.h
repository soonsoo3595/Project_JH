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
	virtual void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Login")
	TSubclassOf<UJHUserWidgetBase> LoginWidgetClass = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UJHUserWidgetBase> LoginWidget = nullptr;
};
