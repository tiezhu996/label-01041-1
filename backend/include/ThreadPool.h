/**
 * @file ThreadPool.h
 * @brief 线程池类定义
 * @author Football League Manager
 * @date 2026
 * 
 * 实现一个通用的线程池，用于处理并发HTTP请求。
 * 支持动态任务队列和优雅关闭。
 */

#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>
#include <atomic>
#include <stdexcept>

/**
 * @class ThreadPool
 * @brief 线程池类，管理工作线程并执行异步任务
 * 
 * 使用示例：
 * @code
 * ThreadPool pool(4);  // 创建4个工作线程
 * 
 * // 提交任务
 * auto result = pool.enqueue([](int x) { return x * 2; }, 21);
 * std::cout << result.get() << std::endl;  // 输出42
 * 
 * // 线程池析构时会自动等待所有任务完成
 * @endcode
 */
class ThreadPool {
public:
    /**
     * @brief 构造函数，创建指定数量的工作线程
     * @param numThreads 工作线程数量，默认为CPU核心数
     */
    explicit ThreadPool(size_t numThreads = std::thread::hardware_concurrency());
    
    /**
     * @brief 析构函数，停止所有线程并等待任务完成
     */
    ~ThreadPool();
    
    /**
     * @brief 向线程池提交任务
     * @tparam F 任务函数类型
     * @tparam Args 任务参数类型
     * @param f 任务函数
     * @param args 任务参数
     * @return std::future 任务结果的future对象
     * 
     * 使用示例：
     * @code
     * auto future = pool.enqueue([](int a, int b) { return a + b; }, 1, 2);
     * int result = future.get();  // result = 3
     * @endcode
     */
    template<class F, class... Args>
    auto enqueue(F&& f, Args&&... args) 
        -> std::future<typename std::invoke_result<F, Args...>::type>;
    
    /**
     * @brief 获取当前等待队列中的任务数量
     * @return 等待中的任务数量
     */
    size_t getQueueSize() const;
    
    /**
     * @brief 获取工作线程数量
     * @return 线程数量
     */
    size_t getThreadCount() const { return m_workers.size(); }
    
    /**
     * @brief 检查线程池是否正在运行
     * @return true表示正在运行
     */
    bool isRunning() const { return !m_stop; }

    // 禁止拷贝和移动
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ThreadPool(ThreadPool&&) = delete;
    ThreadPool& operator=(ThreadPool&&) = delete;

private:
    std::vector<std::thread> m_workers;           ///< 工作线程列表
    std::queue<std::function<void()>> m_tasks;    ///< 任务队列
    
    mutable std::mutex m_queueMutex;              ///< 队列互斥锁
    std::condition_variable m_condition;           ///< 条件变量
    std::atomic<bool> m_stop;                      ///< 停止标志
};

// ==================== 模板方法实现 ====================

template<class F, class... Args>
auto ThreadPool::enqueue(F&& f, Args&&... args) 
    -> std::future<typename std::invoke_result<F, Args...>::type>
{
    using return_type = typename std::invoke_result<F, Args...>::type;
    
    auto task = std::make_shared<std::packaged_task<return_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );
    
    std::future<return_type> result = task->get_future();
    
    {
        std::unique_lock<std::mutex> lock(m_queueMutex);
        
        // 不允许在停止后添加任务
        if (m_stop) {
            throw std::runtime_error("enqueue on stopped ThreadPool");
        }
        
        m_tasks.emplace([task]() { (*task)(); });
    }
    
    m_condition.notify_one();
    return result;
}

#endif // THREADPOOL_H
