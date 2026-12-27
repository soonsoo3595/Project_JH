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
	CORE_ASSERT(_lifetime.pendingIo == 0 && _lifetime.submitting == 0);
	CORE_ASSERT(_lifetime.dispatching == 0 && _lifetime.callbacks == 0);
	const StatusCode result = SocketUtils::CloseSocket(_socket);
	if (result != StatusCode::SC_SUCCESS)
	{
		LOG_ERROR("세션 소멸 중 소켓 해제 실패: %s", GetStatusMessage(result));
	}
}

StatusCode Session::Init()
{
	WRITE_LOCK;
	if (_state.load() != SessionState::Created)
	{
		return StatusCode::SC_NET_INVALID_ARGUMENT;
	}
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

	_state.store(SessionState::Prepared);
	return StatusCode::SC_SUCCESS;
}

SessionLifetime Session::GetLifetime()
{
	READ_LOCK;
	SessionLifetime result = _lifetime;
	result.state = _state.load();
	return result;
}

void Session::BeginSubmission(IocpEvent& event)
{
	CORE_ASSERT(event.IsSubmitted() == false);
	event.Init();
	event.SetOwner(shared_from_this());
	event.SetSubmitted(true);
	++_lifetime.pendingIo;
	++_lifetime.submitting;
}

void Session::EndSubmission(IocpEvent& event, bool submitted)
{
	CORE_ASSERT(_lifetime.submitting > 0);
	--_lifetime.submitting;
	if (submitted == false)
	{
		CORE_ASSERT(event.IsSubmitted() && _lifetime.pendingIo > 0);
		event.SetSubmitted(false);
		event.SetOwner(nullptr);
		--_lifetime.pendingIo;
	}
}

void Session::BeginDispatch(IocpEvent* event)
{
	WRITE_LOCK;
	CORE_ASSERT(event != nullptr && event->IsSubmitted());
	CORE_ASSERT(_lifetime.pendingIo > 0);
	++_lifetime.dispatching;
}

void Session::EndDispatch(IocpEvent* event)
{
	bool recv = false;
	bool send = false;
	{
		WRITE_LOCK;
		CORE_ASSERT(event->IsSubmitted() && _lifetime.pendingIo > 0 && _lifetime.dispatching > 0);
		event->SetSubmitted(false);
		--_lifetime.pendingIo;
		--_lifetime.dispatching;
		recv = _restartRecv && (event == &_recvEvent || event == &_connectEvent);
		if (recv)
		{
			_restartRecv = false;
		}
		send = event == &_sendEvent;
	}
	// 파생 클래스의 Dispatch까지 반환한 뒤 같은 이벤트를 재사용한다.
	if (recv)
	{
		(void)RegisterRecv();
	}
	if (send)
	{
		(void)RegisterSend();
	}
	TryFinalizeClose();
}

bool Session::BeginCallback()
	{
	WRITE_LOCK;
	if (IsConnected() == false)
			{
		return false;
			}
	++_lifetime.callbacks;
	return true;
}

void Session::EndCallback()
			{
				{
		WRITE_LOCK;
		CORE_ASSERT(_lifetime.callbacks > 0);
		--_lifetime.callbacks;
				}
	TryFinalizeClose();
			}

void Session::BeginAcceptIo()
			{
	WRITE_LOCK;
	CORE_ASSERT(_state.load() == SessionState::Prepared);
	_state.store(SessionState::AcceptPending);
	++_lifetime.pendingIo;
}

void Session::EndAcceptIo()
				{
	{
		WRITE_LOCK;
		CORE_ASSERT(_lifetime.pendingIo > 0);
		--_lifetime.pendingIo;
				}
	TryFinalizeClose();
}

StatusCode Session::CloseSocketLocked()
				{
	if (_socket == INVALID_SOCKET)
	{
		return StatusCode::SC_SUCCESS;
	}
	++_lifetime.closeAttempts;
	StatusCode result = CloseTransport();
	if (result != StatusCode::SC_SUCCESS)
	{
		const int32 error = ::WSAGetLastError();
		if (_lifetime.firstCloseError == 0)
		{
			_lifetime.firstCloseError = error;
		}
		_lifetime.lastCloseError = error;
		// 마지막 완료나 준비 실패에도 후속 호출 없이 같은 종료 권한으로 한 번만 재시도한다.
		if (_closeRetryUsed == false)
		{
			_closeRetryUsed = true;
			++_lifetime.closeAttempts;
			result = CloseTransport();
			if (result != StatusCode::SC_SUCCESS)
			{
				_lifetime.lastCloseError = ::WSAGetLastError();
			}
		}
	}
	if (result == StatusCode::SC_SUCCESS)
	{
		++_lifetime.closeSuccesses;
	}
	return result;
}

StatusCode Session::CloseTransport()
{
	return SocketUtils::CloseSocket(_socket);
}

StatusCode Session::BeginClose(bool disconnect)
{
	SessionRef keepAlive = std::static_pointer_cast<Session>(shared_from_this());
	StatusCode result = StatusCode::SC_SUCCESS;
	{
					WRITE_LOCK;
		if (_state.load() == SessionState::Closed)
		{
			return result;
		}
		if (_state.load() != SessionState::Closing)
		{
			const bool wasConnected = IsConnected();
			_state.store(SessionState::Closing);
			++_lifetime.closeTransitions;
			Queue<SendBufferRef> empty;
			_sendQueue.swap(empty);
			if (disconnect && wasConnected)
			{
				result = RegisterDisconnect();
				if (result == StatusCode::SC_SUCCESS)
				{
					return result;
				}
				// 즉시 실패해도 Closing의 종료 소유권을 풀지 않는다.
			}
		}
		else if (disconnect && _disconnectEvent.IsSubmitted())
		{
			return StatusCode::SC_NET_DISCONNECT_IN_PROGRESS;
		}
		result = CloseSocketLocked();
	}
	TryFinalizeClose();
	return result;
}

StatusCode Session::RequestClose()
{
	return BeginClose(false);
}
StatusCode Session::CloseSocket()
{
	return RequestClose();
}

void Session::TryFinalizeClose()
{
	SessionRef keepAlive = std::static_pointer_cast<Session>(shared_from_this());
	bool notify = false;
	{
		WRITE_LOCK;
		if (_state.load() != SessionState::Closing || _finalizing || _socket != INVALID_SOCKET ||
			_lifetime.pendingIo != 0 || _lifetime.submitting != 0 || _lifetime.dispatching != 0 ||
			_lifetime.callbacks != 0)
		{
			return;
		}
		_finalizing = true;
		notify = _connectedCallbackStarted;
					_sendEvent.sendBuffers.clear();
					_sendEvent.sendOffset = 0;
					_isSending.store(false);
		if (notify)
		{
			++_lifetime.callbacks;
				}
	}
	if (notify)
	{
		OnDisconnected();
	}
	{
		WRITE_LOCK;
		if (notify)
		{
			--_lifetime.callbacks;
		}
		_state.store(SessionState::Closed);
		++_lifetime.finalizations;
	}
	std::shared_ptr<Service> service = GetService();
	if (service != nullptr)
	{
		if (notify)
		{
			(void)service->RemoveSession(keepAlive);
		}
		service->ReleaseSession(keepAlive);
	}
}

void Session::Dispatch(IocpEvent* iocpEvent, DWORD numOfBytes, DWORD error)
{
	CORE_ASSERT(iocpEvent != nullptr);
	const IocpEventType type = iocpEvent->GetEventType();
	if (type == IocpEventType::Disconnect)
	{
		(void)RequestClose();
				return;
			}
	if (error != ERROR_SUCCESS)
	{
		if (type == IocpEventType::Connect)
		{
			(void)RequestClose();
		}
		else
		{
			HandleError();
		}
		return;
	}
	if (_state.load() == SessionState::Closing || _state.load() == SessionState::Closed)
	{
		return;
	}
	StatusCode result = StatusCode::SC_SUCCESS;
	switch (type)
	{
	case IocpEventType::Connect:
		result = ProcessConnect();
			break;
	case IocpEventType::Recv:
		result = ProcessRecv(static_cast<int32>(numOfBytes));
		break;
	case IocpEventType::Send:
		result = ProcessSend(static_cast<int32>(numOfBytes));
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
	return BeginClose(true);
}

StatusCode Session::RegisterConnect()
{
	StatusCode result = StatusCode::SC_SUCCESS;
	{
		WRITE_LOCK;
		std::shared_ptr<Service> service = GetService();
		if (service == nullptr)
		{
			return StatusCode::SC_SERVICE_NOT_FOUND;
		}
		if (service->GetType() != ServiceType::Client)
		{
		return StatusCode::SC_SERVICE_INVALID_TYPE;
	}
	if (IsConnected())
	{
		return StatusCode::SC_NET_ALREADY_CONNECTED;
	}
		if (_state.load() == SessionState::ConnectPending)
	{
		return StatusCode::SC_NET_CONNECT_IN_PROGRESS;
	}
		if (_state.load() != SessionState::Prepared)
	{
		return StatusCode::SC_NET_NOT_CONNECTED;
	}
		_state.store(SessionState::ConnectPending);
		BeginSubmission(_connectEvent);
		DWORD bytes = 0;
		SOCKADDR_IN address = service->GetAddress().GetSockAddr();
		const BOOL started = SocketUtils::ConnectEx(_socket, reinterpret_cast<SOCKADDR*>(&address), sizeof(address),
													nullptr, 0, &bytes, &_connectEvent);
		const bool submitted = started != FALSE || ::WSAGetLastError() == WSA_IO_PENDING;
		EndSubmission(_connectEvent, submitted);
		if (submitted == false)
	{
			result = StatusCode::SC_NET_CONNECT_FAILED;
	}
	}
	if (result != StatusCode::SC_SUCCESS)
		{
		(void)RequestClose();
		}
	return result;
	}

StatusCode Session::RegisterDisconnect()
{
	CORE_ASSERT(_state.load() == SessionState::Closing);
	++_lifetime.disconnectRequests;
	BeginSubmission(_disconnectEvent);
	const BOOL started = SocketUtils::DisconnectEx(_socket, &_disconnectEvent, TF_REUSE_SOCKET, 0);
	const bool submitted = started != FALSE || ::WSAGetLastError() == WSA_IO_PENDING;
	EndSubmission(_disconnectEvent, submitted);
	return submitted ? StatusCode::SC_SUCCESS : StatusCode::SC_NET_DISCONNECT_FAILED;
}

StatusCode Session::RegisterRecv()
{
	StatusCode result = StatusCode::SC_SUCCESS;
	{
		WRITE_LOCK;
		if (IsConnected() == false)
		{
			return StatusCode::SC_NET_NOT_CONNECTED;
		}
		if (_recvBuffer.GetFreeSize() == 0)
		{
			result = StatusCode::SC_BUFFER_INSUFFICIENT_SPACE;
		}
		else
		{
			BeginSubmission(_recvEvent);
			WSABUF buffer{};
			buffer.buf = reinterpret_cast<char*>(_recvBuffer.GetWritePos());
			buffer.len = static_cast<ULONG>(_recvBuffer.GetFreeSize());
			DWORD flags = 0;
			if (::WSARecv(_socket, &buffer, 1, nullptr, &flags, &_recvEvent, nullptr) == SOCKET_ERROR &&
				::WSAGetLastError() != WSA_IO_PENDING)
			{
				EndSubmission(_recvEvent, false);
				result = StatusCode::SC_NET_RECV_FAILED;
			}
			else
			{
				EndSubmission(_recvEvent, true);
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
		if (IsConnected() == false)
		{
			CORE_ASSERT(_sendEvent.IsSubmitted() == false);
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

		BeginSubmission(_sendEvent);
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
		if (::WSASend(_socket, wsaBuffers.data(), static_cast<DWORD>(wsaBuffers.size()), nullptr, 0, &_sendEvent,
					  nullptr) == SOCKET_ERROR &&
			::WSAGetLastError() != WSA_IO_PENDING)
		{
			EndSubmission(_sendEvent, false);
			_sendEvent.sendBuffers.clear();
			_sendEvent.sendOffset = 0;
			result = StatusCode::SC_NET_SEND_FAILED;
		}
		else
		{
			EndSubmission(_sendEvent, true);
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
	std::shared_ptr<Service> service = GetService();
	if (service == nullptr)
	{
		(void)RequestClose();
		return StatusCode::SC_SERVICE_NOT_FOUND;
	}
	{
		WRITE_LOCK;
		if (_state.load() == SessionState::Closing || _state.load() == SessionState::Closed)
		{
			return StatusCode::SC_SUCCESS;
	}
		if (_state.load() != SessionState::AcceptPending && _state.load() != SessionState::ConnectPending)
		{
			return StatusCode::SC_NET_NOT_CONNECTED;
		}
		_state.store(SessionState::Activating);
		++_lifetime.callbacks; // 등록과 OnConnected 전체를 최종화로부터 보호한다.
}
	// F3 공개 순서 변경은 별도다. 기존 순서를 유지하며 종료 경합만 회수한다.
	const StatusCode result = service->AddSession(std::static_pointer_cast<Session>(shared_from_this()));
	bool connected = false;
	{
		WRITE_LOCK;
		if (result == StatusCode::SC_SUCCESS && _state.load() == SessionState::Activating)
		{
			_state.store(SessionState::Active);
			_connectedCallbackStarted = true;
			connected = true;
	}
	}
	if (connected)
	{
		OnConnected();
	}
	else if (result == StatusCode::SC_SUCCESS)
	{
		(void)service->RemoveSession(std::static_pointer_cast<Session>(shared_from_this()));
	}
	if (result != StatusCode::SC_SUCCESS)
	{
		(void)RequestClose();
	}
	EndCallback();
	if (connected)
	{
		bool deferred = false;
		{
			WRITE_LOCK;
			deferred = _connectEvent.IsSubmitted();
			if (deferred)
			{
				_restartRecv = true;
			}
		}
		if (deferred == false)
		{
			return RegisterRecv();
		}
	}
	return result;
}

StatusCode Session::ProcessRecv(int32 numOfBytes)
{
	if (IsConnected() == false)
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
		if (BeginCallback() == false)
		{
			return StatusCode::SC_SUCCESS;
		}
		const int32 processLength = OnRecv(_recvBuffer.GetReadPos(), dataSize);
		EndCallback();
		result = _recvBuffer.OnRead(processLength);
	}
	if (result != StatusCode::SC_SUCCESS)
	{
		HandleError();
		return result;
	}
	_recvBuffer.OnInit();
	{
		WRITE_LOCK;
		_restartRecv = IsConnected();
}
	return StatusCode::SC_SUCCESS;
}

StatusCode Session::ProcessSend(int32 numOfBytes)
{
	uint64 remainingSize = 0;
	for (SendBufferRef buffer : _sendEvent.sendBuffers)
	{
		remainingSize += buffer->GetDataSize();
	}
	if (numOfBytes <= 0 || remainingSize < static_cast<uint64>(_sendEvent.sendOffset) ||
		static_cast<uint64>(numOfBytes) > remainingSize - _sendEvent.sendOffset)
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
	if (BeginCallback())
	{
	OnSend(numOfBytes);
		EndCallback();
}
	return StatusCode::SC_SUCCESS;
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
		if (IsConnected() == false)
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

void Session::OnSend(int32) {}

void Session::HandleError()
{
	const StatusCode result = BeginClose(true);
	if (result != StatusCode::SC_SUCCESS && result != StatusCode::SC_NET_DISCONNECT_IN_PROGRESS)
	{
		LOG_ERROR("세션 종료 요청 실패: %s", GetStatusMessage(result));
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
