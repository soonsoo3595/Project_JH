#include "IocpEvent.h"

IocpEvent::IocpEvent(IocpEventType type) : _type(type)
{
	Init();
}

void IocpEvent::Init()
{
	CORE_ASSERT(_isSubmitted == false);
	// 내부 값들은 운영체제가 사용하는 값
	OVERLAPPED::hEvent = 0;
	OVERLAPPED::Internal = 0;
	OVERLAPPED::InternalHigh = 0;
	OVERLAPPED::Offset = 0;
	OVERLAPPED::OffsetHigh = 0;
	SetOwner(nullptr);
}
