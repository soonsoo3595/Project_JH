#include "JHGameModeBase.h"
#include "Character/JHCharacterBase.h"
#include "Player/JHPlayerControllerBase.h"

AJHGameModeBase::AJHGameModeBase()
{
	PlayerControllerClass = AJHPlayerControllerBase::StaticClass();
	DefaultPawnClass = AJHCharacterBase::StaticClass();
}
