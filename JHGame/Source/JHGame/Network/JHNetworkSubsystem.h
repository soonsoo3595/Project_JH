#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Game/JHSubsystemBase.h"
#include "JHProtocol.h"
#include "Network/JHTcpConnection.h"
#include "Templates/Function.h"
#include "JHNetworkSubsystem.generated.h"

DECLARE_DELEGATE_OneParam(FJHPacketSent, EJHStatusCode);
DECLARE_DELEGATE_OneParam(FJHRequestFinished, EJHStatusCode);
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

	EJHStatusCode SendPacket(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload, const FJHPacketSent& InCompletion);

	// 요청과 응답에 request_id가 필요하며 한 번에 한 요청만 기다린다.
	// 응답 포인터는 콜백 실행 중에만 유효하며 통신 오류 시 nullptr이다.
	template <typename TRequest, typename TReceiver, typename TResponse>
	EJHStatusCode SendRequest(Protocol::PacketId InPacketId, Protocol::PacketId InResponsePacketId,
		TRequest& InRequest, TReceiver* InReceiver, void (TReceiver::*InHandler)(EJHStatusCode, const TResponse*))
	{
		using FResponseHandler = TDelegate<void(EJHStatusCode, const TResponse*)>;
		const FResponseHandler Handler = FResponseHandler::CreateUObject(InReceiver, InHandler);
		const TSharedRef<TResponse> Response = MakeShared<TResponse>();

		return SendRequestInternal(InPacketId, InResponsePacketId,
			// 1. 요청은 즉시 직렬화하므로 참조로 받는다.
			[&InRequest](uint64 InRequestId, TArray<uint8>& OutPayload)
			{
				InRequest.set_request_id(InRequestId);
				return FJHProtocol::SerializeMessage(InRequest, OutPayload);
			},
			// 2. 응답을 복원하고 요청 번호를 읽는다.
			[Response](const TArray<uint8>& InPayload, uint64& OutRequestId)
			{
				if (FJHProtocol::DeserializeMessage(InPayload, *Response) == false)
				{
					return false;
				}
				OutRequestId = Response->request_id();
				return OutRequestId != 0;
			},
			// 3. 수신 객체가 유효하면 결과를 전달한다.
			FJHRequestFinished::CreateLambda([Response, Handler](EJHStatusCode InStatusCode)
			{
				Handler.ExecuteIfBound(InStatusCode, InStatusCode == EJHStatusCode::Success ? &Response.Get() : nullptr);
			}));
	}

public:
	FJHPacketReceived		OnPacketReceived;	// 방송처럼 요청에 대한 응답이 아닌 패킷을 알린다.
	FJHNetworkDisconnected	OnDisconnected;		// 연결이 끊긴 이유를 알린다.

private:
	using FResponseDecoder = TFunction<bool(const TArray<uint8>&, uint64&)>;
	EJHStatusCode SendRequestInternal(Protocol::PacketId InPacketId, Protocol::PacketId InResponsePacketId,
		TFunctionRef<bool(uint64, TArray<uint8>&)> InEncode, const FResponseDecoder& InDecode, const FJHRequestFinished& InCompletion);

private:
	bool StartConnection();
	bool TickNetwork(float InDeltaTime);
	void CompleteSend(double InSentTimeSeconds);
	void HandlePacketReceived(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload);
	void CheckResponseTimeout(double InTimeSeconds);
	void CompleteRequest(const EJHStatusCode InStatusCode);
	void ResetRequest();
	void ShutdownConnection();

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
	friend struct FJHF2TestAccess;
	// 빈 큐 시각을 확보한 뒤 잠금 밖에서 게임 스레드만 지연하는 검사 지점이다.
	TFunction<void(double)> TestAfterEmptyQueueSnapshot;
#endif

private:
	TUniquePtr<FJHTcpConnection> Connection;	// 소켓 송수신을 담당하는 연결 객체
	FTSTicker::FDelegateHandle TickerHandle;	// TickNetwork 등록을 해제할 때 쓰는 핸들
	FJHPacketSent Completion;					// 송신이 끝나면 실행할 콜백
	FResponseDecoder DecodeResponse;			// 응답을 읽고 요청 번호를 꺼내는 함수
	FJHRequestFinished RequestCompletion;		// 서버 응답이나 통신 실패를 전달할 콜백

private:
	double ResponseDeadline = 0.0;				// 응답을 기다릴 마지막 시각. 0이면 아직 기한이 없다.
	uint64 NextRequestId = 1;					// 다음 요청에 부여할 번호
	uint64 PendingRequestId = 0;				// 응답을 기다리는 요청 번호. 0이면 대기 중인 요청이 없다.

	// 기다리는 응답의 종류. 예를 들어 S_LOGIN_RESULT
	Protocol::PacketId ExpectedResponsePacketId = Protocol::PACKET_ID_UNSPECIFIED; 

	bool bSendPending = false;					// 송신 완료를 기다리는 중인지 여부
	bool bShuttingDown = false;					// 종료 중이라 새 요청을 받지 않는지 여부
};
