#include "Core/Service.h"
#include "Core/CoreMacro.h"

#include "Core/IocpCore.h"
#include "Core/Session.h"
#include "Core/SendBuffer.h"
#include "Core/Listener.h"
#include "Core/Logger.h"
#include "Core/Memory.h"

Service::Service(ServiceType type, NetAddress address, SessionFactory factory, int32 maxSessionCount)
	: _type(type), _address(address), _sessionFactory(factory), _maxSessionCount(maxSessionCount)
{
	CORE_ASSERT(_maxSessionCount > 0);
	_sessions.reserve(static_cast<std::size_t>(_maxSessionCount));

	_iocpCore = MakeShared<IocpCore>();
}

StatusCode Service::Start()
{
	if (_iocpCore == nullptr || _iocpCore->IsInitialized() == false)
	{
		return StatusCode::SC_IOCP_NOT_INITIALIZED;
	}

	if (_sessionFactory == nullptr)
	{
		return StatusCode::SC_SERVICE_INVALID_SESSION_FACTORY;
	}

	_state.store(ServiceState::Starting);
	return StatusCode::SC_SUCCESS;
}

StatusCode Service::Stop()
{
	// TODO: 잠금 안에서 세션 목록을 복사하고, 잠금 해제 후 각 세션에 종료 요청.
	return StatusCode::SC_SUCCESS;
}

StatusCode Service::Register(IocpObjectRef iocpObject) const
{
	CORE_ASSERT(_iocpCore != nullptr);
	CORE_ASSERT(iocpObject != nullptr);
	return _iocpCore->Register(iocpObject);
}

StatusCode Service::Dispatch(uint32 timeoutMs) const
{
	CORE_ASSERT(_iocpCore != nullptr);
	return _iocpCore->Dispatch(timeoutMs);
}

StatusCode Service::Broadcast(SendBufferRef sendBuffer)
{
	if (sendBuffer == nullptr || sendBuffer->IsClosed() == false || sendBuffer->GetDataSize() <= 0)
	{
		return StatusCode::SC_NET_INVALID_ARGUMENT;
	}

	Vector<SessionRef> sessions;
	{
		READ_LOCK;
		sessions.reserve(_sessions.size());
		for (const auto& entry : _sessions)
		{
			sessions.push_back(entry.second);
		}
	}

	StatusCode result = StatusCode::SC_SUCCESS;
	for (SessionRef session : sessions)
	{
		const StatusCode sendResult = session->Send(sendBuffer);
		if (result == StatusCode::SC_SUCCESS && sendResult != StatusCode::SC_SUCCESS)
		{
			result = sendResult;
		}
	}
	return result;
}

StatusCode Service::CreateSession(OUT SessionRef& session)
{
	if (_iocpCore == nullptr || _iocpCore->IsInitialized() == false)
	{
		return StatusCode::SC_IOCP_NOT_INITIALIZED;
	}

	if (_sessionFactory == nullptr)
	{
		return StatusCode::SC_SERVICE_INVALID_SESSION_FACTORY;
	}

	_creatingSessions.fetch_add(1);
	SessionRef createdSession = _sessionFactory();
	if (createdSession == nullptr)
	{
		_creatingSessions.fetch_sub(1);
		return StatusCode::SC_SERVICE_SESSION_CREATE_FAILED;
	}

	createdSession->SetService(shared_from_this());
	{
		WRITE_LOCK;
		_ownedSessions.emplace(createdSession->GetSessionId(), createdSession);
	}
	_creatingSessions.fetch_sub(1);
	const StatusCode initResult = createdSession->Init();
	if (initResult != StatusCode::SC_SUCCESS)
	{
		(void)createdSession->RequestClose();
		return initResult;
	}

	const StatusCode result = Register(createdSession);
	if (result != StatusCode::SC_SUCCESS)
	{
		(void)createdSession->RequestClose();
		return result;
	}

	session = createdSession;
	return StatusCode::SC_SUCCESS;
}

StatusCode Service::AddSession(SessionRef session)
{
	if (session == nullptr)
	{
		return StatusCode::SC_SERVICE_INVALID_SESSION;
	}

	const uint64 sessionId = session->GetSessionId();

	int32 currentSessionCount = 0;
	{
		WRITE_LOCK;
		if (_sessions.find(sessionId) != _sessions.end())
		{
			return StatusCode::SC_SUCCESS;
		}

		if (_sessions.size() >= static_cast<std::size_t>(_maxSessionCount))
		{
			return StatusCode::SC_SERVICE_SESSION_LIMIT_REACHED;
		}

		_sessions.emplace(sessionId, session);
		currentSessionCount = static_cast<int32>(_sessions.size());
	}

	LOG_INFO("세션 추가: %d / %d", currentSessionCount, _maxSessionCount);
	return StatusCode::SC_SUCCESS;
}

StatusCode Service::RemoveSession(SessionRef session)
{
	if (session == nullptr)
	{
		return StatusCode::SC_SERVICE_INVALID_SESSION;
	}

	int32 currentSessionCount = 0;
	{
		WRITE_LOCK;
		if (_sessions.erase(session->GetSessionId()) == 0)
		{
			return StatusCode::SC_SERVICE_SESSION_NOT_FOUND;
		}
		currentSessionCount = static_cast<int32>(_sessions.size());
	}

	LOG_INFO("세션 삭제: %d / %d", currentSessionCount, _maxSessionCount);
	return StatusCode::SC_SUCCESS;
}

void Service::ReleaseSession(SessionRef session)
{
	WRITE_LOCK;
	if (_ownedSessions.erase(session->GetSessionId()) != 0)
	{
		++_releasedSessions;
	}
}

ServiceLifetime Service::GetLifetime()
{
	ServiceLifetime result;
	Vector<SessionRef> sessions;
	{
		READ_LOCK;
		result.state = _state.load();
		result.creating = _creatingSessions.load();
		result.ownedSessions = static_cast<int32>(_ownedSessions.size());
		result.activeSessions = static_cast<int32>(_sessions.size());
		result.releasedSessions = _releasedSessions;
		for (const auto& entry : _ownedSessions)
		{
			sessions.push_back(entry.second);
		}
	}
	// 진단 스냅샷이다. 서비스 잠금 아래 세션 잠금을 획득하지 않는다.
	for (SessionRef session : sessions)
	{
		const SessionLifetime lifetime = session->GetLifetime();
		result.pendingIo += lifetime.pendingIo;
		result.submitting += lifetime.submitting;
		result.callbacks += lifetime.callbacks;
	}
	result.dispatching = _iocpCore != nullptr ? _iocpCore->GetDispatchCount() : 0;
	return result;
}

ServerService::ServerService(NetAddress targetAddress, SessionFactory factory, int32 maxSessionCount)
	: Service(ServiceType::Server, targetAddress, factory, maxSessionCount)
{
}

StatusCode ServerService::Start()
{
	const StatusCode result = Service::Start();
	if (result != StatusCode::SC_SUCCESS)
	{
		return result;
	}
	
	_listener = MakeShared<Listener>();

	const StatusCode listenerResult = _listener->Start(static_pointer_cast<ServerService>(shared_from_this()));
	if (listenerResult != StatusCode::SC_SUCCESS)
	{
		_state.store(ServiceState::Faulted);
		(void)Stop();
		_listener.reset();		// 리스너를 시작하지 못했으므로 처리 못한 I/O가 없으니 즉시 해제한다.

		return listenerResult;
	}

	_state.store(ServiceState::Running);
	return StatusCode::SC_SUCCESS;
}

StatusCode ServerService::Stop()
{
	if (_listener == nullptr)
	{
		return StatusCode::SC_SUCCESS;
	}

	// 서비스가 종료되면 리스너가 수락 중인 세션을 모두 종료하고, 리스너 소켓을 닫는다.
	const StatusCode result = _listener->Close();
	if (result != StatusCode::SC_SUCCESS)
	{
		const int nativeError = ::WSAGetLastError();
		LOG_ERROR("리스너 종료 실패: %s (Winsock 오류: %d)", GetStatusMessage(result), nativeError);
	}

	return result;
}

ClientService::ClientService(NetAddress targetAddress, SessionFactory factory, int32 maxSessionCount)
	: Service(ServiceType::Client, targetAddress, factory, maxSessionCount)
{
}

StatusCode ClientService::Start()
{
	const StatusCode result = Service::Start();
	if (result != StatusCode::SC_SUCCESS)
	{
		return result;
	}

	const int32 maxSessionCount = GetMaxSessionCount();
	// TODO: 시작 중 실패하면 앞서 요청한 연결의 취소·완료 회수 정책을 정한다.
	for (int32 i = 0; i < maxSessionCount; i++)
	{
		SessionRef session;
		const StatusCode createResult = CreateSession(session);
		if (createResult != StatusCode::SC_SUCCESS)
		{
			_state.store(ServiceState::Faulted);
			return createResult;
		}

		const StatusCode connectResult = session->Connect();
		if (connectResult != StatusCode::SC_SUCCESS)
		{
			_state.store(ServiceState::Faulted);
			return connectResult;
		}
	}

	_state.store(ServiceState::Running);
	return StatusCode::SC_SUCCESS;
}
