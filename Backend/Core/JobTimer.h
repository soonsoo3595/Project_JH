#pragma once
#include "Core/Container.h"
#include "Core/Lock.h"

struct JobData
{
	JobData(std::weak_ptr<JobQueue> owner, JobRef job) : owner(owner), job(job) {}

	std::weak_ptr<JobQueue> owner;
	JobRef job;
};

struct TimerItem
{
	TimerItem(uint64 executeTick, JobData* jobData) : executeTick(executeTick), jobData(jobData) {}

	bool operator<(const TimerItem& other) const 
	{ 
		return executeTick > other.executeTick; 
	}

	uint64 executeTick;
	JobData* jobData;
};

class JobTimer
{
public:
	~JobTimer();
	void Reserve(uint64 tickAfter, std::weak_ptr<JobQueue> owner, JobRef job);
	void Distribute(uint64 now);

	// 워커 합류 후 모든 예약 작업을 반납한다. 종료 전에 명시적으로 호출한다.
	void Clear();

private:
	USE_LOCK;
	PriorityQueue<TimerItem> _items;
	Atomic<bool> _distributing{ false }; // 다시 배치를 하고 있는지 (한 번에 한 명만 일감 배분을 맡겠다)
};

