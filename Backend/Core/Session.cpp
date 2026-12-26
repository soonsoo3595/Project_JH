#include "Core/Session.h"
#include "Core/CoreMacro.h"

#include "Core/SocketUtils.h"
#include "Core/Service.h"
#include "Core/Logger.h"
#include "Core/SendBuffer.h"
#include <limits>
#include <cstring>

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
		SetNetAddress(servicePtr->GetAddress());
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
	WRITE_LOCK;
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
		case IocpEventType::Send:
			if (error != ERROR_SUCCESS)
			{
				if (error != ERROR_OPERATION_ABORTED)
				{
					LOG_ERROR("세션 송수신 완료 실패: Windows 오류=%lu", error);
				}
				HandleError();
				if (iocpEvent->GetEventType() == IocpEventType::Send)
				{
					WRITE_LOCK;
					_sendEvent.sendBuffers.clear();
					_sendEvent.sendOffset = 0;
					_isSending.store(false);
				}
				return;
			}
			result = iocpEvent->GetEventType() == IocpEventType::Recv
				? ProcessRecv(static_cast<int32>(numOfBytes)) : ProcessSend(static_cast<int32>(numOfBytes));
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
	WRITE_LOCK;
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
	StatusCode result = StatusCode::SC_SUCCESS;
	{
		WRITE_LOCK;
		if (IsConnected() == false || _isDisconnecting.load())
		{
			return StatusCode::SC_NET_NOT_CONNECTED;
		}
		if (_recvBuffer.GetFreeSize() == 0)
		{
			result = StatusCode::SC_BUFFER_INSUFFICIENT_SPACE;
		}
		else
		{
			_recvEvent.Init();
			_recvEvent.SetOwner(shared_from_this());
			WSABUF buffer{};
			buffer.buf = reinterpret_cast<char*>(_recvBuffer.GetWritePos());
			buffer.len = static_cast<ULONG>(_recvBuffer.GetFreeSize());
			DWORD flags = 0;
			if (::WSARecv(_socket, &buffer, 1, nullptr, &flags, &_recvEvent, nullptr) == SOCKET_ERROR
				&& ::WSAGetLastError() != WSA_IO_PENDING)
			{
				_recvEvent.SetOwner(nullptr);
				result = StatusCode::SC_NET_RECV_FAILED;
			}
		}
	}
	if (result != StatusCode::SC_SUCCESS)
	{
		HandleError();
	}
	return result;
}

StatusCode Session::RegisterSend()
{
	StatusCode result = StatusCode::SC_SUCCESS;
	{
		WRITE_LOCK;
		if (IsConnected() == false || _isDisconnecting.load())
		{
			_sendEvent.sendBuffers.clear();
			_sendEvent.sendOffset = 0;
			_isSending.store(false);
			return StatusCode::SC_SUCCESS;
		}

		// 한 요청의 버퍼 수와 총 바이트 수를 제한한다.
		if (_sendEvent.sendBuffers.empty())
		{
			int32 writeSize = 0;
			while (_sendQueue.empty() == false && _sendEvent.sendBuffers.size() < 64)
			{
				SendBufferRef buffer = _sendQueue.front();
				if (buffer->GetDataSize() > (std::numeric_limits<int32>::max)() - writeSize)
				{
					break;
				}
				writeSize += buffer->GetDataSize();
				_sendEvent.sendBuffers.push_back(buffer);
				_sendQueue.pop();
			}
		}
		if (_sendEvent.sendBuffers.empty())
		{
			_isSending.store(false);
			return StatusCode::SC_SUCCESS;
		}

		_sendEvent.Init();
		Vector<WSABUF> wsaBuffers;
		wsaBuffers.reserve(_sendEvent.sendBuffers.size());
		for (std::size_t index = 0; index < _sendEvent.sendBuffers.size(); ++index)
		{
			SendBufferRef buffer = _sendEvent.sendBuffers[index];
			const int32 offset = index == 0 ? _sendEvent.sendOffset : 0;
			WSABUF nativeBuffer{};
			// WSASend는 const 포인터를 받지 않지만 완료된 SendBuffer 데이터는 수정하지 않는다.
			nativeBuffer.buf = reinterpret_cast<char*>(const_cast<BYTE*>(buffer->GetData())) + offset;
			nativeBuffer.len = static_cast<ULONG>(buffer->GetDataSize() - offset);
			wsaBuffers.push_back(nativeBuffer);
		}
		_sendEvent.SetOwner(shared_from_this());
		if (::WSASend(_socket, wsaBuffers.data(), static_cast<DWORD>(wsaBuffers.size()),
			nullptr, 0, &_sendEvent, nullptr) == SOCKET_ERROR && ::WSAGetLastError() != WSA_IO_PENDING)
		{
			_sendEvent.SetOwner(nullptr);
			_sendEvent.sendBuffers.clear();
			_sendEvent.sendOffset = 0;
			result = StatusCode::SC_NET_SEND_FAILED;
		}
		// 성공·Pending이면 다른 워커가 이미 완료를 처리할 수 있으므로 이벤트를 다시 읽지 않는다.
	}
	if (result != StatusCode::SC_SUCCESS)
	{
		HandleError();
		WRITE_LOCK;
		_isSending.store(false);
	}
	return result;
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

	OnConnected();
	return IsConnected() && _isDisconnecting.load() == false ? RegisterRecv() : StatusCode::SC_SUCCESS;
}

StatusCode Session::ProcessDisconnect()
{
	_isConnected.store(false);
	_isDisconnecting.store(false);
	{
		WRITE_LOCK;
		Queue<SendBufferRef> empty;
		_sendQueue.swap(empty);
	}

	std::shared_ptr<Service> servicePtr = GetService();
	if (servicePtr == nullptr)
	{
		return StatusCode::SC_SERVICE_NOT_FOUND;
	}

	OnDisconnected();

	const StatusCode result = servicePtr->RemoveSession(static_pointer_cast<Session>(shared_from_this()));
	if (result != StatusCode::SC_SUCCESS)
	{
		(void)CloseSocket();
	}

	return result;
}

StatusCode Session::ProcessRecv(int32 numOfBytes)
{
	if (IsConnected() == false || _isDisconnecting.load())
	{
		return StatusCode::SC_SUCCESS;
	}
	if (numOfBytes == 0)
	{
		HandleError();
		return StatusCode::SC_SUCCESS;
	}
	StatusCode result = _recvBuffer.OnWrite(numOfBytes);
	if (result == StatusCode::SC_SUCCESS)
	{
		const int32 dataSize = _recvBuffer.GetDataSize();
		const int32 processLength = OnRecv(_recvBuffer.GetReadPos(), dataSize);
		result = _recvBuffer.OnRead(processLength);
	}
	if (result != StatusCode::SC_SUCCESS)
	{
		HandleError();
		return result;
	}
	_recvBuffer.OnInit();
	return IsConnected() && _isDisconnecting.load() == false ? RegisterRecv() : StatusCode::SC_SUCCESS;
}

StatusCode Session::ProcessSend(int32 numOfBytes)
{
	uint64 remainingSize = 0;
	for (SendBufferRef buffer : _sendEvent.sendBuffers)
	{
		remainingSize += buffer->GetDataSize();
	}
	if (numOfBytes <= 0 || remainingSize < static_cast<uint64>(_sendEvent.sendOffset)
		|| static_cast<uint64>(numOfBytes) > remainingSize - _sendEvent.sendOffset)
	{
		HandleError();
		WRITE_LOCK;
		_sendEvent.sendBuffers.clear();
		_sendEvent.sendOffset = 0;
		_isSending.store(false);
		return StatusCode::SC_BUFFER_INVALID_SIZE;
	}

	// 완료된 바이트만 소비하고 남은 버퍼와 첫 버퍼의 위치를 다음 송신에 사용한다.
	int32 processedBytes = numOfBytes;
	std::size_t completedCount = 0;
	while (processedBytes > 0)
	{
		const int32 remaining = _sendEvent.sendBuffers[completedCount]->GetDataSize() - _sendEvent.sendOffset;
		if (processedBytes < remaining)
		{
			_sendEvent.sendOffset += processedBytes;
			break;
		}
		processedBytes -= remaining;
		++completedCount;
		_sendEvent.sendOffset = 0;
	}
	_sendEvent.sendBuffers.erase(_sendEvent.sendBuffers.begin(), _sendEvent.sendBuffers.begin() + completedCount);
	OnSend(numOfBytes);
	return RegisterSend();
}

StatusCode Session::Send(SendBufferRef sendBuffer)
{
	if (sendBuffer == nullptr || sendBuffer->IsClosed() == false || sendBuffer->GetDataSize() <= 0)
	{
		return StatusCode::SC_NET_INVALID_ARGUMENT;
	}
	bool registerSend = false;
	{
		WRITE_LOCK;
		if (IsConnected() == false || _isDisconnecting.load())
		{
			return StatusCode::SC_NET_NOT_CONNECTED;
		}
		_sendQueue.push(sendBuffer);
		registerSend = _isSending.exchange(true) == false;
	}
	return registerSend ? RegisterSend() : StatusCode::SC_SUCCESS;
}

int32 Session::OnRecv(BYTE*, int32 length)
{
	return length;
}

void Session::OnSend(int32)
{
}

void Session::HandleError()
{
	SessionRef keepAlive = static_pointer_cast<Session>(shared_from_this());
	{
		WRITE_LOCK;
		Queue<SendBufferRef> empty;
		_sendQueue.swap(empty);
	}
	const StatusCode result = Disconnect();
	if (result == StatusCode::SC_SUCCESS || result == StatusCode::SC_NET_NOT_CONNECTED
		|| result == StatusCode::SC_NET_DISCONNECT_IN_PROGRESS)
	{
		return;
	}

	// DisconnectEx 즉시 실패는 완료 통지가 없으므로 소켓을 닫고 서비스 등록도 제거한다.
	const StatusCode closeResult = CloseSocket();
	const StatusCode removeResult = ProcessDisconnect();
	if (closeResult != StatusCode::SC_SUCCESS || removeResult != StatusCode::SC_SUCCESS)
	{
		LOG_ERROR("송수신 실패 후 정리 실패: 소켓=%s, 세션=%s", GetStatusMessage(closeResult), GetStatusMessage(removeResult));
	}
}

int32 PacketSession::OnRecv(BYTE* buffer, int32 length)
{
	int32 processLength = 0;
	const int32 headerSize = static_cast<int32>(sizeof(PacketHeader));
	while (length - processLength >= headerSize)
	{
		PacketHeader header;
		// 정렬되지 않은 위치에서도 호스트 바이트 순서에 의존하지 않고 읽는다.
		const BYTE* data = buffer + processLength;
		header.size = static_cast<uint16>(data[0] | (static_cast<uint16>(data[1]) << 8));
		header.id = static_cast<uint16>(data[2] | (static_cast<uint16>(data[3]) << 8));
		if (header.size < headerSize || header.size > MAX_PACKET_SIZE)
		{
			// 잘못된 수신 길이로 전달해 기존 ProcessRecv 오류 처리에서 연결을 종료한다.
			return -1;
		}
		if (length - processLength < header.size)
		{
			break;
		}

		if (ProcessRecvPacket(buffer + processLength, header.size) == false)
		{
			return -1;
		}
		processLength += header.size;
	}
	return processLength;
}
