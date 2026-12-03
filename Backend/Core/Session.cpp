#include "Core/Session.h"
#include "Core/CoreMacro.h"

#include "Core/SocketUtils.h"
#include "Core/Service.h"
#include "Core/Logger.h"

Session::Session() : _recvBuffer(BUFFER_SIZE)
{
	// 프로세스 안에서 생성마다 한 번 발급하며 삭제된 ID는 재사용하지 않는다.
	static Atomic<uint64> nextSessionId{1};
	_sessionId = nextSessionId.fetch_add(1);
}

Session::~Session()
{
	const StatusCode result = CloseSocket();
	if (result != StatusCode::SC_SUCCESS)
	{
		const int nativeError = ::WSAGetLastError();
		LOG_ERROR("세션 소켓 해제 실패: %s (Winsock 오류: %d)", GetStatusMessage(result), nativeError);
	}
}

StatusCode Session::Init()
{
	std::shared_ptr<Service> servicePtr = GetService();
	if (servicePtr == nullptr)
	{
		return StatusCode::SC_SERVICE_NOT_FOUND;
	}

	StatusCode result = SocketUtils::CreateTcpSocket(_socket);
	if (result != StatusCode::SC_SUCCESS)
	{
		return result;
	}

	if (servicePtr->GetType() == ServiceType::Client)
	{
		result = SocketUtils::SetReuseAddress(_socket, true);
		if (result != StatusCode::SC_SUCCESS)
		{
			return result;
		}
		result = SocketUtils::BindAnyAddress(_socket, 0);
		if (result != StatusCode::SC_SUCCESS)
		{
			return result;
		}
	}

	return StatusCode::SC_SUCCESS;
}

StatusCode Session::CloseSocket()
{
	return SocketUtils::CloseSocket(_socket);
}

void Session::Dispatch(IocpEvent* iocpEvent, DWORD numOfBytes, DWORD error)
{
	CORE_ASSERT(iocpEvent != nullptr);

	StatusCode result = StatusCode::SC_SUCCESS;
	switch(iocpEvent->GetEventType())
	{
		case IocpEventType::Connect:
			if (error != ERROR_SUCCESS)
			{
				LOG_ERROR("세션 연결 실패: Windows 오류=%lu", error);
				_isConnecting.store(false);
				return;
			}
			result = ProcessConnect();
			break;

		case IocpEventType::Disconnect:
			if (error != ERROR_SUCCESS)
			{
				LOG_ERROR("세션 연결 해제 실패: Windows 오류=%lu", error);
				const StatusCode closeResult = CloseSocket();
				if (closeResult != StatusCode::SC_SUCCESS)
				{
					const int nativeError = ::WSAGetLastError();
					LOG_ERROR("연결 종료 실패 후 소켓 해제 실패: %s (Winsock 오류: %d)", GetStatusMessage(closeResult), nativeError);
				}
			}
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

StatusCode Session::Connect()
{
	return RegisterConnect();
}

StatusCode Session::Disconnect()
{
	return RegisterDisconnect();
}

StatusCode Session::RegisterConnect()
{
	if (GetService()->GetType() != ServiceType::Client)
	{
		return StatusCode::SC_SERVICE_INVALID_TYPE;
	}

	if (IsConnected())
	{
		return StatusCode::SC_NET_ALREADY_CONNECTED;
	}

	if(_isConnecting.exchange(true) == true)
	{
		return StatusCode::SC_NET_CONNECT_IN_PROGRESS;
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
			_isConnecting.store(false);
			return StatusCode::SC_NET_CONNECT_FAILED;
		}
	}
		
	return StatusCode::SC_SUCCESS;
}

StatusCode Session::RegisterDisconnect()
{
	if (IsConnected() == false)
	{
		return StatusCode::SC_NET_NOT_CONNECTED;
	}

	if (_isDisconnecting.exchange(true) == true)
	{
		return StatusCode::SC_NET_DISCONNECT_IN_PROGRESS;
	}

	_disconnectEvent.Init();
	_disconnectEvent.SetOwner(shared_from_this());

	// 세션을 종료할 때, 소켓을 재사용할 수 있도록 TF_REUSE_SOCKET 플래그를 설정한다.
	// Disconnect는 서버로 전달되는 것이 아니라, 로컬 소켓을 종료하는 것이므로, 서버가 연결 해제 이벤트를 받지 못한다.
	if (false == SocketUtils::DisconnectEx(_socket, &_disconnectEvent, TF_REUSE_SOCKET, 0))
	{
		int32 errorCode = ::WSAGetLastError();
		if (errorCode != WSA_IO_PENDING)
		{
			_disconnectEvent.SetOwner(nullptr); // RELEASE_REF
			_isDisconnecting.store(false);
			return StatusCode::SC_NET_DISCONNECT_FAILED;
		}
	}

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

	const StatusCode result = servicePtr->AddSession(static_pointer_cast<Session>(shared_from_this()));
	if (result != StatusCode::SC_SUCCESS)
	{
		(void)CloseSocket();
		return result;
	}

	_isConnected.store(true);
	_isConnecting.store(false);

	return RegisterRecv();
}

StatusCode Session::ProcessDisconnect()
{
	_isConnected.store(false);
	_isDisconnecting.store(false);

	std::shared_ptr<Service> servicePtr = GetService();
	if (servicePtr == nullptr)
	{
		return StatusCode::SC_SERVICE_NOT_FOUND;
	}

	const StatusCode result = servicePtr->RemoveSession(static_pointer_cast<Session>(shared_from_this()));
	if (result != StatusCode::SC_SUCCESS)
	{
		(void)CloseSocket();
	}

	return result;
}

StatusCode Session::ProcessRecv(int32 numOfBytes)
{
	return StatusCode::SC_SUCCESS;
}

StatusCode Session::ProcessSend(int32 numOfBytes)
{
	return StatusCode::SC_SUCCESS;
}
