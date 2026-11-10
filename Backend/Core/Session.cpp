#include "Core/Session.h"

#include "Core/SocketUtils.h"
#include "Core/Service.h"
#include "Core/Logger.h"

Session::Session() : _recvBuffer(BUFFER_SIZE)
{
	// 프로세스 안에서 생성마다 한 번 발급하며 삭제된 ID는 재사용하지 않는다.
	static Atomic<uint64> nextSessionId{1};
	_sessionId = nextSessionId.fetch_add(1);

	const StatusCode result = SocketUtils::CreateTcpSocket(_socket);
	if (result != StatusCode::SC_SUCCESS)
	{
		const int nativeError = ::WSAGetLastError();
		LOG_ERROR("세션 소켓 생성 실패: %s (Winsock 오류: %d)", GetStatusMessage(result), nativeError);
	}
}

Session::~Session()
{
	const StatusCode result = SocketUtils::CloseSocket(_socket);
	if (result != StatusCode::SC_SUCCESS)
	{
		const int nativeError = ::WSAGetLastError();
		LOG_ERROR("세션 소켓 해제 실패: %s (Winsock 오류: %d)", GetStatusMessage(result), nativeError);
	}
}

void Session::Dispatch(IocpEvent* iocpEvent, DWORD numOfBytes, DWORD error)
{
	assert(iocpEvent != nullptr);

	if (error != ERROR_SUCCESS)
	{
		LOG_ERROR("세션 I/O 완료 실패: 이벤트=%d, Windows 오류=%lu", static_cast<int>(iocpEvent->GetEventType()), error);
		return;
	}

	StatusCode result = StatusCode::SC_SUCCESS;
	switch(iocpEvent->GetEventType())
	{
		case IocpEventType::Connect:
			result = ProcessConnect();
			break;
		case IocpEventType::Disconnect:
			result = ProcessDisconnect();
			break;
		case IocpEventType::Recv:
			result = ProcessRecv(numOfBytes);
			break;
		case IocpEventType::Send:
			result = ProcessSend(numOfBytes);
			break;
		default:
			break;
	}

	if (result != StatusCode::SC_SUCCESS)
	{
		LOG_ERROR("세션 이벤트 처리 실패: %s", GetStatusMessage(result));
	}
}

StatusCode Session::RegisterConnect()
{
	assert(GetService()->GetType() == ServiceType::Client);

	if (IsConnected())
	{
		return StatusCode::SC_NET_ALREADY_CONNECTED;
	}

	{
		StatusCode result = SocketUtils::SetReuseAddress(_socket, true);
		if (result != StatusCode::SC_SUCCESS)
		{
			return result;
		}
	}

	// 소켓 연결 시점에 OS가 임의로 포트를 할당하도록 0번 포트로 바인딩한다.
	{
		StatusCode result = SocketUtils::BindAnyAddress(_socket, 0);
		if (result != StatusCode::SC_SUCCESS)
		{
			return result;
		}
	}

	_connectEvent.Init();
	_connectEvent.SetOwner(shared_from_this());

	DWORD numOfBytes = 0;
	SOCKADDR_IN sockAddr = GetService()->GetAddress().GetSockAddr();
	if (false == SocketUtils::ConnectEx(_socket, reinterpret_cast<SOCKADDR*>(&sockAddr), sizeof(sockAddr), nullptr, 0, &numOfBytes, &_connectEvent))
	{
		int32 errorCode = ::WSAGetLastError();
		if (errorCode != WSA_IO_PENDING)
		{
			_connectEvent.SetOwner(nullptr); // RELEASE_REF
			return StatusCode::SC_NET_CONNECT_FAILED;
		}
	}
		
	return StatusCode::SC_SUCCESS;
}

StatusCode Session::RegisterDisconnect()
{
	return StatusCode::SC_SUCCESS;
}

StatusCode Session::RegisterRecv()
{
	return StatusCode::SC_SUCCESS;
}

StatusCode Session::RegisterSend()
{
	return StatusCode::SC_SUCCESS;
}

StatusCode Session::ProcessConnect()
{
	std::shared_ptr<Service> servicePtr = GetService();
	if (servicePtr == nullptr)
	{
		return StatusCode::SC_SERVICE_NOT_FOUND;
	}

	StatusCode result = GetService()->AddSession(static_pointer_cast<Session>(shared_from_this()));
	if (result != StatusCode::SC_SUCCESS)
	{
		return result;
	}

	_isConnected.store(true);
	result = RegisterRecv();
	if (result != StatusCode::SC_SUCCESS)
	{
		return result;
	}

	return StatusCode::SC_SUCCESS;
}

StatusCode Session::ProcessDisconnect()
{
	return StatusCode::SC_SUCCESS;
}

StatusCode Session::ProcessRecv(int32 numOfBytes)
{
	return StatusCode::SC_SUCCESS;
}

StatusCode Session::ProcessSend(int32 numOfBytes)
{
	return StatusCode::SC_SUCCESS;
}
