#pragma once
#include <iostream>
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>


class ThreadPool {
public:
	ThreadPool(int threadsNum = 5);
	template<class F, class... Args>
	auto enqueue(F&& f, Args&&... args)
		->std::future<typename std::result_of<F(Args...)>::type>;
	~ThreadPool();

private:
	// 需要保持并发执行的任务数量
	std::vector< std::thread > workers;
	// 任务队列
	std::queue< std::function<void()> > tasks;
	// 同步
	std::mutex queue_mutex;
	std::condition_variable condition;
	bool stop;
};
// 构造函数
inline ThreadPool::ThreadPool(int threadsNum)
	: stop(false)
{
	for (int i = 0; i < threadsNum; ++i)
		workers.emplace_back(
			[this]
	{
		for (;;)
		{
			std::function<void()> task;

			{
				std::unique_lock<std::mutex> lock(this->queue_mutex);
				this->condition.wait(lock,
					[this] { return this->stop || !this->tasks.empty(); });
				if (this->stop && this->tasks.empty())
					return;
				task = std::move(this->tasks.front());
				this->tasks.pop();
			}

			task();
		}
	}
	);
}

template<class F, class... Args>
auto ThreadPool::enqueue(F&& f, Args&&... args)
-> std::future<typename std::result_of<F(Args...)>::type> {
	using return_type = typename std::result_of<F(Args...)>::type;

	auto task = std::make_shared<std::packaged_task<return_type()>>(
		std::bind(std::forward<F>(f), std::forward<Args>(args)...)
		);

	std::future<return_type> future = task->get_future();

	{
		std::unique_lock<std::mutex> lock(queue_mutex);

		if (stop)
			throw std::runtime_error("enqueue on stopped ThreadPool");

		tasks.emplace([task]() { (*task)(); });
	}
	condition.notify_one();
	return future;
}


// 析构函数
inline ThreadPool::~ThreadPool()
{
	{
		std::unique_lock<std::mutex> lock(queue_mutex);
		stop = true;
	}
	condition.notify_all();
	for (std::thread &worker : workers)
		worker.join();
}

//
//class ThreadPool {
//public:
//	ThreadPool(int threadsNum = 5);
//	template<class F, class... Args>
//	std::future<typename std::result_of<F(Args...)>::type> enqueue(F&& f, Args&&... args);
//	~ThreadPool();
//
//
//
//private:
//	std::vector<std::thread> workers;
//	std::queue<std::function<void()>> tasks;
//
//	std::mutex queue_mutex;
//	std::condition_variable condition;
//	bool stop;
//
//};


//class ThreadPool {
//public:
//	ThreadPool(int threadsNum=5);
//	template<class F, class... Args>
//	auto enqueue(F&& f, Args&&... args)
//		->std::future<typename std::result_of<F(Args...)>::type>;
//	~ThreadPool();
//
//private:
//	// 需要保持并发执行的任务数量
//	std::vector< std::thread > workers;
//	// 任务队列
//	std::queue< std::function<void()> > tasks;
//	// 同步
//	std::mutex queue_mutex;
//	std::condition_variable condition;
//	bool stop;
//};
