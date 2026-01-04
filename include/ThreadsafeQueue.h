#pragma once
#include<queue>
#include <mutex>

template<typename T>
class ThreadsafeQueue {
public:	
	void push(T toPush);
	void push(T&& toPush);
	bool empty() const { return this->mData.empty(); };
	T pop();

private:
	std::queue<T> mData;
	std::mutex mMutex;
};

template<typename T>
void ThreadsafeQueue<T>::push(T toPush) {
	const std::lock_guard guard{ this->mMutex };
	this->mData.push(toPush);
}

template<typename T>
void ThreadsafeQueue<T>::push(T&& toPush) {
	const std::lock_guard guard{ this->mMutex };
	this->mData.push(toPush);
}

template<typename T>
T ThreadsafeQueue<T>::pop() {
	const std::lock_guard guard{ this->mMutex };
	T toReturn{ this->mData.front() }; // Explicitly only supports move semantics
	this->mData.pop();
	return toReturn;
}