#pragma once

#include "Core/CoreMacro.h"
#include "Core/Memory.h"

#include <limits>
#include <memory>
#include <type_traits>
#include <utility>

// Pop/Push끼리 사용한다. 풀 경로의 생성자는 예외를 던지지 않아야 한다.
template<typename Type>
class ObjectPool
{
public:
	template<typename... Args>
	static Type* Pop(Args&&... args)
	{
		// 다른 할당 정책이나 기본 정렬보다 큰 타입은 공통 할당 경로를 사용한다.
		if (std::is_same<Allocator, PoolAllocator>::value == false || alignof(Type) > MEMORY_ALLOCATION_ALIGNMENT)
		{
			return Xnew<Type>(std::forward<Args>(args)...);
		}

		MemoryHeader* header = s_pool.Pop();
		CORE_ASSERT(header != nullptr);

		Type* memory = static_cast<Type*>(MemoryHeader::AttachHeader(header, s_allocSize));
		new (memory) Type(std::forward<Args>(args)...);
		return memory;
	}

	static void Push(Type* object) noexcept
	{
		if (object == nullptr)
		{
			return;
		}

		if (std::is_same<Allocator, PoolAllocator>::value == false || alignof(Type) > MEMORY_ALLOCATION_ALIGNMENT)
		{
			Xdelete(object);
			return;
		}

		object->~Type();
		s_pool.Push(MemoryHeader::DetachHeader(object));
	}

	template<typename... Args>
	static std::shared_ptr<Type> MakeShared(Args&&... args)
	{
		return std::shared_ptr<Type>(Pop(std::forward<Args>(args)...), &Push);
	}

private:
	CORE_STATIC_ASSERT(sizeof(Type) <= (std::numeric_limits<std::size_t>::max)() - sizeof(MemoryHeader),
		"객체 풀의 헤더를 포함한 크기가 std::size_t 범위를 초과합니다.");
	static constexpr std::size_t s_allocSize = sizeof(Type) + sizeof(MemoryHeader);
	static MemoryPool s_pool;
};

template<typename Type>
constexpr std::size_t ObjectPool<Type>::s_allocSize;

template<typename Type>
MemoryPool ObjectPool<Type>::s_pool{ s_allocSize };
