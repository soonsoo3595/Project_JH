#pragma once

#include "Core/Types.h"

#include <windows.h>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <type_traits>

class BaseAllocator
{
public:
	static void*	Alloc(std::size_t size, std::size_t alignment = MEMORY_ALLOCATION_ALIGNMENT) noexcept;
	static void		Release(void* ptr, std::size_t alignment = MEMORY_ALLOCATION_ALIGNMENT) noexcept;
};

// 디버깅용. 정렬된 데이터 바로 뒤에 접근 불가 페이지를 배치한다.
class StompAllocator
{
public:
	static void*	Alloc(std::size_t size, std::size_t alignment = MEMORY_ALLOCATION_ALIGNMENT) noexcept;
	static void		Release(void* ptr, std::size_t alignment = MEMORY_ALLOCATION_ALIGNMENT) noexcept;
};

class PoolAllocator
{
public:
	// 기본 정렬보다 큰 타입은 풀 대신 정렬 할당한다. 해제에도 같은 alignment를 전달한다.
	static void*	Alloc(std::size_t size, std::size_t alignment = MEMORY_ALLOCATION_ALIGNMENT);
	static void		Release(void* ptr, std::size_t alignment = MEMORY_ALLOCATION_ALIGNMENT) noexcept;
};

// 빌드 전에 이 별칭 한 곳에서 선택한다. 할당과 해제는 항상 같은 정책을 사용한다.
using Allocator = PoolAllocator;

template<typename T>
class StlAllocator
{
public:
	using value_type = T;
	using pointer = T*;
	using const_pointer = const T*;
	using size_type = std::size_t;
	using difference_type = std::ptrdiff_t;
	using propagate_on_container_move_assignment = std::true_type;

	template<typename Other>
	struct rebind { using other = StlAllocator<Other>; };

	StlAllocator() noexcept = default;
	template<typename Other>
	StlAllocator(const StlAllocator<Other>&) noexcept {}

	pointer allocate(size_type count)
	{
		if (count > max_size())
		{
			std::abort();
		}
		if (count == 0)
		{
			return nullptr;
		}
		void* block = Allocator::Alloc(count * sizeof(T), alignof(T));
		if (block == nullptr)
		{
			std::abort();
		}
		return static_cast<pointer>(block);
	}

	void deallocate(pointer ptr, size_type) noexcept
	{
		Allocator::Release(ptr, alignof(T));
	}

	size_type max_size() const noexcept
	{
		return (std::numeric_limits<size_type>::max)() / sizeof(T);
	}
};

template<typename T, typename Other>
bool operator==(const StlAllocator<T>&, const StlAllocator<Other>&) noexcept { return true; }

template<typename T, typename Other>
bool operator!=(const StlAllocator<T>&, const StlAllocator<Other>&) noexcept { return false; }
