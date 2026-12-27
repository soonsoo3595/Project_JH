#include "Core/Listener.h"
#include "Core/CoreMacro.h"

#include "Core/SocketUtils.h"
#include "Core/Service.h"
#include "Core/IocpEvent.h"
#include "Core/Session.h"
#include "Core/Logger.h"
#include "Core/Memory.h"

static void CloseAcceptSession(AcceptEvent* event)
{
	if (event->session != nullptr)
	{
		(void)event->session->RequestClose();
	}
	event->session.reset();
}

Listener::~Listener()
{
	const StatusCode result = SocketUtils::CloseSocket(_socket);
	if (result != StatusCode::SC_SUCCESS)
	{
		const int nativeError = ::WSAGetLastError();
		LOG_ERROR("리스너 소켓 해제 실패: %s (Winsock 오류: %d)", GetStatusMessage(result), nativeError);
	}
	// 진행 중인 Accept는 Owner로 리스너를 유지하므로 완료 처리 후에 여기로 온다.
	for (AcceptEvent* acceptEvent : _acceptEvents)
	{
		CloseAcceptSession(acceptEvent);
		Xdelete(acceptEvent);
	}
}

StatusCode Listener::Start(shared_ptr<ServerService> service)
{
	CORE_ASSERT(service != nullptr);
	_service = service;

	shared_ptr<ServerService> servicePtr = _service.lock();
	StatusCode result = StatusCode::SC_SUCCESS;

	result = SocketUtils::CreateTcpSocket(_socket);
	if (result != StatusCode::SC_SUCCESS)
	{
		return result;
	}

	result = servicePtr->Register(shared_from_this());
	if (result != StatusCode::SC_SUCCESS)
	{
		return result;
	}

	result = SocketUtils::SetReuseAddress(_socket, true);
	if (result != StatusCode::SC_SUCCESS)
	{
		return result;
	}

	result = SocketUtils::SetTcpNoDelay(_socket, true);
	if (result != StatusCode::SC_SUCCESS)
	{
		return result;
	}
	
	result = SocketUtils::Bind(_socket, servicePtr->GetAddress());
	if (result != StatusCode::SC_SUCCESS)
	{
		return result;
	}

	result = SocketUtils::Listen(_socket);
	if (result != StatusCode::SC_SUCCESS)
	{
		return result;
	}

	const int32 maxSessionCount = servicePtr->GetMaxSessionCount();
	_acceptEvents.reserve(maxSessionCount);

	for (int i = 0; i < maxSessionCount; ++i)
	{
		AcceptEvent* acceptEvent = Xnew<AcceptEvent>();
		_acceptEvents.push_back(acceptEvent);
		RegisterAccept(acceptEvent);
	}

	return StatusCode::SC_SUCCESS;
}

StatusCode Listener::Close()
{
	_isClosing.store(true);
	return SocketUtils::CloseSocket(_socket);
}

void Listener::Dispatch(IocpEvent* iocpEvent, DWORD numOfBytes, DWORD error)
{
	CORE_ASSERT(iocpEvent != nullptr && iocpEvent->GetEventType() == IocpEventType::Accept);
	AcceptEvent* acceptEvent = static_cast<AcceptEvent*>(iocpEvent);
	// 후보가 이벤트에서 옮겨지거나 다음 슬롯 요청이 시작돼도 원래 완료의 참조를 보존한다.
	SessionRef completedSession = acceptEvent->session;
	const bool tracked = acceptEvent->tracksSession;
	acceptEvent->tracksSession = false;
	auto finish = [completedSession, tracked](Session*)
	{
		if (tracked)
		{
			completedSession->EndAcceptIo();
		}
	};
	std::unique_ptr<Session, decltype(finish)> completion(completedSession.get(), finish);

	// 종료 중에는 성공 완료도 등록하지 않고 수락용 세션을 정리한다.
	if (_isClosing.load() == true)
	{
		CloseAcceptSession(acceptEvent);
		return;
	}

	if (error != ERROR_SUCCESS)
	{
		CloseAcceptSession(acceptEvent);
		LOG_WARNING("연결 수락 완료 실패 (Windows 오류: %lu)", error);
		if (error != ERROR_OPERATION_ABORTED)
		{
			RegisterAccept(acceptEvent);
		}
		return;
	}

	ProcessAccept(acceptEvent);
}

void Listener::RegisterAccept(AcceptEvent* acceptEvent)
{
	// TODO: 즉시 실패 시 재귀 재시도를 참조 정리 및 타이머·작업 큐 기반 지연 재시도로 교체.
	CORE_ASSERT(acceptEvent != nullptr);

	if (_isClosing.load() == true)
	{
		CloseAcceptSession(acceptEvent);
		return;
	}

	shared_ptr<ServerService> servicePtr = _service.lock();
	if (servicePtr == nullptr)
	{
		CloseAcceptSession(acceptEvent);
		Close();
		return;
	}

	StatusCode result;
	SessionRef session;

	result = servicePtr->CreateSession(session);
	if (result != StatusCode::SC_SUCCESS)
	{
		RegisterAccept(acceptEvent);
		return;
	}

	acceptEvent->Init();
	acceptEvent->SetOwner(shared_from_this());
	acceptEvent->session = session;
	session->BeginAcceptIo();
	acceptEvent->tracksSession = true;

	DWORD bytesReceived = 0;
	if (false == SocketUtils::AcceptEx(_socket, session->GetSocket(), session->GetRecvBuffer().GetWritePos(), 0,
									   sizeof(sockaddr_in) + 16, sizeof(sockaddr_in) + 16, OUT & bytesReceived,
									   static_cast<LPOVERLAPPED>(acceptEvent)))
	{
		const int error = ::WSAGetLastError();
		if (error != WSA_IO_PENDING)
		{
			acceptEvent->tracksSession = false;
			session->EndAcceptIo();
			CloseAcceptSession(acceptEvent);
			acceptEvent->SetOwner(nullptr);
			RegisterAccept(acceptEvent);
			return;
		}
	}
}

void Listener::ProcessAccept(AcceptEvent* acceptEvent)
{
	CORE_ASSERT(acceptEvent != nullptr);

	shared_ptr<ServerService> servicePtr = _service.lock();
	if (servicePtr == nullptr)
	{
		CloseAcceptSession(acceptEvent);
		return;
	}

	SessionRef session = acceptEvent->session;
	acceptEvent->session.reset();
	// 성공 등록 전 실패한 후보도 서비스 전체 소유 목록에서 회수한다.
	auto rollback = [session](Session*)
	{
		if (session != nullptr && session->IsConnected() == false)
		{
			(void)session->RequestClose();
		}
	};
	std::unique_ptr<Session, decltype(rollback)> candidate(session.get(), rollback);

	if (session == nullptr)
	{
		RegisterAccept(acceptEvent);
		return;
	}

	{
		const StatusCode result = SocketUtils::SetUpdateAcceptSocket(session->GetSocket(), _socket);
		if (result != StatusCode::SC_SUCCESS)
		{
			const int nativeError = ::WSAGetLastError();
			LOG_ERROR("Accept 컨텍스트 갱신 실패: %s (Winsock 오류: %d)", GetStatusMessage(result), nativeError);
			acceptEvent->session.reset();
			session.reset();	
			RegisterAccept(acceptEvent);
			return;
		}
	}

	// Accept 컨텍스트 갱신 후 상대 클라이언트의 실제 IP와 포트를 저장한다.
	sockaddr_in sockAddress{};
	int addressSize = sizeof(sockAddress);
	if (::getpeername(session->GetSocket(), OUT reinterpret_cast<sockaddr*>(&sockAddress), OUT & addressSize) ==
		SOCKET_ERROR)
	{
		LOG_ERROR("접속 세션 상대 주소 조회 실패 (Winsock 오류: %d)", ::WSAGetLastError());
		RegisterAccept(acceptEvent);
		return;
	}
	NetAddress address;
	const StatusCode addressResult = address.SetAddress(sockAddress);
	if (addressResult != StatusCode::SC_SUCCESS)
	{
		LOG_ERROR("접속 세션 상대 주소 설정 실패: %s", GetStatusMessage(addressResult));
		RegisterAccept(acceptEvent);
		return;
	}
	session->SetNetAddress(address);

	{
		StatusCode result = session->ProcessConnect();
		if (result != StatusCode::SC_SUCCESS)
		{
			LOG_ERROR("세션 연결 처리 실패: %s (상태 코드: %d)", GetStatusMessage(result), static_cast<int>(result));
			acceptEvent->session.reset();
			session.reset();	
			RegisterAccept(acceptEvent);
			return;
		}
	}

	RegisterAccept(acceptEvent);
}
