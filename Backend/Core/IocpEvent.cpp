#include "IocpEvent.h"
#include "Core/SendBuffer.h"

IocpEvent::IocpEvent(IocpEventType type) : _type(type)
{
	Init();
}

void IocpEvent::Init()
{
	// 내부 값들은 운영체제가 사용하는 값
	OVERLAPPED::hEvent = 0;
	OVERLAPPED::Internal = 0;
	OVERLAPPED::InternalHigh = 0;
	OVERLAPPED::Offset = 0;
	OVERLAPPED::OffsetHigh = 0;
	SetOwner(nullptr);
}

StatusCode SendEvent::OnSend(int32 numOfBytes)
{
	uint64 remainingSize = 0;
	for (SendBufferRef buffer : sendBuffers)
	{
		remainingSize += buffer->GetDataSize();
	}
	if (numOfBytes <= 0 || remainingSize < static_cast<uint64>(sendOffset)
		|| static_cast<uint64>(numOfBytes) > remainingSize - sendOffset)
	{
		return StatusCode::SC_BUFFER_INVALID_SIZE;
	}

	std::size_t completedCount = 0;
	while (numOfBytes > 0)
	{
		const int32 remaining = sendBuffers[completedCount]->GetDataSize() - sendOffset;
		if (numOfBytes < remaining)
		{
			sendOffset += numOfBytes;
			break;
		}
		numOfBytes -= remaining;
		++completedCount;
		sendOffset = 0;
	}
	sendBuffers.erase(sendBuffers.begin(), sendBuffers.begin() + completedCount);
	return StatusCode::SC_SUCCESS;
}