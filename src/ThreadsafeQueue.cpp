#include "ThreadsafeQueue.h"

//template<typename T>
//void ThreadsafeQueue<T>::push(T toPush) {
//	const std::lock_guard guard{ this->mMutex };
//	this->mData.push(toPush);
//}
//
//template<typename T>
//void ThreadsafeQueue<T>::push(T&& toPush) {
//	const std::lock_guard guard{ this->mMutex };
//	this->mData.push(toPush);
//}
//
//template<typename T>
//T& ThreadsafeQueue<T>::pop() {
//	T toReturn{ std::move(this->mData.front()) }; // Explicitly only supports move semantics
//	this->mData.pop();
//	return toReturn;
//}

