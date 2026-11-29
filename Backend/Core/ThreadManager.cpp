#include "Core/ThreadManager.h"

#include "Core/CoreTLS.h"

#include "Core/CoreMacro.h"
#include "Core/CoreGlobal.h"
#include <windows.h>

ThreadManager::ThreadManager()
{
	InitTLS();
}

ThreadManager::~ThreadManager()
{
	Join();
}

void ThreadManager::Launch(std::function<void()> callback)
{
	CORE_ASSERT(static_cast<bool>(callback));
	WRITE_LOCK;
	_threads.emplace_back([callback]()
		{
			InitTLS();
			callback();
			DestroyTLS();
		});
}

void ThreadManager::Join()
{
	for (std::thread& thread : _threads)
	{
		if (thread.joinable())
		{
			thread.join();
		}
	}
	_threads.clear();
}

void ThreadManager::InitTLS()
{
	static Atomic<uint32> nextThreadId{ 1 };
	if (LThreadId == 0)
	{
		LThreadId = nextThreadId.fetch_add(1);
		CORE_ASSERT(LThreadId > 0 && LThreadId <= 0xFFFF);
	}
}

void ThreadManager::DestroyTLS()
{
	LSendBufferChunk.reset();
	CORE_ASSERT(LLockStack.empty());
}

