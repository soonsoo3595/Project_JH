#include "Network/JHNetworkSubsystem.h"
#include "JHProtocol.h"
#include "Network/JHTcpConnection.h"
#include "SocketSubsystem.h"

static constexpr double ResponseTimeoutSeconds = 5.0;

UJHNetworkSubsystem::UJHNetworkSubsystem() = default;
UJHNetworkSubsystem::~UJHNetworkSubsystem() = default;

// 종료할 때 연결을 닫고 대기 중인 콜백과 등록된 이벤트를 정리한다.
void UJHNetworkSubsystem::Deinitialize()
{
	JH_ASSERT_DEV(IsInGameThread(), TEXT("Network 종료는 게임 스레드에서 수행해야 합니다."));
	bShuttingDown = true;
	ShutdownConnection();
	OnPacketReceived.Clear();
	OnDisconnected.Clear();
	Super::Deinitialize();
}

// 서버 응답을 기다리지 않고, 송신이 끝나면 결과를 알린다.
// 첫 송신 요청에서 연결을 시작하고 이후 송신에서 같은 연결을 사용한다.
// Success는 작업 접수이며 모든 결과 통지는 게임 스레드에서 수행한다.
EJHStatusCode UJHNetworkSubsystem::SendPacket(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload, const FJHPacketSent& InCompletion)
{
	JH_ASSERT_DEV(IsInGameThread(), TEXT("패킷 송신 요청은 게임 스레드에서 호출해야 합니다."));
	if (bShuttingDown)
	{
		return EJHStatusCode::NetworkNotConnected;
	}
	if (bSendPending)
	{
		return EJHStatusCode::NetworkBusy;
	}
	if (FJHProtocol::IsServerPacketId(InPacketId))
	{
		return EJHStatusCode::NetworkInvalidPacketId;
	}

	TArray<uint8> Packet;
	if (FJHProtocol::MakePacket(InPacketId, InPayload, Packet) == false)
	{
		return FJHProtocol::IsValidPacketId(InPacketId) ? EJHStatusCode::NetworkPacketTooLarge : EJHStatusCode::NetworkInvalidPacketId;
	}
	if (Connection.IsValid() == false && StartConnection() == false)
	{
		return EJHStatusCode::NetworkNotConnected;
	}
	if (Connection->IsFinished())
	{
		return EJHStatusCode::NetworkNotConnected;
	}
	if (Connection->EnqueuePacket(Packet) == false)
	{
		return EJHStatusCode::NetworkSendFailed;
	}

	bSendPending = true;
	Completion = InCompletion;
	return EJHStatusCode::Success;
}

// 요청 번호를 발급하고 송신이 접수되면 응답 처리 함수를 저장한다.
EJHStatusCode UJHNetworkSubsystem::SendRequestInternal(Protocol::PacketId InPacketId, Protocol::PacketId InResponsePacketId,
	TFunctionRef<bool(uint64, TArray<uint8>&)> InEncode, const FResponseDecoder& InDecode, const FJHRequestFinished& InCompletion)
{
	JH_ASSERT_DEV(IsInGameThread(), TEXT("요청은 게임 스레드에서 호출해야 합니다."));
	if (bShuttingDown)
	{
		return EJHStatusCode::NetworkNotConnected;
	}
	if (PendingRequestId != 0 || bSendPending)
	{
		return EJHStatusCode::NetworkBusy;
	}

	if (FJHProtocol::IsResponsePacketId(InResponsePacketId) == false)
	{
		return EJHStatusCode::NetworkInvalidPacketId;
	}

	const uint64 RequestId = NextRequestId++;
	if (NextRequestId == 0)
	{
		NextRequestId = 1;
	}
	TArray<uint8> Payload;
	if (InEncode(RequestId, Payload) == false)
	{
		return EJHStatusCode::NetworkSerializeFailed;
	}

	const EJHStatusCode Status = SendPacket(InPacketId, Payload, FJHPacketSent());
	if (Status == EJHStatusCode::Success)
	{
		PendingRequestId = RequestId;
		ExpectedResponsePacketId = InResponsePacketId;
		DecodeResponse = InDecode;
		RequestCompletion = InCompletion;
	}
	return Status;
}

// TCP 연결 작업과 게임 스레드의 이벤트 처리를 시작한다.
bool UJHNetworkSubsystem::StartConnection()
{
	ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	if (Sockets == nullptr)
	{
		return false;
	}

	Connection = MakeUnique<FJHTcpConnection>(*Sockets);
	if (Connection->Start() == false)
	{
		Connection.Reset();
		return false;
	}

	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UJHNetworkSubsystem::TickNetwork));
	return true;
}

// 워커가 보낸 이벤트를 게임 스레드에서 처리한다.
bool UJHNetworkSubsystem::TickNetwork(float InDeltaTime)
{
	JH_ASSERT_DEV(IsInGameThread(), TEXT("패킷 결과는 게임 스레드에서 전달해야 합니다."));
	FJHNetworkEvent Event;
	for (int32 Index = 0; Index < 64 && Connection.IsValid() && Connection->DequeueEvent(Event); ++Index)
	{
		// 게임 스레드가 늦게 처리하더라도 실제 수신 시각으로 타임아웃을 판단한다.
		CheckResponseTimeout(Event.TimeSeconds);
		if (Connection.IsValid() == false)
		{
			return false;
		}
		if (Event.Type == EJHNetworkEventType::Sent)
		{
			CompleteSend(Event.TimeSeconds);
		}
		else
		{
			HandlePacketReceived(Event.PacketId, Event.Payload);
		}
	}

	if (Connection.IsValid() == false)
	{
		return false;
	}
	double EmptyQueueTimeSeconds = 0.0;
	if (Connection->IsFinished() && Connection->HasEvents(EmptyQueueTimeSeconds) == false)
	{
		const EJHStatusCode Status = Connection->GetTerminalStatus();
		const FJHPacketSent SendCallback = Completion;
		const FJHRequestFinished RequestCallback = RequestCompletion;

		// 이전 연결과 상태를 먼저 정리해야 결과 콜백 안에서 재접속할 수 있다.
		ShutdownConnection();
		RequestCallback.ExecuteIfBound(Status);
		if (bShuttingDown == false)
		{
			SendCallback.ExecuteIfBound(Status);
		}
		if (bShuttingDown == false)
		{
			OnDisconnected.Broadcast(Status);
		}
		return false;
	}
	if (Connection->HasEvents(EmptyQueueTimeSeconds) == false)
	{
		// 빈 큐 확인 뒤 게시된 이벤트보다 늦은 현재 시각으로 만료시키지 않는다.
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
		if (TestAfterEmptyQueueSnapshot)
		{
			TestAfterEmptyQueueSnapshot(EmptyQueueTimeSeconds);
		}
#endif
		CheckResponseTimeout(EmptyQueueTimeSeconds);
	}
	return Connection.IsValid();
}

// 송신 완료를 알리고 응답 대기 시간을 재기 시작한다.
void UJHNetworkSubsystem::CompleteSend(double InSentTimeSeconds)
{
	if (bSendPending == false)
	{
		return;
	}
	bSendPending = false;
	if (PendingRequestId != 0 && ResponseDeadline == 0.0)
	{
		ResponseDeadline = InSentTimeSeconds + ResponseTimeoutSeconds;
	}
	const FJHPacketSent Callback = Completion;
	Completion.Unbind();
	Callback.ExecuteIfBound(EJHStatusCode::Success);
}

// 요청에 대한 응답과 일반 수신 패킷을 구분한다.
void UJHNetworkSubsystem::HandlePacketReceived(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload)
{
	if (FJHProtocol::IsResponsePacketId(InPacketId))
	{
		if (PendingRequestId == 0 || InPacketId != ExpectedResponsePacketId || ResponseDeadline == 0.0)
		{
			return;
		}
		uint64 RequestId = 0;
		if (DecodeResponse(InPayload, RequestId) == false)
		{
			CompleteRequest(EJHStatusCode::NetworkReceiveFailed);
			return;
		}
		if (RequestId == PendingRequestId)
		{
			CompleteRequest(EJHStatusCode::Success);
		}
		return;
	}

	OnPacketReceived.Broadcast(InPacketId, InPayload);
}

// 응답 기한이 지나면 요청을 시간 초과로 처리한다.
void UJHNetworkSubsystem::CheckResponseTimeout(double InTimeSeconds)
{
	if (ResponseDeadline > 0.0 && InTimeSeconds >= ResponseDeadline)
	{
		CompleteRequest(EJHStatusCode::NetworkResponseTimeout);
	}
}

// 대기 상태를 정리한 뒤 요청 결과를 알린다.
void UJHNetworkSubsystem::CompleteRequest(const EJHStatusCode InStatusCode)
{
	if (PendingRequestId == 0)
	{
		return;
	}

	// 콜백 안에서 바로 다음 요청을 보낼 수 있도록 기존 요청부터 정리한다.
	const FJHRequestFinished Callback = RequestCompletion;
	ResetRequest();
	Callback.ExecuteIfBound(InStatusCode);
}

// 현재 요청의 번호, 기한, 콜백을 비운다.
void UJHNetworkSubsystem::ResetRequest()
{
	ResponseDeadline = 0.0;
	PendingRequestId = 0;
	ExpectedResponsePacketId = Protocol::PACKET_ID_UNSPECIFIED;
	DecodeResponse = nullptr;
	RequestCompletion.Unbind();
}

// 이벤트 처리를 멈추고 TCP 연결을 정리한다.
void UJHNetworkSubsystem::ShutdownConnection()
{
	FTSTicker::RemoveTicker(TickerHandle);
	TickerHandle.Reset();
	Completion.Unbind();
	bSendPending = false;
	ResetRequest();
	// Connection 소멸자는 중단 요청 후 워커가 종료될 때까지 합류한다.
	Connection.Reset();
}
