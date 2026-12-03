#include "Core/RecvBuffer.h"

#include "Core/CoreMacro.h"
#include <limits>

RecvBuffer::RecvBuffer(int32 bufferSize) : _bufferSize(bufferSize)
{
	CORE_ASSERT(_bufferSize > 0);
	CORE_ASSERT(_bufferSize <= (std::numeric_limits<int32>::max)() / BUFFER_COUNT);

	_capacity = _bufferSize * BUFFER_COUNT;
	_buffer.resize(_capacity);
}

void RecvBuffer::OnInit()
{
	const int32 dataSize = GetDataSize();
	if (dataSize == 0)
	{
		// readPos == writePos일 때 Pos 0으로 초기화
		_readPos = _writePos = 0;
		return;
	}

	if (GetFreeSize() < _bufferSize)
	{
		std::memmove(_buffer.data(), _buffer.data() + _readPos, dataSize);
		_readPos = 0;
		_writePos = dataSize;
	}
}

StatusCode RecvBuffer::OnRead(int32 bytesTransferred)
{
	if (bytesTransferred < 0)
	{
		return StatusCode::SC_BUFFER_INVALID_SIZE;
	}

	if (GetDataSize() < bytesTransferred)
	{
		return StatusCode::SC_BUFFER_INSUFFICIENT_DATA;
	}

	_readPos += bytesTransferred;
	return StatusCode::SC_SUCCESS;
}

StatusCode RecvBuffer::OnWrite(int32 bytesTransferred)
{
	if (bytesTransferred < 0)
	{
		return StatusCode::SC_BUFFER_INVALID_SIZE;
	}

	if (GetFreeSize() < bytesTransferred)
	{
		return StatusCode::SC_BUFFER_INSUFFICIENT_SPACE;
	}

	_writePos += bytesTransferred;
	return StatusCode::SC_SUCCESS;
}
