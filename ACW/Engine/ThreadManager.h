#pragma once
#include <thread>
#include <vector>
#include <functional>
#include <iostream>
#include <basetsd.h>

class ThreadManager {
public:
    ThreadManager();
    ~ThreadManager();

    static ThreadManager& GetInstance();
    void AddTask(const std::function<void()>& task, DWORD_PTR threadAffinityMask);
    void Start();
    void JoinAll();

private:
    std::vector<std::thread> threads;
};
