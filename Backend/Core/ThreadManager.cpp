#include "Core/ThreadManager.h"

#include "Core/CoreTLS.h"

#include "Core/CoreMacro.h"
#include "Core/CoreGlobal.h"
#include "Core/GlobalQueue.h"
#include "Core/JobQueue.h"
#include "Core/JobTimer.h"
#include <limits>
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
	}
	// Lock의 상위 16비트에 저장되므로 실행 중 발급한 ID의 범위를 확인한다.
	CORE_ASSERT(LThreadId > 0 && LThreadId <= (std::numeric_limits<uint16>::max)());
}

void ThreadManager::DestroyTLS()
{
	LSendBufferChunk.reset();
	CORE_ASSERT(LLockStack.empty());
	CORE_ASSERT(LCurrentJobQueue == nullptr);
	LEndTickCount = 0;
}

void ThreadManager::DoGlobalQueueWork()
{
	while (::GetTickCount64() <= LEndTickCount)
	{
		JobQueueRef jobQueue = GGlobalQueue->Pop();
		if (jobQueue == nullptr)
		{
			break;
		}
		jobQueue->Execute();
	}
}

void ThreadManager::DistributeReservedJobs()
{
	GJobTimer->Distribute(::GetTickCount64());
}
