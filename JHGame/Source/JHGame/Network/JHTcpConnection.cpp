#include "Network/JHTcpConnection.h"
#include "HAL/PlatformTime.h"
#include "HAL/RunnableThread.h"
#include "IPAddress.h"
#include "JHProtocol.h"
#include "Misc/ScopeLock.h"
#include "SocketSubsystem.h"
#include "Sockets.h"

static constexpr int32 ServerPort = 7777;				// 접속할 서버 포트
static constexpr double SocketTimeoutSeconds = 3.0;		// 접속과 패킷 송신에 각각 적용하는 제한 시간(초)
static constexpr int32 MaxQueuedEvents = 256;			// 게임 스레드가 꺼내기 전까지 보관할 최대 이벤트 수

// 소켓을 만들 때 사용할 언리얼 소켓 서브시스템을 받아 둔다.
FJHTcpConnection::FJHTcpConnection(ISocketSubsystem& InSockets)
	: Sockets(InSockets)
{
}

// 멤버가 사라지기 전에 워커에 종료를 요청하고 끝날 때까지 기다린다.
FJHTcpConnection::~FJHTcpConnection()
{
	Stop();
	if (Thread.IsValid())
	{
		Thread->WaitForCompletion();
	}
}

// 워커 스레드를 시작한다. 서버 접속은 Run에서 진행한다.
bool FJHTcpConnection::Start()
{
	Thread.Reset(FRunnableThread::Create(this, TEXT("JHNetworkThread")));
	return Thread.IsValid();
}

// 워커가 다음 반복에서 멈추도록 종료를 요청한다.
void FJHTcpConnection::Stop()
{
	bStopRequested.Store(true);
}

// 게임 스레드에서 헤더까지 완성된 패킷을 송신 큐에 넣는다.
bool FJHTcpConnection::EnqueuePacket(const TArray<uint8>& InPacket)
{
	return Outgoing.Enqueue(InPacket);
}

// 게임 스레드에서 송신 완료 또는 수신 이벤트를 하나 꺼낸다.
bool FJHTcpConnection::DequeueEvent(FJHNetworkEvent& OutEvent)
{
	FScopeLock Lock(&IncomingMutex);
	if (Incoming.Dequeue(OutEvent) == false)
	{
		return false;
	}
	IncomingCount.Decrement();
	return true;
}

// 게임 스레드가 아직 꺼내지 않은 이벤트가 있는지 확인한다.
bool FJHTcpConnection::HasEvents(double& OutEmptyTimeSeconds) const
{
	FScopeLock Lock(&IncomingMutex);
	if (Incoming.IsEmpty() == false)
	{
		return true;
	}
	OutEmptyTimeSeconds = FPlatformTime::Seconds();
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
	if (TestClock)
	{
		OutEmptyTimeSeconds = TestClock();
	}
#endif
	return false;
}

// 워커가 소켓 정리까지 마쳤는지 확인한다.
bool FJHTcpConnection::IsFinished() const
{
	return bFinished.Load();
}

// 워커가 작업을 마친 뒤 연결이 끝난 이유를 반환한다.
EJHStatusCode FJHTcpConnection::GetTerminalStatus() const
{
	JH_ASSERT(IsFinished(), TEXT("종료 상태는 워커 완료 후 조회해야 합니다."));
	return TerminalStatus;
}

// 워커에서 이벤트 발생 시각을 기록하고 게임 스레드로 전달한다.
bool FJHTcpConnection::PublishEvent(FJHNetworkEvent&& InEvent)
{
	FScopeLock Lock(&IncomingMutex);
	if (IncomingCount.GetValue() >= MaxQueuedEvents)
	{
		return false;
	}
	InEvent.TimeSeconds = FPlatformTime::Seconds();
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
	if (TestClock)
	{
		InEvent.TimeSeconds = TestClock();
	}
#endif
	IncomingCount.Increment();
	if (Incoming.Enqueue(MoveTemp(InEvent)) == false)
	{
		IncomingCount.Decrement();
		return false;
	}
	return true;
}

// 워커에서 소켓을 만들고 서버에 연결한 뒤 송수신을 시작한다.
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

// 논블로킹 방식으로 접속을 요청하고 제한 시간 안에 연결됐는지 확인한다.
bool FJHTcpConnection::Connect(FSocket& InSocket)
{
	const TSharedRef<FInternetAddr> Address = Sockets.CreateInternetAddr(FNetworkProtocolTypes::IPv4);
	bool bValidAddress = false;
	Address->SetIp(TEXT("127.0.0.1"), bValidAddress);
	Address->SetPort(ServerPort);
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
	if (TestServerPort != 0)
	{
		Address->SetPort(TestServerPort);
	}
#endif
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

// 종료 요청이나 오류가 있을 때까지 송신과 수신을 번갈아 처리한다.
EJHStatusCode FJHTcpConnection::RunConnected(FSocket& InSocket)
{
	TArray<uint8> Sending; // 현재 송신 중인 패킷
	TArray<uint8> ReceiveBuffer; // 완성되지 않은 패킷을 다음 수신까지 보관하는 버퍼
	int32 SendOffset = 0; // 부분 송신 후 다음에 보낼 바이트의 위치
	double SendDeadline = 0.0; // 현재 패킷의 송신을 끝내야 하는 시각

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

// 수신 데이터를 누적하고 완성된 패킷마다 이벤트를 하나씩 만든다.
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

	int32 Offset = 0; // 누적 버퍼에서 다음 패킷을 읽을 위치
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
