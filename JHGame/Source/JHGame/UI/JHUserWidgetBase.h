#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "JHUserWidgetBase.generated.h"

UCLASS(Abstract)
class JHGAME_API UJHUserWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "UI")
	virtual void Open();

	UFUNCTION(BlueprintCallable, Category = "UI")
	virtual void Close();
};
