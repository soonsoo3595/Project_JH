#pragma once

#include "Core/Types.h"

#include <windows.h>
#include <cstddef>
#include <new>

// [MemoryHeader][사용자 데이터]. SLIST 노드와 사용자 데이터의 정렬을 함께 보장한다.
struct alignas(MEMORY_ALLOCATION_ALIGNMENT) MemoryHeader : public SLIST_ENTRY
{
	explicit MemoryHeader(std::size_t size) noexcept : allocSize(size) {}

	// 사용자 데이터 시작 주소를 반환
	static void* AttachHeader(MemoryHeader* header, std::size_t size) noexcept
	{
		new (header) MemoryHeader(size);
		return header + 1;
	}

	// 사용자 데이터 주소에서 헤더를 찾아 반환
	static MemoryHeader* DetachHeader(void* ptr) noexcept
	{
		return static_cast<MemoryHeader*>(ptr) - 1;
	}

	// 0이면 사용자 데이터가 아직 할당되지 않은 상태다. 풀에서 Pop 시 0으로 초기화한다.
	std::size_t allocSize = 0;
};

CORE_STATIC_ASSERT(alignof(MemoryHeader) >= MEMORY_ALLOCATION_ALIGNMENT,
	"메모리 헤더는 SLIST 정렬을 만족해야 합니다.");
CORE_STATIC_ASSERT(sizeof(MemoryHeader) % MEMORY_ALLOCATION_ALIGNMENT == 0,
	"메모리 헤더 뒤의 사용자 데이터도 정렬되어야 합니다.");

class alignas(MEMORY_ALLOCATION_ALIGNMENT) MemoryPool final
{
public:
	explicit MemoryPool(std::size_t allocSize);
	~MemoryPool();

	MemoryPool(const MemoryPool&) = delete;
	MemoryPool& operator=(const MemoryPool&) = delete;
	MemoryPool(MemoryPool&&) = delete;
	MemoryPool& operator=(MemoryPool&&) = delete;

	void					Push(MemoryHeader* header) noexcept;
	MemoryHeader*			Pop() noexcept;

private:
	SLIST_HEADER			_header{};

	std::size_t				_allocSize = 0;		// 풀의 단일 블록 크기. 헤더 포함
	Atomic<std::size_t>		_useCount{0};		// 사용중인 메모리 수
	Atomic<std::size_t>		_reserveCount{0};	// 보관중인 메모리 수
};

CORE_STATIC_ASSERT(alignof(MemoryPool) >= MEMORY_ALLOCATION_ALIGNMENT,
	"메모리 풀은 SLIST 헤더의 정렬을 만족해야 합니다.");
