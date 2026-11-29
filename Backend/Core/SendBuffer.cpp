#include "Core/SendBuffer.h"

#include "Core/CoreMacro.h"
#include "Core/CoreTLS.h"
#include "Core/Memory.h"
#include "Core/ObjectPool.h"


SendBuffer::SendBuffer(SendBufferChunkRef owner, BYTE* buffer, int32 capacity)
	: _owner(owner), _buffer(buffer), _capacity(capacity)
{
	CORE_ASSERT(_owner != nullptr && _buffer != nullptr && _capacity > 0);
}

SendBuffer::~SendBuffer()
{
	// 작성 중 소멸되는 버퍼는 예약을 취소한다. Close 전에는 생산 스레드에서만 해제한다.
	if (_closed == false)
	{
		_owner->Close(0);
	}
}

BYTE* SendBuffer::GetWritePos() noexcept
{
	CORE_ASSERT(_closed == false);
	return _buffer + _writeSize;
}

StatusCode SendBuffer::OnWrite(int32 bytesTransferred)
{
	if (_closed)
	{
		return StatusCode::SC_BUFFER_ALREADY_CLOSED;
	}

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

StatusCode SendBuffer::Close(int32 writeSize)
{
	if (_closed)
	{
		return StatusCode::SC_BUFFER_ALREADY_CLOSED;
	}

	if (writeSize < 0)
	{
		return StatusCode::SC_BUFFER_INVALID_SIZE;
	}

	if (writeSize > _capacity)
	{
		return StatusCode::SC_BUFFER_INSUFFICIENT_SPACE;
	}

	_owner->Close(writeSize);
	_writeSize = writeSize;
	_closed = true;
	return StatusCode::SC_SUCCESS;
}

StatusCode SendBuffer::Close()
{
	return Close(_writeSize);
}

void SendBufferChunk::Reset()
{
	_open = false;
	_usedSize = 0;
}

SendBufferRef SendBufferChunk::Open(int32 capacity)
{
	CORE_ASSERT(_open == false);
	CORE_ASSERT(capacity > 0 && capacity <= GetFreeSize());

	_open = true;
	return ObjectPool<SendBuffer>::MakeShared(shared_from_this(), _buffer.data() + _usedSize, capacity);
}

void SendBufferChunk::Close(int32 writeSize)
{
	CORE_ASSERT(_open && writeSize >= 0 && writeSize <= GetFreeSize());

	_usedSize += writeSize;
	_open = false;
}

SendBufferManager::~SendBufferManager()
{
	for (SendBufferChunk* chunk : _sendBufferChunks)
	{
		Xdelete(chunk);
	}
}

SendBufferRef SendBufferManager::Open(int32 capacity)
{
	CORE_ASSERT(capacity > 0 && capacity <= SendBufferChunk::SEND_BUFFER_CHUNK_SIZE);
	CORE_ASSERT(LSendBufferChunk == nullptr || LSendBufferChunk->IsOpen() == false);

	// TLS 청크가 없거나 여유 공간이 부족하면 새 청크를 가져온다.
	if (LSendBufferChunk == nullptr || LSendBufferChunk->GetFreeSize() < capacity)
	{
		// 먼저 TLS 참조를 반납하면 이미 사용이 끝난 청크를 즉시 다시 가져올 수 있다.
		LSendBufferChunk.reset();
		LSendBufferChunk = Pop();
		LSendBufferChunk->Reset();
	}

	return LSendBufferChunk->Open(capacity);
}

SendBufferChunkRef SendBufferManager::Pop()
{
	SendBufferChunk* chunk = nullptr;
	{
		WRITE_LOCK;
		if (_sendBufferChunks.empty() == false)
		{
			chunk = _sendBufferChunks.back();
			_sendBufferChunks.pop_back();
		}
	}

	if (chunk == nullptr)
	{
		chunk = Xnew<SendBufferChunk>();
	}

	return SendBufferChunkRef(chunk, [this](SendBufferChunk* released)
	{
		Push(released);
	});
}

void SendBufferManager::Push(SendBufferChunk* chunk)
{
	WRITE_LOCK;
	_sendBufferChunks.push_back(chunk);
}
