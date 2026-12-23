#pragma once

#include "CoreMinimal.h"
#include "Containers/Queue.h"
#include "HAL/Runnable.h"
#include "HAL/ThreadSafeCounter.h"
#include "JHProtocol.h"
#include "Templates/Atomic.h"

class FSocket;
class FRunnableThread;
class ISocketSubsystem;

enum class EJHNetworkEventType : uint8
{
	Sent,
	Received
};

struct FJHNetworkEvent
{
	EJHNetworkEventType Type = EJHNetworkEventType::Sent;
	Protocol::PacketId PacketId = Protocol::PACKET_ID_UNSPECIFIED;
	double TimeSeconds = 0.0;
	TArray<uint8> Payload;
};

// 소켓은 워커 스레드만 사용한다. 큐의 반대편은 게임 스레드다.
class FJHTcpConnection final : public FRunnable
{
public:
	explicit FJHTcpConnection(ISocketSubsystem& InSockets);
	virtual ~FJHTcpConnection() override;
	virtual uint32 Run() override;
	virtual void Stop() override;

	bool Start();
	bool EnqueuePacket(const TArray<uint8>& InPacket);
	bool DequeueEvent(FJHNetworkEvent& OutEvent);
	bool HasEvents() const;
	bool IsFinished() const;
	EJHStatusCode GetTerminalStatus() const;

private:
	bool Connect(FSocket& InSocket);
	EJHStatusCode RunConnected(FSocket& InSocket);
	EJHStatusCode ReceivePackets(FSocket& InSocket, TArray<uint8>& InOutBuffer);
	bool PublishEvent(FJHNetworkEvent&& InEvent);

private:
	ISocketSubsystem& Sockets;
	TUniquePtr<FRunnableThread> Thread;
	TQueue<TArray<uint8>, EQueueMode::Spsc> Outgoing;
	TQueue<FJHNetworkEvent, EQueueMode::Spsc> Incoming;
	FThreadSafeCounter IncomingCount;
	TAtomic<bool> bStopRequested { false };
	TAtomic<bool> bFinished { false };
	EJHStatusCode TerminalStatus = EJHStatusCode::NetworkDisconnected;
};
