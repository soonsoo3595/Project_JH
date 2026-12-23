#include "Network/JHTcpConnection.h"
#include "HAL/PlatformTime.h"
#include "HAL/RunnableThread.h"
#include "IPAddress.h"
#include "JHProtocol.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

static constexpr int32 ServerPort = 7777;
static constexpr double SocketTimeoutSeconds = 3.0;
static constexpr int32 MaxQueuedEvents = 256;

FJHTcpConnection::FJHTcpConnection(ISocketSubsystem& InSockets)
	: Sockets(InSockets)
{
}

FJHTcpConnection::~FJHTcpConnection()
{
	Stop();
	if (Thread.IsValid())
	{
		Thread->WaitForCompletion();
	}
}

bool FJHTcpConnection::Start()
{
	Thread.Reset(FRunnableThread::Create(this, TEXT("JHNetworkThread")));
	return Thread.IsValid();
}

void FJHTcpConnection::Stop()
{
	bStopRequested.Store(true);
}

bool FJHTcpConnection::EnqueuePacket(const TArray<uint8>& InPacket)
{
	return Outgoing.Enqueue(InPacket);
}

bool FJHTcpConnection::DequeueEvent(FJHNetworkEvent& OutEvent)
{
	if (Incoming.Dequeue(OutEvent) == false)
	{
		return false;
	}
	IncomingCount.Decrement();
	return true;
}

bool FJHTcpConnection::HasEvents() const
{
	return Incoming.IsEmpty() == false;
}

bool FJHTcpConnection::IsFinished() const
{
	return bFinished.Load();
}

EJHStatusCode FJHTcpConnection::GetTerminalStatus() const
{
	JH_ASSERT(IsFinished(), TEXT("종료 상태는 워커 완료 후 조회해야 합니다."));
	return TerminalStatus;
}

bool FJHTcpConnection::PublishEvent(FJHNetworkEvent&& InEvent)
{
	if (IncomingCount.GetValue() >= MaxQueuedEvents)
	{
		return false;
	}
	InEvent.TimeSeconds = FPlatformTime::Seconds();
	IncomingCount.Increment();
	if (Incoming.Enqueue(MoveTemp(InEvent)) == false)
	{
		IncomingCount.Decrement();
		return false;
	}
	return true;
}

uint32 FJHTcpConnection::Run()
{
	{
		FUniqueSocket Socket = Sockets.CreateUniqueSocket(NAME_Stream, TEXT("JHBackend"), FNetworkProtocolTypes::IPv4);
		if (Socket.IsValid() && Connect(*Socket))
		{
			TerminalStatus = RunConnected(*Socket);
		}
		else
		{
			TerminalStatus = EJHStatusCode::NetworkNotConnected;
		}
	}
	// 게임 스레드에 완료를 알리기 전에 소켓 소유권을 반납한다.
	bFinished.Store(true);
	return 0;
}

bool FJHTcpConnection::Connect(FSocket& InSocket)
{
	const TSharedRef<FInternetAddr> Address = Sockets.CreateInternetAddr(FNetworkProtocolTypes::IPv4);
	bool bValidAddress = false;
	Address->SetIp(TEXT("127.0.0.1"), bValidAddress);
	Address->SetPort(ServerPort);
	if (bValidAddress == false || InSocket.SetNonBlocking(true) == false || InSocket.Connect(*Address) == false)
	{
		return false;
	}

	const double Deadline = FPlatformTime::Seconds() + SocketTimeoutSeconds;
	while (bStopRequested.Load() == false && FPlatformTime::Seconds() < Deadline)
	{
		if (InSocket.Wait(ESocketWaitConditions::WaitForWrite, FTimespan::FromMilliseconds(50)))
		{
			return InSocket.GetConnectionState() == SCS_Connected;
		}
		if (InSocket.GetConnectionState() == SCS_ConnectionError)
		{
			return false;
		}
	}
	return false;
}

EJHStatusCode FJHTcpConnection::RunConnected(FSocket& InSocket)
{
	TArray<uint8> Sending;
	TArray<uint8> ReceiveBuffer;
	int32 SendOffset = 0;
	double SendDeadline = 0.0;
	while (bStopRequested.Load() == false)
	{
		if (Sending.IsEmpty() && Outgoing.Dequeue(Sending))
		{
			SendOffset = 0;
			SendDeadline = FPlatformTime::Seconds() + SocketTimeoutSeconds;
		}
		if (Sending.IsEmpty() == false)
		{
			if (FPlatformTime::Seconds() >= SendDeadline)
			{
				return EJHStatusCode::NetworkSendFailed;
			}
			int32 BytesSent = 0;
			if (InSocket.Send(Sending.GetData() + SendOffset, Sending.Num() - SendOffset, BytesSent))
			{
				if (BytesSent <= 0)
				{
					return EJHStatusCode::NetworkSendFailed;
				}
				SendOffset += BytesSent;
				if (SendOffset == Sending.Num())
				{
					Sending.Reset();
					if (PublishEvent(FJHNetworkEvent()) == false)
					{
						return EJHStatusCode::NetworkReceiveFailed;
					}
				}
			}
			else if (Sockets.GetLastErrorCode() != SE_EWOULDBLOCK)
			{
				return EJHStatusCode::NetworkSendFailed;
			}
		}

		if (InSocket.Wait(ESocketWaitConditions::WaitForRead, FTimespan::FromMilliseconds(10)))
		{
			const EJHStatusCode ReceiveResult = ReceivePackets(InSocket, ReceiveBuffer);
			if (ReceiveResult != EJHStatusCode::Success)
			{
				return ReceiveResult;
			}
		}
		else if (InSocket.GetConnectionState() == SCS_ConnectionError)
		{
			return EJHStatusCode::NetworkDisconnected;
		}
	}
	return EJHStatusCode::NetworkDisconnected;
}

EJHStatusCode FJHTcpConnection::ReceivePackets(FSocket& InSocket, TArray<uint8>& InOutBuffer)
{
	uint8 Buffer[FJHProtocol::MaxPacketSize];
	int32 BytesRead = 0;
	if (InSocket.Recv(Buffer, UE_ARRAY_COUNT(Buffer), BytesRead) == false)
	{
		return EJHStatusCode::NetworkDisconnected;
	}
	if (BytesRead == 0)
	{
		return EJHStatusCode::Success;
	}
	InOutBuffer.Append(Buffer, BytesRead);

	int32 Offset = 0;
	while (InOutBuffer.Num() - Offset >= FJHProtocol::HeaderSize)
	{
		const uint8* Header = InOutBuffer.GetData() + Offset;
		const uint16 Size = FJHProtocol::ReadPacketSize(Header);
		if (Size < FJHProtocol::HeaderSize || Size > FJHProtocol::MaxPacketSize)
		{
			return EJHStatusCode::NetworkReceiveFailed;
		}
		if (InOutBuffer.Num() - Offset < Size)
		{
			break;
		}
		FJHNetworkEvent Event;
		Event.Type = EJHNetworkEventType::Received;
		Event.PacketId = FJHProtocol::ReadPacketId(Header);
		if (FJHProtocol::IsServerPacketId(Event.PacketId) == false)
		{
			return EJHStatusCode::NetworkInvalidPacketId;
		}
		Event.Payload.Append(Header + FJHProtocol::HeaderSize, Size - FJHProtocol::HeaderSize);
		if (PublishEvent(MoveTemp(Event)) == false)
		{
			return EJHStatusCode::NetworkReceiveFailed;
		}
		Offset += Size;
	}
	if (Offset > 0)
	{
		// 미완성 헤더와 본문만 다음 Recv까지 유지한다.
		InOutBuffer.RemoveAt(0, Offset, EAllowShrinking::No);
	}
	return EJHStatusCode::Success;
}
