#include "CThreadPool.h"

CThreadPool::CThreadPool(const int num)
{
	this->threadCurNum = 0;
	if (num > 0 && num * 4 <= MAX_THREAD_NUM)
	{
		this->threadMinNum = num;
		this->threadMaxNum = num * 4;
	}
	else
	{
		this->threadMinNum = MIN_THREAD_NUM;
		this->threadMaxNum = MAX_THREAD_NUM;
	}


	// 互斥量初始化
	pthread_mutex_init(&this->mutext, NULL);
	// 条件变量初始化
	pthread_cond_init(&this->cond, NULL);

	// 初始化时，创建最小数量的线程
	for (int i = 0; i < this->threadMinNum; i++)
	{
		createThread();
	}
}


CThreadPool::~CThreadPool()
{
}

void CThreadPool::createThread()
{
	pthread_t id;
	//创建一个新线程，从 thread_function 这个函数开始执行，并且把当前线程池对象的指针 this 传给它，这样新线程就知道要操作哪一个 CThreadPool
	/*
		int pthread_create(
			pthread_t* thread,              // [out] 新线程的ID
			const pthread_attr_t* attr,     // 线程属性（栈大小、是否分离等），一般用NULL默认
			void* (*start_routine)(void*),  // 线程入口函数
			void* arg                       // 传给入口函数的参数
		);
	*/
	pthread_create(&id, NULL, thread_function, this);

	// 创建线程后，把线程加到空闲链表，并增加线程计数
	pthread_mutex_lock(&this->mutext);
	this->idleList.push_back(id);
	this->threadCurNum++;
	pthread_mutex_unlock(&this->mutext);
}

void CThreadPool::lock()
{
	pthread_mutex_lock(&this->mutext);
}

void CThreadPool::unlock()
{
	pthread_mutex_unlock(&this->mutext);
}

void CThreadPool::wait()
{
	pthread_cond_wait(&this->cond, &this->mutext);
}

void CThreadPool::wakeup()
{
	pthread_cond_signal(&this->cond);
}

void CThreadPool::pushTask(BaseTask* task)
{
	// 先加锁，保护任务队列和空闲列表、线程计数
	this->lock();

	// 把任务放进任务队列
	this->taskQueue.push(task);

	bool needCreate = false;

	// 如果现在没有空闲线程，并且还没有达到最大线程数，则考虑扩容
	if (this->idleList.empty() && this->threadCurNum < this->threadMaxNum)
	{
		needCreate = true;
	}

	this->unlock();	//解锁
	// 创建新线程不能拿着锁，否则 createThread 里也要用锁，会死锁

	if (needCreate)
	{
		this->createThread();
		cout << "\t ========== [扩容] 触发线程扩容 ========== " << endl;
	}

	// 不论是否创建新线程，都唤醒一条处于阻塞状态线程，准备开始工作
	this->wakeup();
}


BaseTask* CThreadPool::popTask()
{
	// 从队头取任务
	BaseTask* task = this->taskQueue.front();
	// 从队头删除任务
	this->taskQueue.pop();
	return task;
}

bool CThreadPool::queueIsEmpty()
{
	return this->taskQueue.empty();
}

void CThreadPool::movToIdle(pthread_t id)
{
	auto iter = find(this->busyList.begin(), this->busyList.end(), id);
	if (iter != this->busyList.end())
	{
		pthread_t tmp = *iter;       // 先把值拷出来缓存
		this->busyList.erase(iter);  // 再删掉节点
		this->idleList.push_back(tmp);	// 然后用缓存的值
	}
}


void CThreadPool::moveTobusy(pthread_t id)
{
	auto iter = find(this->idleList.begin(), this->idleList.end(), id);
	if (iter != this->idleList.end())
	{
		pthread_t tmp = *iter;	// 先把值拷出来缓存
		this->idleList.erase(iter);	// 再删掉节点
		this->busyList.push_back(tmp);	// 然后用缓存的值
	}
}




void* CThreadPool::thread_function(void* arg)
{
	CThreadPool* pool = (CThreadPool*)arg;

	// 线程获取自己线程的ID号
	pthread_t id = pthread_self();
	// 在线程逻辑执行后，系统会释放当前线程资源
	pthread_detach(id);

	while (1)
	{
		// 线程池一开始所有线程处于阻塞，先上锁，lock使得其它的线程进不来
		pool->lock();
		while (pool->queueIsEmpty())
		{
			pool->wait();			
		}
		cout << "线程工作前 任务数: " << pool->taskQueue.size() << endl;
		cout << "线程工作前 空闲链表线程数: " << pool->idleList.size() << endl;
		cout << "线程工作前 忙碌链表线程数: " << pool->busyList.size() << endl;
		cout << "[状态改变] 即将尝试把该线程从 [空闲]链表 移动到 [忙碌]链表" << endl;
		cout << "--------------------------------------------" << endl;

		// 线程从空闲链表移动到忙碌链表
		pool->moveTobusy(id);
		// 从队列取任务
		BaseTask* task = pool->popTask();
		pool->unlock();

		// 多线程进行任务处理操作，绝对不能加锁
		task->work();

		pool->lock();
		// 线程从忙碌链表到空闲链表
		pool->movToIdle(id);
		
		// 如果当前线程总数大于最小线程数，并且任务队列为空，则考虑退出
		bool needExit = false;
		if (pool->threadCurNum > pool->threadMinNum && pool->queueIsEmpty())
		{
			// 从空闲链表中把自己删掉，并减少线程计数
			list<pthread_t>::iterator iter;
			iter = find(pool->idleList.begin(), pool->idleList.end(), id);
			if (iter != pool->idleList.end())
			{
				pool->idleList.erase(iter);
				pool->threadCurNum--;
				needExit = true;
			}
		}

		cout << "\t线程工作后 任务数: " << pool->taskQueue.size() << endl;
		cout << "\t线程工作后 空闲链表线程数: " << pool->idleList.size() << endl;
		cout << "\t线程工作后 忙碌链表线程数: " << pool->busyList.size() << endl;
		cout << "--------------------------------------------" << endl;

		pool->unlock();

		// 如果判断需要退出（当前线程总数大于最小线程数），就 break 结束线程函数
		if (needExit)
		{
			cout << "\t[break] 线程 " << id << " 退出，当前线程总数: " << pool->threadCurNum << endl;
			break;
		}
	}

	return nullptr;
}
