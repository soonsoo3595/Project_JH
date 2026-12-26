#pragma once

#include "Core/Lock.h"
#include "Core/Types.h"
#include "Core/StatusCode.h"
#include "Core/IocpCore.h"
#include "Core/IocpEvent.h"
#include "Core/RecvBuffer.h"
#include "Core/NetAddress.h"

class Service;
class IocpEvent;

class Session : public IocpObject
{
	friend class Listener;

	enum
	{
		BUFFER_SIZE = 0x10000, // 64KB
	};

public:
	Session();
	virtual ~Session();

	std::shared_ptr<Service>	GetService() const noexcept { return _service.lock(); }
	void						SetService(std::shared_ptr<Service> service) noexcept { _service = service; }

	// 연결 완료 콜백 전에 설정한다. 연결 중에는 주소를 변경하지 않는다.
	void						SetNetAddress(NetAddress address) noexcept { _netAddress = address; }
	NetAddress					GetAddress() const noexcept { return _netAddress; }

	uint64						GetSessionId() const noexcept { return _sessionId; }
	SOCKET						GetSocket() const noexcept { return _socket; }
	bool						IsConnected() const noexcept { return _isConnected.load(); }

	RecvBuffer&					GetRecvBuffer() noexcept { return _recvBuffer; }

public:
	virtual HANDLE				GetHandle() override { return reinterpret_cast<HANDLE>(_socket); }
	virtual void				Dispatch(IocpEvent* iocpEvent, DWORD numOfBytes = 0, DWORD error = ERROR_SUCCESS) override;

public:
	// 서비스 설정 후 최초 생성 시 한 번 호출해 소켓을 준비한다.
	StatusCode					Init();
	// 소켓 종료 후에도 남은 I/O의 완료 처리까지 세션과 버퍼를 유지해야 한다.
	StatusCode					CloseSocket();

	StatusCode					Send(SendBufferRef sendBuffer);
	StatusCode					Connect();
	StatusCode					Disconnect();

protected:
	virtual void OnConnected() {}
	virtual void OnDisconnected() {}
	// 처리한 바이트 수를 반환한다. 기본 구현은 받은 데이터를 모두 소비한다.
	virtual int32 OnRecv(BYTE* buffer, int32 length);
	virtual void OnSend(int32 length);

private:
	void HandleError();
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
	NetAddress					_netAddress{};

	Atomic<bool> 				_isConnected = false;
	Atomic<bool> 				_isConnecting = false;
	Atomic<bool> 				_isDisconnecting = false;

private:
	USE_LOCK;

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

// size는 헤더를 포함한 전체 길이. wire의 size/id는 명시적 리틀 엔디안이다.
struct PacketHeader
{
	uint16 size;
	uint16 id;
};

CORE_STATIC_ASSERT(sizeof(PacketHeader) == 4, "패킷 헤더는 4바이트여야 합니다.");

class PacketSession : public Session
{
public:
	enum { MAX_PACKET_SIZE = 6000 };

	PacketSession() = default;
	virtual ~PacketSession() = default;

	PacketSessionRef GetPacketSessionRef() { return std::static_pointer_cast<PacketSession>(shared_from_this()); }

protected:
	int32 OnRecv(BYTE* buffer, int32 length) override final;
	// 헤더를 포함한 패킷이다. buffer는 콜백이 반환되기 전까지만 사용한다.
	// false는 치명 오류다. 파싱을 멈추고 기존 수신 오류 경로에서 종료한다.
	virtual bool ProcessRecvPacket(BYTE* buffer, int32 length) { OnRecvPacket(buffer, length); return true; }
	// 기존 void 콜백을 구현한 파생 세션의 호환 경로다.
	virtual void OnRecvPacket(BYTE*, int32) {}
};
