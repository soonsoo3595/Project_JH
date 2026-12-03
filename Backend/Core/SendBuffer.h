#pragma once

#include "Core/Lock.h"
#include "Core/Container.h"
#include "Core/StatusCode.h"

// Open·작성·Close는 같은 생산 스레드에서 순서대로 수행한다.
// Close 후 다른 스레드로 전달하며 송신 완료까지 참조를 유지한다.
class SendBuffer
{
public:
	SendBuffer(SendBufferChunkRef owner, BYTE* buffer, int32 capacity);
	~SendBuffer();

	SendBuffer(const SendBuffer&) = delete;
	SendBuffer& operator=(const SendBuffer&) = delete;

	StatusCode			OnWrite(int32 bytesTransferred);
	StatusCode			Close(int32 writeSize);
	StatusCode			Close();

	BYTE*				GetWritePos() noexcept;
	const BYTE*			GetData() const noexcept			{ return _buffer; }
	int32				GetDataSize() const noexcept		{ return _writeSize; }
	int32				GetFreeSize() const noexcept		{ return _capacity - _writeSize; }
	bool				IsClosed() const noexcept			{ return _closed; }

private:
	SendBufferChunkRef	_owner;
	BYTE*				_buffer = nullptr;
	int32				_capacity = 0;
	int32				_writeSize = 0;
	bool				_closed = false;
};

class SendBufferChunk : public std::enable_shared_from_this<SendBufferChunk>
{
public:
	enum 
	{ 
		SEND_BUFFER_CHUNK_SIZE = 6000 
	};

	CORE_STATIC_ASSERT(SEND_BUFFER_CHUNK_SIZE > 0, "송신 청크 크기는 양수여야 합니다.");

	SendBufferChunk() = default;
	SendBufferChunk(const SendBufferChunk&) = delete;
	SendBufferChunk& operator=(const SendBufferChunk&) = delete;

	bool				IsOpen() const noexcept				{ return _open; }
	int32				GetFreeSize() const noexcept		{ return static_cast<int32>(_buffer.size()) - _usedSize; }

	void				Reset();
	SendBufferRef		Open(int32 capacity);
	void				Close(int32 writeSize);

private:
	Array<BYTE, SEND_BUFFER_CHUNK_SIZE> _buffer;
	int32								_usedSize = 0;
	bool								_open = false;
};

class SendBufferManager
{
public:
	SendBufferManager() = default;
	// 모든 버퍼·TLS 청크를 반환하고 워커를 합류한 뒤 소멸한다.
	~SendBufferManager();

	SendBufferManager(const SendBufferManager&) = delete;
	SendBufferManager& operator=(const SendBufferManager&) = delete;

public:
	// 예약 크기는 1~6000바이트. 이전 버퍼를 Close한 뒤 다음 버퍼를 연다.
	SendBufferRef Open(int32 capacity);

private:
	SendBufferChunkRef			Pop();
	void						Push(SendBufferChunk* chunk);

	USE_LOCK;
	Vector<SendBufferChunk*>	_sendBufferChunks;
};
