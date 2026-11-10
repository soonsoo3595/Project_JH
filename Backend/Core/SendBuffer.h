#pragma once

#include "Container.h"
#include "StatusCode.h"

// 송신 요청 후 완료될 때까지 수명을 유지하고 데이터를 수정하지 않는다.
class SendBuffer
{
public:
	SendBuffer(int32 bufferSize);
	~SendBuffer();

	StatusCode	OnWrite(int32 bytesTransferred);

	BYTE*		GetWritePos() noexcept			{ return _buffer.data() + _writeSize; }
	const BYTE* GetData() const noexcept		{ return _buffer.data(); }

	int32		GetDataSize() const noexcept	{ return _writeSize; }
	int32		GetFreeSize() const noexcept	{ return _capacity - _writeSize; }

private:
	int32			_capacity = 0;
	int32			_writeSize = 0;
	Vector<BYTE>	_buffer;
};
