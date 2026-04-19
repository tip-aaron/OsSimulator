#include <windows_scheduler.hpp>
#include <constants.hpp>
#include <algorithm>
#include <iostream>

using namespace std;
using namespace os_simulator;

[[nodiscard]] shared_ptr<WindowsTaskNode> WindowsScheduler::findNode(const uint16_t taskId) const {
    auto it = mNodeMap.find(taskId);
    return (it != mNodeMap.end()) ? it->second : nullptr;
}

void WindowsScheduler::addTask(unique_ptr<Task> pTask) {
    auto taskId = pTask->getId();
    auto node = make_shared<WindowsTaskNode>(std::move(pTask));
    
    node->currentPriority = node->basePriority;
    node->quantumLeft = WINDOWS_DEFAULT_QUANTUM;
    
    mNodeMap.emplace(taskId, node);
}

void WindowsScheduler::wakeTask(Task* pTask) {
    shared_ptr<WindowsTaskNode> pNode = findNode(pTask->getId());

    if (!pNode) [[unlikely]] {
        throw std::runtime_error("Attempted to wake a Windows task that doesn't exist.");
    }

    if (pTask->getState() != TaskState::NEW) {
        uint8_t boost = static_cast<uint8_t>(WINDOWS_IO_BOOST);
        uint8_t max_p = static_cast<uint8_t>(WINDOWS_MAX_PRIORITY);

        pNode->currentPriority = std::min<uint8_t>(pNode->currentPriority + boost, max_p);
    }

    if (!pNode->inRunQueue) {
        mMultiLevelQueues[pNode->currentPriority].push_back(pNode);
        pNode->inRunQueue = true;
    }
}

bool WindowsScheduler::runQueueEmpty() {
    for (int i = WINDOWS_MAX_PRIORITY; i >= 0; --i) {
        if (!mMultiLevelQueues[i].empty()) return false;
    }
    return true;
}

Task* WindowsScheduler::getTask(uint16_t taskId) {
    auto it = mNodeMap.find(taskId);
    return it == mNodeMap.end() ? nullptr : it->second->task.get();
}

[[nodiscard]] Task* WindowsScheduler::getNextTask() {
    for (int i = WINDOWS_MAX_PRIORITY; i >= 0; --i) {
        if (!mMultiLevelQueues[i].empty()) {
            shared_ptr<WindowsTaskNode> pNextNode = mMultiLevelQueues[i].front();
            mMultiLevelQueues[i].pop_front();
            
            pNextNode->inRunQueue = false;
            return pNextNode->task.get();
        }
    }
    return nullptr;
}

[[nodiscard]] uint64_t WindowsScheduler::calculateTimeSlice(Task* pTask) const {
    shared_ptr<WindowsTaskNode> pNode = findNode(pTask->getId());
    if (!pNode) return WINDOWS_MIN_QUANTUM;

    return pNode->quantumLeft;
}

void WindowsScheduler::onTaskExecuted(Task* pTask, uint64_t elapsedTicks) {
    shared_ptr<WindowsTaskNode> pNode = findNode(pTask->getId());
    if (!pNode) return;

    if (elapsedTicks >= pNode->quantumLeft) {
        pNode->quantumLeft = 0;
    } else {
        pNode->quantumLeft -= elapsedTicks;
    }

    TaskState state = pTask->getState();

    if (pNode->quantumLeft == 0) {
        if (pNode->currentPriority > pNode->basePriority) {
            pNode->currentPriority--;
        }
        pNode->quantumLeft = WINDOWS_DEFAULT_QUANTUM;
    }

    if (state == TaskState::READY || state == TaskState::RUNNING) {
        if (!pNode->inRunQueue) {
            mMultiLevelQueues[pNode->currentPriority].push_back(pNode);
            pNode->inRunQueue = true;
        }
    }
}

[[nodiscard]] bool WindowsScheduler::canPreempt(Task* pRunningTask, Task* pNewTask) const {
    if (!pRunningTask || !pNewTask) return false;

    auto pRunningNode = findNode(pRunningTask->getId());
    auto pNewNode = findNode(pNewTask->getId());

    if (!pRunningNode || !pNewNode) return false;

    return pNewNode->currentPriority > pRunningNode->currentPriority;
}

void WindowsScheduler::removeTask(uint16_t taskId) {
    auto it = mNodeMap.find(taskId);
    if (it != mNodeMap.end()) {
        shared_ptr<WindowsTaskNode> pNode = it->second;

        if (pNode->inRunQueue) {
            auto& queue = mMultiLevelQueues[pNode->currentPriority];
            queue.erase(std::remove(queue.begin(), queue.end(), pNode), queue.end());
            pNode->inRunQueue = false;
        }
        mNodeMap.erase(it);
    }
}