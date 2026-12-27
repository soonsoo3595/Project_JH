#pragma once

#include "Core/Lock.h"
#include "Types.h"
#include "StatusCode.h"
#include "Container.h"
#include "NetAddress.h"

#include <windows.h>
#include <functional>

enum class ServiceType : uint8
{
	None,
	Server,
	Client
};

using SessionFactory = std::function<SessionRef(void)>;

enum class ServiceState : uint8
{
	Created,
	Starting,
	Running,
	Stopping,
	Draining,
	Stopped,
	Faulted
};

struct ServiceLifetime
{
	ServiceState state = ServiceState::Created;
	int32 creating = 0;
	int32 ownedSessions = 0;
	int32 activeSessions = 0;
	int32 pendingIo = 0;
	int32 submitting = 0;
	int32 callbacks = 0;
	int32 dispatching = 0;
	uint64 releasedSessions = 0;
};

class Service : public std::enable_shared_from_this<Service>
{
	friend class Session;

public:
	Service(ServiceType type, NetAddress address, SessionFactory factory, int32 maxSessionCount = 1);
	virtual ~Service() = default;

	Service(const Service&) = delete;
	Service& operator=(const Service&) = delete;
	Service(Service&&) = delete;
	Service& operator=(Service&&) = delete;

public:
	virtual StatusCode  Start();
	virtual StatusCode  Stop();

	StatusCode			Register(IocpObjectRef iocpObject) const;
	StatusCode			Dispatch(uint32 timeoutMs = INFINITE) const;

	// 호출 시점의 세션 목록에 송신한다. 일부 실패해도 나머지 세션은 계속 시도한다.
	StatusCode			Broadcast(SendBufferRef sendBuffer);

	StatusCode			CreateSession(OUT SessionRef& session);
	StatusCode			AddSession(SessionRef session);
	StatusCode			RemoveSession(SessionRef session);
	// 잠금 간 값을 모은 진단 스냅샷이며 종료 장벽을 대신하지 않는다.
	ServiceLifetime GetLifetime();

public:
	ServiceType			GetType() const noexcept			{ return _type; }
	NetAddress			GetAddress() const noexcept			{ return _address; }
	int32 				GetMaxSessionCount() const noexcept { return _maxSessionCount; }

protected:
	ServiceType			_type = ServiceType::None;
	NetAddress 			_address{};
	IocpCoreRef			_iocpCore;
	USE_LOCK;

protected:
	SessionFactory					_sessionFactory;
	HashMap<uint64, SessionRef>		_sessions;
	HashMap<uint64, SessionRef> _ownedSessions;
	Atomic<int32> _creatingSessions{0};
	uint64 _releasedSessions = 0;
	Atomic<ServiceState> _state{ServiceState::Created};
	int32							_maxSessionCount = 0;

private:
	// 준비 중부터 최종화 완료까지 보유한다. 최종화 주체만 전체 소유를 반납한다.
	void ReleaseSession(SessionRef session);
};

class ServerService : public Service
{
public:
	ServerService(NetAddress targetAddress, SessionFactory factory, int32 maxSessionCount = 1);

	virtual StatusCode Start() override;
	virtual StatusCode Stop() override;

private:
	ListenerRef	_listener = nullptr;
};

class ClientService : public Service
{
public:
	ClientService(NetAddress targetAddress, SessionFactory factory, int32 maxSessionCount = 1);

	virtual StatusCode Start() override;
};
