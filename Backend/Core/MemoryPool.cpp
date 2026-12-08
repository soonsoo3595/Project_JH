#include "Core/MemoryPool.h"

#include "Core/CoreMacro.h"
#include <malloc.h>

MemoryPool::MemoryPool(std::size_t allocSize) : _allocSize(allocSize)
{
	CORE_ASSERT(_allocSize >= sizeof(MemoryHeader));

	::InitializeSListHead(&_header);
}

MemoryPool::~MemoryPool()
{
	// 모든 사용자가 메모리를 반납하고 워커가 종료된 뒤 풀을 소멸해야 한다.
	CORE_ASSERT(_useCount.load() == 0);

	while (SLIST_ENTRY* entry = ::InterlockedPopEntrySList(&_header))
	{
		::_aligned_free(static_cast<MemoryHeader*>(entry));
	}
}

void MemoryPool::Push(MemoryHeader* header) noexcept
{
	CORE_ASSERT(header != nullptr);
	CORE_ASSERT(header->allocSize > 0 && header->allocSize <= _allocSize);

	header->allocSize = 0;
	_useCount.fetch_sub(1);
	_reserveCount.fetch_add(1);
	::InterlockedPushEntrySList(&_header, static_cast<SLIST_ENTRY*>(header));
}

MemoryHeader* MemoryPool::Pop() noexcept
{
	MemoryHeader* header = static_cast<MemoryHeader*>(::InterlockedPopEntrySList(&_header));
	if (header == nullptr)
	{
		// 풀에 남은 블록이 없으면 새로 할당한다. 헤더의 allocSize는 0으로 초기화한다.
		void* block = ::_aligned_malloc(_allocSize, MEMORY_ALLOCATION_ALIGNMENT);
		if (block == nullptr)
		{
			return nullptr;
		}
		header = new (block) MemoryHeader(0);
	}
	else
	{
		CORE_ASSERT(header->allocSize == 0);
		_reserveCount.fetch_sub(1);
	}

	_useCount.fetch_add(1);
	return header;
}
