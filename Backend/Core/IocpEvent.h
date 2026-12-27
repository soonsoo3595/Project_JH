#pragma once

#include "Types.h"
#include "Core/Container.h"

#include <winsock2.h>
#include <windows.h>

enum class IocpEventType : uint8
{
	None,
	Connect,
	Disconnect,
	Accept,
	Recv,
	Send
};

// 어떤 I/O가 완료되었는지 나타내는 이벤트다.
class IocpEvent : public OVERLAPPED
{
public:
	explicit IocpEvent(IocpEventType type);
	IocpEvent(const IocpEvent&) = delete;
	IocpEvent& operator=(const IocpEvent&) = delete;
	IocpEvent(IocpEvent&&) = delete;
	IocpEvent& operator=(IocpEvent&&) = delete;

	// 이전 I/O의 완료 처리 후 호출한다. OVERLAPPED를 초기화하고 소유 참조를 해제한다.
	void			Init();

	IocpEventType	GetEventType() const					{ return _type; }
	IocpObjectRef	GetOwner() const						{ return _owner; }

	// I/O 요청 전에 설정하고, 즉시 실패해 완료가 오지 않는 경우 호출자가 해제한다.
	void			SetOwner(IocpObjectRef owner)			{ _owner = owner; }
	// Session의 상태 잠금 아래에서만 읽고 쓴다. 완료 처리 종료까지 제출 상태를 유지한다.
	bool IsSubmitted() const noexcept
	{
		return _isSubmitted;
	}
	void SetSubmitted(bool submitted) noexcept
	{
		_isSubmitted = submitted;
	}

private:
	IocpEventType	_type;
	IocpObjectRef	_owner;
	bool _isSubmitted = false;
};

class ConnectEvent : public IocpEvent
{
public:
	ConnectEvent() : IocpEvent(IocpEventType::Connect) {}
};

class DisconnectEvent : public IocpEvent
{
public:
	DisconnectEvent() : IocpEvent(IocpEventType::Disconnect) {}
};

class AcceptEvent : public IocpEvent
{
public:
	AcceptEvent() : IocpEvent(IocpEventType::Accept) {}

	SessionRef session;
	bool tracksSession = false;
};

class RecvEvent : public IocpEvent
{
public:
	RecvEvent() : IocpEvent(IocpEventType::Recv) {}
};

class SendEvent : public IocpEvent
{
public:
	SendEvent() : IocpEvent(IocpEventType::Send) {}

	Vector<SendBufferRef> sendBuffers;
	int32 sendOffset = 0;
};
