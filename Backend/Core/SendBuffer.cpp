#include "Core/SendBuffer.h"

#include <cassert>

SendBuffer::SendBuffer(int32 bufferSize) : _capacity(bufferSize)
{
	assert(_capacity > 0);
	_buffer.resize(static_cast<std::size_t>(_capacity));
}

SendBuffer::~SendBuffer()
{
}

StatusCode SendBuffer::OnWrite(int32 bytesTransferred)
{
	if (bytesTransferred < 0)
	{
		return StatusCode::SC_BUFFER_INVALID_SIZE;
	}
	if (bytesTransferred > GetFreeSize())
	{
		return StatusCode::SC_BUFFER_INSUFFICIENT_SPACE;
	}

	_writeSize += bytesTransferred;
	return StatusCode::SC_SUCCESS;
}
