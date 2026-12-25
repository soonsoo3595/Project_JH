#pragma once

#include "Player/JHPlayerControllerBase.h"
#include "JHLoginPlayerController.generated.h"

class UJHChatWidget;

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
	void HandleLoginCompleted(EJHStatusCode InStatusCode);

private:
	UPROPERTY(EditDefaultsOnly, Category = "Login")
	TSubclassOf<UJHUserWidgetBase> LoginWidgetClass = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UJHUserWidgetBase> LoginWidget = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Chat")
	TSubclassOf<UJHChatWidget> ChatWidgetClass = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UJHChatWidget> ChatWidget = nullptr;
};
