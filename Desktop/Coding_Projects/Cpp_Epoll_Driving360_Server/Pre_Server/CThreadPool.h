#pragma once
#include <pthread.h>
#include <list>
#include <queue>
#include <iostream>
#include "BaseTask.h"
#include <algorithm>
using namespace std;
// 按照当前CPU的性能确定 一半和两倍
#define MIN_THREAD_NUM 10
#define MAX_THREAD_NUM 40

class CThreadPool	//已完善，带自动扩容、自动缩容操作
{
public:
	CThreadPool(const int num = MIN_THREAD_NUM);	//num：线程默认值
	~CThreadPool();

	// 对lock、unlock、wait、wakeup做单独封装，但其实也可以不封装，可以直接pthread_mutex_lock
	// 对应线程互斥量操作函数
	void lock();
	void unlock();

	// 对应写线程条件变量操作函数
	void wait();
	void wakeup();


	// 添加任务函数
	void pushTask(BaseTask* task);
	// 从任务队列取任务函数
	BaseTask* popTask();
	// 判断队列是否为空
	bool queueIsEmpty();

	// 从忙碌链表移动到空闲链表
	void movToIdle(pthread_t id);
	// 从空闲链表移动到忙碌链表
	void moveTobusy(pthread_t id);

	// 线程的执行函数，静态
	static void* thread_function(void* arg);

private:
	int threadMinNum;  // 线程的最小数量
	int threadMaxNum;  // 线程的最大数量
	int threadCurNum;	// 当前线程数量
	void createThread();	// 内部创建一个工作线程
	queue<BaseTask*> taskQueue; // 任务队列 —— 是一种公共资源，需要设置锁
	list<pthread_t> idleList; // 空闲线程链表
	list<pthread_t> busyList; // 忙碌线程链表
	pthread_mutex_t mutext; // 线程互斥量 作用为了解决线程的同步问题
	pthread_cond_t cond; // 线程条件变量  作用是为了让线程出现阻塞等待 或 唤醒
};

