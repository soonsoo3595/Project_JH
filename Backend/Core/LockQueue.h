#pragma once
#include "Core/Container.h"
#include "Core/Lock.h"

template<typename T>
class LockQueue
{
public:
	void Push(T item)
	{
		WRITE_LOCK;
		_items.push(item);
	}
	T Pop()
	{
		WRITE_LOCK;
		if (_items.empty())
		{
			return T();
		}
		T item = _items.front();
		_items.pop();
		return item;
	}
	void PopAll(OUT Vector<T>& items)
	{
		WRITE_LOCK;
		// Pop을 다시 호출하지 않고 같은 잠금 안에서 꺼낸다.
		while (_items.empty() == false)
		{
			items.push_back(_items.front());
			_items.pop();
		}
	}
	void Clear()
	{
		Queue<T> removed;
		{
			WRITE_LOCK;
			_items.swap(removed);
		}
		// 참조 대상의 소멸은 잠금을 해제한 후 수행한다.
	}
private:
	USE_LOCK;
	Queue<T> _items;
};

