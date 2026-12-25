#include "JHLoginGameMode.h"
#include "Player/JHLoginPlayerController.h"

AJHLoginGameMode::AJHLoginGameMode()
{
	PlayerControllerClass = AJHLoginPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
}
