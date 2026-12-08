#pragma once
#include "Core/Types.h"
#include "Core/CoreMacro.h"
#include <functional>
#include <utility>

using CallbackType = std::function<void()>;

class Job
{
public:
	explicit Job(CallbackType callback) : _callback(callback)
	{
		CORE_ASSERT(static_cast<bool>(_callback));
	}

	// C++11 std::bind로 소유자와 인자를 값으로 보관한다.
	template<typename T, typename Ret, typename... Params, typename... Args>
	Job(std::shared_ptr<T> owner, Ret(T::* method)(Params...), Args&&... args)
		: _callback(std::bind(method, owner, std::forward<Args>(args)...))
	{
	}

	void Execute() { _callback(); }

private:
	CallbackType _callback;
};

