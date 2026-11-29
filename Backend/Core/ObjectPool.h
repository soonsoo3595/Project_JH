#pragma once

#include "Core/CoreMacro.h"
#include "Core/Memory.h"

#include <limits>
#include <memory>
#include <type_traits>
#include <utility>

// 이전 프로젝트의 타입별 풀. Push에서 소멸하고 Pop에서 다시 생성한다.
// Pop/Push끼리 사용하며 new/delete 및 Xnew/Xdelete와 혼용하지 않는다.
template<typename Type>
class ObjectPool
{
public:
	template<typename... Args>
	static Type* Pop(Args&&... args)
	{
		return PopImpl(UsePool(), std::forward<Args>(args)...);
	}

	static void Push(Type* object) noexcept
	{
		if (object == nullptr)
		{
			return;
		}
		PushImpl(object, UsePool());
	}

	template<typename... Args>
	static std::shared_ptr<Type> MakeShared(Args&&... args)
	{
		return std::shared_ptr<Type>(Pop(std::forward<Args>(args)...), &Push, StlAllocator<Type>());
	}

private:
	// 별칭으로 선택한 정책을 존중한다. 과도 정렬 타입은 공통 정렬 할당 경로를 쓴다.
	using UsePool = std::integral_constant<bool,
		std::is_same<Allocator, PoolAllocator>::value && alignof(Type) <= MEMORY_ALLOCATION_ALIGNMENT>;
	CORE_STATIC_ASSERT(sizeof(Type) <= (std::numeric_limits<std::size_t>::max)() - sizeof(MemoryHeader),
		"객체 풀 블록 크기가 std::size_t 범위를 초과합니다.");

	static MemoryPool& GetPool()
	{
		static MemoryPool pool(sizeof(Type) + sizeof(MemoryHeader));
		return pool;
	}

	template<typename... Args>
	static Type* PopImpl(std::true_type, Args&&... args)
	{
		MemoryPool& pool = GetPool();
		MemoryHeader* header = pool.Pop();
		if (header == nullptr)
		{
			std::abort();
		}
		void* block = MemoryHeader::AttachHeader(header, sizeof(Type) + sizeof(MemoryHeader));
		// 생성자가 예외를 전파해도 확보한 블록은 반환한다. 별도 catch는 사용하지 않는다.
		const auto returnBlock = [&pool](void* ptr) { pool.Push(MemoryHeader::DetachHeader(ptr)); };
		std::unique_ptr<void, decltype(returnBlock)> guard(block, returnBlock);
		Type* object = new (block) Type(std::forward<Args>(args)...);
		guard.release();
		return object;
	}

	template<typename... Args>
	static Type* PopImpl(std::false_type, Args&&... args)
	{
		return Xnew<Type>(std::forward<Args>(args)...);
	}

	static void PushImpl(Type* object, std::true_type) noexcept
	{
		object->~Type();
		GetPool().Push(MemoryHeader::DetachHeader(object));
	}

	static void PushImpl(Type* object, std::false_type) noexcept
	{
		Xdelete(object);
	}
};
