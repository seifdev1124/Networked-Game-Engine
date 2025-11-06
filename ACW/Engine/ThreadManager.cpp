#include "ThreadManager.h"
#include <iostream>
#include <windows.h>

ThreadManager::ThreadManager()
{

}

ThreadManager& ThreadManager::GetInstance() {
    static ThreadManager instance;
    return instance;
}

ThreadManager::~ThreadManager() {
    JoinAll();
}

void ThreadManager::AddTask(const std::function<void()>& task, DWORD_PTR threadAffinityMask)
{
    /*threads.emplace_back([task, processorAffinity]()
        {
            if (processorAffinity >= 0)
            {
                DWORD_PTR mask = 1ULL << processorAffinity;
                SetThreadAffinityMask(GetCurrentThread(), mask);
            }
    task();
        });*/

    threads.emplace_back([task, threadAffinityMask]() {
        // Set processor affinity for the thread
        DWORD_PTR previousAffinityMask = SetThreadAffinityMask(GetCurrentThread(), threadAffinityMask);
    if (previousAffinityMask == 0)
    {
        OutputDebugStringA("wrong");
        // Failed to set processor affinity, handle the error
    }

    // Execute the task
    task();

    // Restore the previous affinity mask
    SetThreadAffinityMask(GetCurrentThread(), previousAffinityMask);
        });
}

void ThreadManager::Start() {
    for (auto& thread : threads) {
        thread.join();
    }
}

void ThreadManager::JoinAll() {
    for (auto& thread : threads) {
        if (thread.joinable()) {
            thread.join();
        }
    }
}
