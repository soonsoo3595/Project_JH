#pragma once

#include "Container.h"
#include "StatusCode.h"

class RecvBuffer
{
public:
	enum { BUFFER_COUNT = 2 };
	CORE_STATIC_ASSERT(BUFFER_COUNT > 0, "수신 버퍼 배수는 양수여야 합니다.");

	RecvBuffer(int32 bufferSize);
	~RecvBuffer() = default;

	void			OnInit();
	StatusCode		OnRead(int32 bytesTransferred);
	StatusCode		OnWrite(int32 bytesTransferred);

	BYTE*			GetReadPos() noexcept { return _buffer.data() + _readPos; }
	BYTE*			GetWritePos() noexcept { return _buffer.data() + _writePos; }

	int32			GetDataSize() const noexcept { return _writePos - _readPos; }
	int32			GetFreeSize() const noexcept { return _capacity - _writePos; }

private:
	int32			_capacity = 0;
	int32 			_bufferSize = 0;
	int32			_readPos = 0;
	int32			_writePos = 0;

	Vector<BYTE>	_buffer;
};
