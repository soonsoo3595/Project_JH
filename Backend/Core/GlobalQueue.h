#pragma once
#include "Core/LockQueue.h"

class GlobalQueue
{
public:
	GlobalQueue() = default;
	~GlobalQueue() = default;

	void Push(JobQueueRef jobQueue);
	JobQueueRef Pop();

	// 워커 합류 후 호출한다. 남은 큐를 실행하지 않고 참조를 해제한다.
	void Clear();

private:
	LockQueue<JobQueueRef> _jobQueues;
};

