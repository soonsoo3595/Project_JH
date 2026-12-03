#include "Core/ObjectPool.h"
#include "Core/CoreMacro.h"
#include <limits>
#include <windows.h>
#include "Core/JobTimer.h"
#include "Core/JobQueue.h"

/*--------------
	JobTimer
---------------*/

void JobTimer::Reserve(uint64 tickAfter, std::weak_ptr<JobQueue> owner, JobRef job)
{
	const uint64 now = ::GetTickCount64();
	CORE_ASSERT(job != nullptr);
	CORE_ASSERT(tickAfter <= (std::numeric_limits<uint64>::max)() - now);

	const uint64 executeTick = now + tickAfter;
	JobData* jobData = ObjectPool<JobData>::Pop(owner, job);

	WRITE_LOCK;

	_items.push(TimerItem{ executeTick, jobData });
}

void JobTimer::Distribute(uint64 now)
{
	// 한 번에 하나의 스레드만 통과
	if (_distributing.exchange(true) == true)
	{
		return;
	}

	Vector<TimerItem> items;

	// _items에 있는 애들을 일단 다 먼저 꺼내서 작업하자 -> 최소한의 락
	{
		WRITE_LOCK;

		while (_items.empty() == false)
		{
			const TimerItem& timerItem = _items.top();
			if (now < timerItem.executeTick)
			{
				break;
			}

			items.push_back(timerItem);
			_items.pop();
		}
	}

	for (TimerItem& item : items)
	{
		// 오너가 아직 살아있으면 push
		if (JobQueueRef owner = item.jobData->owner.lock())
		{
			owner->Push(item.jobData->job, true);
		}

		ObjectPool<JobData>::Push(item.jobData);
	}

	// 끝났으면 풀어준다
	_distributing.store(false);
}

void JobTimer::Clear()
{
	Vector<TimerItem> removed;
	{
		WRITE_LOCK;
		while (_items.empty() == false)
		{
			removed.push_back(_items.top());
			_items.pop();
		}
	}
	for (const TimerItem& item : removed)
	{
		ObjectPool<JobData>::Push(item.jobData);
	}
}

JobTimer::~JobTimer()
{
	// ObjectPool이 소멸되기 전에 Clear를 호출하는 종료 계약을 확인한다.
	CORE_ASSERT(_items.empty());
}

