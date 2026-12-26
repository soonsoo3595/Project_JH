#pragma once

#include "CoreMinimal.h"
#include "Containers/Queue.h"
#include "HAL/CriticalSection.h"
#include "HAL/Runnable.h"
#include "HAL/ThreadSafeCounter.h"
#include "JHProtocol.h"
#include "Templates/Atomic.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Templates/Function.h"
#endif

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
	EJHNetworkEventType Type = EJHNetworkEventType::Sent; // 송신 완료 또는 패킷 수신
	Protocol::PacketId PacketId = Protocol::PACKET_ID_UNSPECIFIED; // 수신한 패킷의 종류
	double TimeSeconds = 0.0; // 응답 시간 초과를 판단할 때 쓰는 워커의 이벤트 기록 시각
	TArray<uint8> Payload; // 헤더를 제외한 수신 데이터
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
	// false일 때만 OutEmptyTimeSeconds가 유효하며, 빈 큐 확인과 같은 잠금 안에서 기록한다.
	bool HasEvents(double& OutEmptyTimeSeconds) const;
	bool IsFinished() const;
	EJHStatusCode GetTerminalStatus() const;

private:
	bool Connect(FSocket& InSocket);
	EJHStatusCode RunConnected(FSocket& InSocket);
	EJHStatusCode ReceivePackets(FSocket& InSocket, TArray<uint8>& InOutBuffer);
	bool PublishEvent(FJHNetworkEvent&& InEvent);

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
	friend struct FJHF2TestAccess;
	// 로컬 자동화 검사에서만 설정한다. 기본값은 제품 연결·시각을 유지한다.
	int32 TestServerPort = 0;
	TFunction<double()> TestClock;
#endif

private:
	ISocketSubsystem& Sockets;											// 소켓 생성과 오류 조회에 사용하는 서브시스템

	TUniquePtr<FRunnableThread> Thread;									// TCP 송수신 전용 워커 스레드
	TQueue<TArray<uint8>, EQueueMode::Spsc> Outgoing;					// 게임 스레드가 넣고 워커가 꺼내는 송신 패킷
	TQueue<FJHNetworkEvent, EQueueMode::Spsc> Incoming;					// 워커가 넣고 게임 스레드가 꺼내는 이벤트
	mutable FCriticalSection IncomingMutex; // 이벤트 시각 기록·게시와 꺼내기·빈 큐 시각 확보를 직렬화한다.

	FThreadSafeCounter IncomingCount;									// 수신 큐에 쌓이는 이벤트 수를 제한하는 카운터
	TAtomic<bool> bStopRequested { false };								// 게임 스레드가 워커에 종료를 요청했는지 여부
	TAtomic<bool> bFinished { false };									// 워커가 소켓 정리를 마쳤는지 여부

	EJHStatusCode TerminalStatus = EJHStatusCode::NetworkDisconnected;	// 워커가 기록한 연결 종료 사유
};
