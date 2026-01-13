#pragma once

#include <future>
#include <queue>
#include <thread>
#include <vector>
#include <mutex>
#include <condition_variable>

template<typename Fn, typename T>
class ThreadPool {
public:
    ThreadPool(size_t thread_cnt = 7) : active(true) {
        for (size_t i = 0; i < thread_cnt; i++) {
            threads.push_back(spawn_thread());
        }
    }

    ~ThreadPool() {
        stop();
        wait_threads();
    }

    std::future<T> dispatch_task(Fn&& f) {
        std::promise<T> promise;
        std::future<T> future = promise.get_future();

        task_q_mtx.lock();
        if (active) {
            task_q.emplace(std::move(promise), f);
            task_q_mtx.unlock();

            task_q_cv.notify_one();;
        }
        else {
            task_q_mtx.unlock();
            promise.set_exception(std::make_exception_ptr(std::invalid_argument("task queue isn't active")));
        }

        return future;
    }

private:
    class Task {
    public:
        std::promise<T> promise;
        Fn fn;

        Task(std::promise<T>&& promise, Fn fn) : promise(std::move(promise)), fn(fn) {}
    };

    std::atomic<bool> active;
    std::vector<std::thread> threads;

    std::mutex task_q_mtx;
    std::condition_variable task_q_cv;
    std::queue<Task> task_q;

    std::thread spawn_thread(void) {
        std::thread t(&ThreadPool::thread_routine, this);
        return t;
    }

    void thread_routine(void) {
        while (true) {
            std::unique_lock<std::mutex> lock(task_q_mtx);

            task_q_cv.wait(lock, [this] { return !active || !task_q.empty(); });

            if (!active && task_q.empty()) {
                return;
            }

            Task task = std::move(task_q.front());
            task_q.pop();

            lock.unlock();

            try {
                task.promise.set_value(task.fn());
            }
            catch (const std::exception& e) {
                task.promise.set_exception(std::make_exception_ptr(e));
            }
        }
    }

    void stop(void) {
        task_q_mtx.lock();
        active = false;
        task_q_mtx.unlock();
        task_q_cv.notify_all();
    }

    void wait_threads(void) {
        for (auto& t: threads) {
            if (t.joinable()) {
                t.join();
            }
        }
    }
};
