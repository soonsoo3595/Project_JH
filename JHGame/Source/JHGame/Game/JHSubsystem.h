#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

// 게임 스레드에서 GameInstance 서브시스템을 조회한다.
struct FJHSubsystem
{
public:
	template <typename TSubsystem>
	static TSubsystem* Get(const UGameInstance* InGameInstance)
	{
		if (IsValid(InGameInstance) == false)
		{
			return nullptr;
		}

		return UGameInstance::GetSubsystem<TSubsystem>(InGameInstance);
	}

	template <typename TSubsystem>
	static TSubsystem* Get(const UObject* InWorldContextObject)
	{
		if (IsValid(InWorldContextObject) == false)
		{
			return nullptr;
		}

		const UWorld* World = InWorldContextObject->GetWorld();
		if (IsValid(World) == false)
		{
			return nullptr;
		}

		return Get<TSubsystem>(World->GetGameInstance());
	}
};
