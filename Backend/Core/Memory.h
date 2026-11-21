#pragma once

#include "Core/Allocator.h"
#include "Core/MemoryPool.h"

#include <memory>
#include <utility>
#include <vector>

class Memory final
{
public:
	enum
	{
		POOL_COUNT = (1024 / 32) + (1024 / 128) + (2048 / 256),
		MAX_ALLOC_SIZE = 4096
	};

	Memory();
	~Memory() = default;
	Memory(const Memory&) = delete;
	Memory& operator=(const Memory&) = delete;
	Memory(Memory&&) = delete;
	Memory& operator=(Memory&&) = delete;

	// size는 헤더를 제외한 바이트 수다. 할당 실패·크기 오버플로는 nullptr로 반환한다.
	void*				Allocate(std::size_t size) noexcept;
	void				Release(void* ptr) noexcept;

	static Memory&		GetInstance();

private:
	// 자체 초기화가 PoolAllocator로 재진입하지 않도록 내부만 표준 할당자를 쓴다.
	std::vector<std::unique_ptr<MemoryPool>>	_pools;
	std::vector<MemoryPool*>					_poolTable;
};

template<typename Type, typename... Args>
Type* Xnew(Args&&... args)
{
	void* block = Allocator::Alloc(sizeof(Type), alignof(Type));
	if (block == nullptr)
	{
		std::abort();
	}

	// 생성자가 예외를 전파하더라도 원시 메모리는 반납한다. 별도의 catch는 두지 않는다.
	const auto releaseBlock = [](void* ptr) { Allocator::Release(ptr, alignof(Type)); };
	std::unique_ptr<void, decltype(releaseBlock)> guard(block, releaseBlock);
	Type* object = new (block) Type(std::forward<Args>(args)...);
	guard.release();
	return object;
}

// 생성할 때의 정확한 Type으로 호출한다. new/delete 및 다른 할당자와 혼용하지 않는다.
template<typename Type>
void Xdelete(Type* object) noexcept
{
	if (object == nullptr)
	{
		return;
	}

	object->~Type();
	Allocator::Release(object, alignof(Type));
}

template<typename Type, typename... Args>
std::shared_ptr<Type> MakeShared(Args&&... args)
{
	return std::shared_ptr<Type>(Xnew<Type>(std::forward<Args>(args)...), &Xdelete<Type>, StlAllocator<Type>());
}
