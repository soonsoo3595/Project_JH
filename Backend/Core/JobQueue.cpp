#include "Core/CoreTLS.h"
#include "Core/CoreGlobal.h"
#include "Core/CoreMacro.h"
#include <windows.h>
#include "Core/JobQueue.h"
#include "Core/GlobalQueue.h"

/*--------------
	JobQueue
---------------*/

void JobQueue::Push(JobRef job, bool pushOnly)
{
	CORE_ASSERT(job != nullptr);

	const int32 prevCount = _jobCount.fetch_add(1);
	_jobs.Push(job);

	// 첫번째 Job을 넣은 쓰레드가 실행까지 담당
	if (prevCount == 0)
	{
		// 이미 실행중인 JobQueue가 없으면 
		// 그냥 잡을 푸시만 하고 나가겠다고 하면 나가게 옵션 주기
		if (LCurrentJobQueue == nullptr && pushOnly == false)
		{
			Execute();
		}
		else
		{
			// 여유 있는 다른 쓰레드가 실행하도록 GlobalQueue에 넘긴다
			// GlobalQueue에 푸시한 잡큐는 어디서 실행하냐 -> ThreadManager로
			GGlobalQueue->Push(shared_from_this());
		}
	}
}

void JobQueue::Execute()
{
	JobQueueRef keepAlive = shared_from_this();
	CORE_ASSERT(LCurrentJobQueue == nullptr);
	LCurrentJobQueue = this;

	while (true)
	{
		Vector<JobRef> jobs;
		_jobs.PopAll(OUT jobs);

		const int32 jobCount = static_cast<int32>(jobs.size());
		for (int32 i = 0; i < jobCount; i++)
		{
			jobs[i]->Execute();
		}

		// 남은 일감이 0개라면 종료
		if (_jobCount.fetch_sub(jobCount) == jobCount)
		{
			LCurrentJobQueue = nullptr;
			return;
		}

		const uint64 now = ::GetTickCount64();
		if (now >= LEndTickCount)
		{
			LCurrentJobQueue = nullptr;
			// 여유 있는 다른 쓰레드가 실행하도록 GlobalQueue에 넘긴다
			GGlobalQueue->Push(shared_from_this());
			break;
		}
	}
}

void JobQueue::ClearJobs()
{
	Vector<JobRef> removed;
	_jobs.PopAll(removed);
	_jobCount.fetch_sub(static_cast<int32>(removed.size()));
}