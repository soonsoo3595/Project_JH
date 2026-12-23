#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Game/JHSubsystemBase.h"
#include "JHProtocol.h"
#include "Network/JHTcpConnection.h"
#include "Templates/Function.h"
#include "JHNetworkSubsystem.generated.h"

DECLARE_DELEGATE_OneParam(FJHPacketSent, EJHStatusCode);
DECLARE_DELEGATE_TwoParams(FJHRequestCompleted, EJHStatusCode, bool);
DECLARE_MULTICAST_DELEGATE_TwoParams(FJHPacketReceived, Protocol::PacketId, const TArray<uint8>&);
DECLARE_MULTICAST_DELEGATE_OneParam(FJHNetworkDisconnected, EJHStatusCode);

UCLASS()
class JHGAME_API UJHNetworkSubsystem : public UJHSubsystemBase
{
	GENERATED_BODY()

public:
	UJHNetworkSubsystem();
	virtual ~UJHNetworkSubsystem() override;
	virtual void Deinitialize() override;

	// 첫 송신 요청에서 연결을 시작하고 이후 송신에서 같은 연결을 사용한다.
	// Success는 작업 접수이며 모든 결과 통지는 게임 스레드에서 수행한다.
	EJHStatusCode SendPacket(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload, const FJHPacketSent& InCompletion);

	// 페이로드 생성 함수는 호출 중에만 사용한다. 응답 ID와 요청 ID가 일치할 때 완료한다.
	// 현재 연결당 하나의 응답 대기 요청을 허용한다. 완료 시 서버의 처리 성공 여부를 전달한다.
	// GameInstance 종료 시 진행 중인 작업과 결과 콜백은 폐기한다.
	EJHStatusCode SendRequest(Protocol::PacketId InPacketId, Protocol::PacketId InResponsePacketId,
		TFunctionRef<bool(uint64, TArray<uint8>&)> InEncode, const FJHRequestCompleted& InCompletion);

public:
	FJHPacketReceived OnPacketReceived;
	FJHNetworkDisconnected OnDisconnected;

private:
	bool StartConnection();
	bool TickNetwork(float InDeltaTime);
	void CompleteSend(double InSentTimeSeconds);
	void HandlePacketReceived(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload);
	void CheckResponseTimeout(double InTimeSeconds);
	void CompleteRequest(const EJHStatusCode InStatusCode, bool bInSuccess);
	void ResetRequest();
	void ShutdownConnection();

private:
	TUniquePtr<FJHTcpConnection> Connection;
	FTSTicker::FDelegateHandle TickerHandle;
	FJHPacketSent Completion;
	FJHRequestCompleted RequestCompletion;
	double ResponseDeadline = 0.0;
	uint64 NextRequestId = 1;
	uint64 PendingRequestId = 0;
	Protocol::PacketId ExpectedResponsePacketId = Protocol::PACKET_ID_UNSPECIFIED;
	bool bSendPending = false;
	bool bShuttingDown = false;
};
