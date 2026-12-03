#include "Core/Allocator.h"

#include "Core/Memory.h"
#include "Core/CoreGlobal.h"

#include "Core/CoreMacro.h"
#include <malloc.h>

void* BaseAllocator::Alloc(std::size_t size, std::size_t alignment) noexcept
{
	CORE_ASSERT(alignment > 0 && (alignment & (alignment - 1)) == 0);
	if (alignment > MEMORY_ALLOCATION_ALIGNMENT)
	{
		return ::_aligned_malloc(size == 0 ? 1 : size, alignment);
	}
	// size가 0이면 할당에 실패한 것과 구분하기 위해 1바이트를 할당한다. malloc(0)은 구현에 따라 nullptr을 반환할 수도 있다.
	return std::malloc(size == 0 ? 1 : size);
}

void BaseAllocator::Release(void* ptr, std::size_t alignment) noexcept
{
	if (alignment > MEMORY_ALLOCATION_ALIGNMENT)
	{
		::_aligned_free(ptr);
		return;
	}
	std::free(ptr);
}

void* StompAllocator::Alloc(std::size_t size, std::size_t alignment) noexcept
{
	CORE_ASSERT(alignment > 0 && (alignment & (alignment - 1)) == 0);
	if (alignment < MEMORY_ALLOCATION_ALIGNMENT)
	{
		alignment = MEMORY_ALLOCATION_ALIGNMENT;
	}
	SYSTEM_INFO info{};
	::GetSystemInfo(&info);
	const std::size_t pageSize = info.dwPageSize;
	const std::size_t maxSize = (std::numeric_limits<std::size_t>::max)();

	size = size == 0 ? 1 : size;
	if (size > maxSize - (alignment - 1))
	{
		return nullptr;
	}

	const std::size_t alignedSize = (size + alignment - 1) & ~(alignment - 1);
	if (alignedSize > maxSize - (pageSize - 1))
	{
		return nullptr;
	}

	const std::size_t dataSize = ((alignedSize + pageSize - 1) / pageSize) * pageSize;
	// 페이지보다 큰 정렬에도 보호 페이지 위치를 맞출 수 있도록 여유 공간을 확보한다.
	const std::size_t padding = alignment > pageSize ? alignment - 1 : 0;
	if (dataSize > maxSize - pageSize || padding > maxSize - pageSize - dataSize)
	{
		return nullptr;
	}

	BYTE* base = static_cast<BYTE*>(::VirtualAlloc(nullptr, dataSize + pageSize + padding, MEM_RESERVE, PAGE_NOACCESS));
	if (base == nullptr)
	{
		return nullptr;
	}

	const std::uintptr_t dataEnd = reinterpret_cast<std::uintptr_t>(base) + dataSize;
	BYTE* guard = reinterpret_cast<BYTE*>((dataEnd + alignment - 1) & ~(alignment - 1));
	const std::size_t commitSize = static_cast<std::size_t>(guard - base);
	if (::VirtualAlloc(base, commitSize, MEM_COMMIT, PAGE_READWRITE) == nullptr)
	{
		::VirtualFree(base, 0, MEM_RELEASE);
		return nullptr;
	}

	return guard - alignedSize;
}

void StompAllocator::Release(void* ptr, std::size_t) noexcept
{
	if (ptr == nullptr)
	{
		return;
	}

	MEMORY_BASIC_INFORMATION info{};
	if (::VirtualQuery(ptr, &info, sizeof(info)) == 0)
	{
		std::abort();
	}
	if (::VirtualFree(info.AllocationBase, 0, MEM_RELEASE) == FALSE)
	{
		std::abort();
	}
}

void* PoolAllocator::Alloc(std::size_t size, std::size_t alignment)
{
	CORE_ASSERT(alignment > 0 && (alignment & (alignment - 1)) == 0);
	if (alignment > MEMORY_ALLOCATION_ALIGNMENT)
	{
		return ::_aligned_malloc(size == 0 ? 1 : size, alignment);
	}
	return GMemory->Allocate(size);
}

void PoolAllocator::Release(void* ptr, std::size_t alignment) noexcept
{
	if (alignment > MEMORY_ALLOCATION_ALIGNMENT)
	{
		::_aligned_free(ptr);
		return;
	}

	GMemory->Release(ptr);
}
