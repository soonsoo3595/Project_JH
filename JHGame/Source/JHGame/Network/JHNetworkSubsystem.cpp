#include "Network/JHNetworkSubsystem.h"
#include "HAL/PlatformTime.h"
#include "JHProtocol.h"
#include "Network/JHTcpConnection.h"
#include "SocketSubsystem.h"

static constexpr double ResponseTimeoutSeconds = 5.0;

UJHNetworkSubsystem::UJHNetworkSubsystem() = default;
UJHNetworkSubsystem::~UJHNetworkSubsystem() = default;

void UJHNetworkSubsystem::Deinitialize()
{
	JH_ASSERT_DEV(IsInGameThread(), TEXT("Network 종료는 게임 스레드에서 수행해야 합니다."));
	bShuttingDown = true;
	ShutdownConnection();
	OnPacketReceived.Clear();
	OnDisconnected.Clear();
	Super::Deinitialize();
}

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

EJHStatusCode UJHNetworkSubsystem::SendRequest(Protocol::PacketId InPacketId, Protocol::PacketId InResponsePacketId,
	TFunctionRef<bool(uint64, TArray<uint8>&)> InEncode, const FJHRequestCompleted& InCompletion)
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
		RequestCompletion = InCompletion;
	}
	return Status;
}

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
	if (Connection->IsFinished() && Connection->HasEvents() == false)
	{
		const EJHStatusCode Status = Connection->GetTerminalStatus();
		const FJHPacketSent SendCallback = Completion;
		const FJHRequestCompleted RequestCallback = RequestCompletion;

		// 이전 연결과 상태를 먼저 정리해야 결과 콜백 안에서 재접속할 수 있다.
		ShutdownConnection();
		RequestCallback.ExecuteIfBound(Status, false);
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
	if (Connection->HasEvents() == false)
	{
		CheckResponseTimeout(FPlatformTime::Seconds());
	}
	return Connection.IsValid();
}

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

void UJHNetworkSubsystem::HandlePacketReceived(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload)
{
	if (FJHProtocol::IsResponsePacketId(InPacketId))
	{
		if (PendingRequestId == 0 || InPacketId != ExpectedResponsePacketId || ResponseDeadline == 0.0)
		{
			return;
		}
		uint64 RequestId = 0;
		bool bSuccess = false;
		if (FJHProtocol::DecodeResponse(InPacketId, InPayload, RequestId, bSuccess) == false)
		{
			CompleteRequest(EJHStatusCode::NetworkReceiveFailed, false);
			return;
		}
		if (RequestId == PendingRequestId)
		{
			CompleteRequest(EJHStatusCode::Success, bSuccess);
		}
		return;
	}

	OnPacketReceived.Broadcast(InPacketId, InPayload);
}

void UJHNetworkSubsystem::CheckResponseTimeout(double InTimeSeconds)
{
	if (ResponseDeadline > 0.0 && InTimeSeconds >= ResponseDeadline)
	{
		CompleteRequest(EJHStatusCode::NetworkResponseTimeout, false);
	}
}

void UJHNetworkSubsystem::CompleteRequest(const EJHStatusCode InStatusCode, bool bInSuccess)
{
	if (PendingRequestId == 0)
	{
		return;
	}

	const FJHRequestCompleted Callback = RequestCompletion;
	ResetRequest();
	Callback.ExecuteIfBound(InStatusCode, bInSuccess);
}

void UJHNetworkSubsystem::ResetRequest()
{
	ResponseDeadline = 0.0;
	PendingRequestId = 0;
	ExpectedResponsePacketId = Protocol::PACKET_ID_UNSPECIFIED;
	RequestCompletion.Unbind();
}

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
