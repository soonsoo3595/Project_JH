#pragma once
#include "Core/Job.h"
#include "Core/LockQueue.h"
#include "Core/JobTimer.h"
#include "Core/ObjectPool.h"
#include "Core/CoreGlobal.h"

class JobQueue : public std::enable_shared_from_this<JobQueue>
{
public:
	virtual ~JobQueue() = default;

	void DoAsync(CallbackType callback)
	{
		Push(ObjectPool<Job>::MakeShared(callback));
	}

	template<typename T, typename Ret, typename... Params, typename... Args>
	void DoAsync(Ret(T::* method)(Params...), Args&&... args)
	{
		std::shared_ptr<T> owner = std::static_pointer_cast<T>(shared_from_this());
		Push(ObjectPool<Job>::MakeShared(owner, method, std::forward<Args>(args)...));
	}

	void DoTimer(uint64 tickAfter, CallbackType callback)
	{
		GJobTimer->Reserve(tickAfter, shared_from_this(), ObjectPool<Job>::MakeShared(callback));
	}

	template<typename T, typename Ret, typename... Params, typename... Args>
	void DoTimer(uint64 tickAfter, Ret(T::* method)(Params...), Args&&... args)
	{
		std::shared_ptr<T> owner = std::static_pointer_cast<T>(shared_from_this());
		GJobTimer->Reserve(tickAfter, shared_from_this(),
			ObjectPool<Job>::MakeShared(owner, method, std::forward<Args>(args)...));
	}

public:
	// Push/Execute가 중단되고 GlobalQueue 참조를 정리한 뒤 호출한다.
	void ClearJobs();
	void Push(JobRef job, bool pushOnly = false);

public:
	// 예약된 실행자가 호출한다. 같은 큐를 직접 동시에 실행하지 않는다.
	void Execute();

protected:
	LockQueue<JobRef> _jobs;
	Atomic<int32> _jobCount{ 0 };
};

