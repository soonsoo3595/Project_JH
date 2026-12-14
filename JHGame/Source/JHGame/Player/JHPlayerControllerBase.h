#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UI/JHUserWidgetBase.h"
#include "JHPlayerControllerBase.generated.h"

UCLASS()
class JHGAME_API AJHPlayerControllerBase : public APlayerController
{
	GENERATED_BODY()

public:
	AJHPlayerControllerBase();
};
