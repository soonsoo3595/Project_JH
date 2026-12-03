#include "Core/GlobalQueue.h"
#include "Core/CoreMacro.h"

void GlobalQueue::Push(JobQueueRef jobQueue)
{
	CORE_ASSERT(jobQueue != nullptr);
	_jobQueues.Push(jobQueue);
}

JobQueueRef GlobalQueue::Pop()
{
	return _jobQueues.Pop();
}

void GlobalQueue::Clear()
{
	_jobQueues.Clear();
}