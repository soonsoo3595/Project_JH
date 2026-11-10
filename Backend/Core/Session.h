#pragma once

#include "Core/Types.h"
#include "Core/StatusCode.h"
#include "Core/IocpCore.h"
#include "Core/IocpEvent.h"
#include "Core/RecvBuffer.h"

class Service;
class IocpEvent;

class Session : public IocpObject
{
	enum
	{
		BUFFER_SIZE = 0x10000, // 64KB
	};

public:
	Session();
	virtual ~Session();

	std::shared_ptr<Service>	GetService() const noexcept { return _service.lock(); }
	void						SetService(std::shared_ptr<Service> service) noexcept { _service = service; }

	uint64						GetSessionId() const noexcept { return _sessionId; }
	SOCKET						GetSocket() const noexcept { return _socket; }
	bool						IsConnected() const noexcept { return _isConnected.load(); }

	RecvBuffer&					GetRecvBuffer() noexcept { return _recvBuffer; }

public:
	virtual HANDLE				GetHandle() override { return reinterpret_cast<HANDLE>(_socket); }
	virtual void				Dispatch(IocpEvent* iocpEvent, DWORD numOfBytes = 0, DWORD error = ERROR_SUCCESS) override;

private:
	StatusCode					RegisterConnect();
	StatusCode					RegisterDisconnect();
	StatusCode					RegisterRecv();
	StatusCode					RegisterSend();

	StatusCode					ProcessConnect();
	StatusCode					ProcessDisconnect();
	StatusCode					ProcessRecv(int32 numOfBytes);
	StatusCode					ProcessSend(int32 numOfBytes);

private:
	uint64						_sessionId = 0;
	std::weak_ptr<Service>		_service;
	SOCKET						_socket = INVALID_SOCKET;
	Atomic<bool> 				_isConnected = false;

private:
	Mutex						_mutex;

	// 수신
	RecvBuffer					_recvBuffer;

	// 송신
	Queue<SendBufferRef>		_sendQueue;
	Atomic<bool>				_isSending = false;

private:
	ConnectEvent 				_connectEvent;
	DisconnectEvent				_disconnectEvent;
	RecvEvent 					_recvEvent;
	SendEvent 					_sendEvent;
};
