#pragma once

#include <cstdio>
#include <cstdlib>
#include <typeinfo>

#define USE_MANY_LOCKS(count) Lock _locks[count]
#define USE_LOCK USE_MANY_LOCKS(1)
#define READ_LOCK_IDX(idx) ReadLockGuard readLockGuard_##idx(_locks[idx], typeid(*this).name())
#define READ_LOCK READ_LOCK_IDX(0)
#define WRITE_LOCK_IDX(idx) WriteLockGuard writeLockGuard_##idx(_locks[idx], typeid(*this).name())
#define WRITE_LOCK WRITE_LOCK_IDX(0)


// 컴파일 시점 검사. 실패하면 메시지와 함께 컴파일 오류가 발생한다.
#define CORE_STATIC_ASSERT(expr, message) static_assert((expr), message)

// Debug·Release 모두 조건을 한 번 평가한다. 내부 전제 위반 시 진단 후 즉시 종료한다.
// 정상 실행 중 발생할 수 있는 실패는 StatusCode로 처리한다.
#define CORE_ASSERT(expr) \
	do \
	{ \
		if (static_cast<bool>(expr) == false) \
		{ \
			std::fprintf(stderr, "CORE_ASSERT 실패: %s\n파일: %s:%d\n", #expr, __FILE__, __LINE__); \
			std::fflush(stderr); \
			std::abort(); \
		} \
	} while (false)
