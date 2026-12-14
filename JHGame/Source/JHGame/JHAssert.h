#pragma once

#include "Misc/AssertionMacros.h"

#include <cstdlib>

#define JH_STATIC_ASSERT(Condition, Message) static_assert((Condition), Message)

// 엔진의 Shipping 검사 설정과 관계없이 조건을 평가하고 실패하면 종료한다.
#define JH_ASSERT_ALL(Condition, Message) \
	do \
	{ \
		if (static_cast<bool>(Condition) == false) \
		{ \
			LowLevelFatalError(TEXT("JH_ASSERT 실패 [%s]: %s"), TEXT(#Condition), (Message)); \
			std::abort(); \
		} \
	} while (false)

#if UE_BUILD_DEBUG
	#define JH_ASSERT_DBG(Condition, Message) JH_ASSERT_ALL(Condition, Message)
#else
	#define JH_ASSERT_DBG(Condition, Message) ((void)0)
#endif

#if UE_BUILD_DEBUG || UE_BUILD_DEVELOPMENT
	#define JH_ASSERT_DEV(Condition, Message) JH_ASSERT_ALL(Condition, Message)
#else
	#define JH_ASSERT_DEV(Condition, Message) ((void)0)
#endif
