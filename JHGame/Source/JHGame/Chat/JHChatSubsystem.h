#pragma once

#include "CoreMinimal.h"
#include "Game/JHSubsystemBase.h"
#include "JHProtocol.h"
#include "JHChatSubsystem.generated.h"

namespace Protocol
{
	class S_TEXT_RESULT;
}

DECLARE_MULTICAST_DELEGATE_OneParam(FJHTextSent, EJHStatusCode);
DECLARE_MULTICAST_DELEGATE_TwoParams(FJHTextReceived, uint64, const FString&);

UCLASS()
class JHGAME_API UJHChatSubsystem : public UJHSubsystemBase
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& InCollection) override;
	virtual void Deinitialize() override;
	EJHStatusCode SendText(const FString& InText);

public:
	FJHTextSent OnTextSent;			// 서버의 전송 처리 결과
	FJHTextReceived OnTextReceived;	// 서버가 방송한 발신 세션과 본문

private:
	void HandleTextResponse(EJHStatusCode InStatusCode, const Protocol::S_TEXT_RESULT* InResponse);
	void HandlePacketReceived(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload);
};
