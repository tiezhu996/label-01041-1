/**
 * @file ThreadPool.cpp
 * @brief 线程池类实现
 * @author Football League Manager
 * @date 2026
 */

#include "../include/ThreadPool.h"
#include <iostream>

ThreadPool::ThreadPool(size_t numThreads) : m_stop(false) {
    // 确保至少有一个线程
    if (numThreads == 0) {
        numThreads = 1;
    }
    
    // 创建工作线程
    for (size_t i = 0; i < numThreads; ++i) {
        m_workers.emplace_back([this] {
            while (true) {
                std::function<void()> task;
                
                {
                    std::unique_lock<std::mutex> lock(m_queueMutex);
                    
                    // 等待任务或停止信号
                    m_condition.wait(lock, [this] {
                        return m_stop || !m_tasks.empty();
                    });
                    
                    // 如果收到停止信号且队列为空，退出
                    if (m_stop && m_tasks.empty()) {
                        return;
                    }
                    
                    // 获取任务
                    task = std::move(m_tasks.front());
                    m_tasks.pop();
                }
                
                // 执行任务
                try {
                    task();
                } catch (const std::exception& e) {
                    std::cerr << "ThreadPool task exception: " << e.what() << std::endl;
                } catch (...) {
                    std::cerr << "ThreadPool task unknown exception" << std::endl;
                }
            }
        });
    }
}

ThreadPool::~ThreadPool() {
    {
        std::unique_lock<std::mutex> lock(m_queueMutex);
        m_stop = true;
    }
    
    // 唤醒所有等待的线程
    m_condition.notify_all();
    
    // 等待所有线程完成
    for (std::thread& worker : m_workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

size_t ThreadPool::getQueueSize() const {
    std::unique_lock<std::mutex> lock(m_queueMutex);
    return m_tasks.size();
}
