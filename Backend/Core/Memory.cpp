#include "Core/Memory.h"

#include <cassert>
#include <limits>
#include <malloc.h>

Memory::Memory() : _pools(POOL_COUNT), _poolTable(MAX_ALLOC_SIZE + 1, nullptr)
{
	std::size_t poolIndex = 0;
	std::size_t tableIndex = 0;
	for (std::size_t size = 32; size <= MAX_ALLOC_SIZE;)
	{
		std::unique_ptr<MemoryPool>& pool = _pools[poolIndex++];
		pool.reset(new MemoryPool(size));

		while (tableIndex <= size)
		{
			_poolTable[tableIndex++] = pool.get();
		}
		size += size < 1024 ? 32 : (size < 2048 ? 128 : 256);
	}
	assert(poolIndex == POOL_COUNT);
}

Memory& Memory::GetInstance()
{
	static Memory memory;
	return memory;
}

void* Memory::Allocate(std::size_t size) noexcept
{
	// 헤더를 포함한 전체 크기가 std::size_t 범위를 넘어가면 nullptr을 반환한다.
	if (size > (std::numeric_limits<std::size_t>::max)() - sizeof(MemoryHeader))
	{
		return nullptr;
	}

	const std::size_t allocSize = size + sizeof(MemoryHeader);
	MemoryHeader* header = nullptr;

	if (allocSize > MAX_ALLOC_SIZE)
	{
		header = static_cast<MemoryHeader*>(::_aligned_malloc(allocSize, MEMORY_ALLOCATION_ALIGNMENT));
	}
	else
	{
		header = _poolTable[allocSize]->Pop();
	}

	return header != nullptr ? MemoryHeader::AttachHeader(header, allocSize) : nullptr;
}

void Memory::Release(void* ptr) noexcept
{
	if (ptr == nullptr)
	{
		return;
	}

	MemoryHeader* header = MemoryHeader::DetachHeader(ptr);
	assert(header->allocSize >= sizeof(MemoryHeader));
	const std::size_t allocSize = header->allocSize;
	if (allocSize > MAX_ALLOC_SIZE)
	{
		::_aligned_free(header);
	}
	else
	{
		_poolTable[allocSize]->Push(header);
	}
}
