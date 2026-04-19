#pragma once

#include <algorithm>
#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "constants.hpp"
#include "scheduler.hpp"

namespace os_simulator {

struct WindowsTaskNode {
    std::unique_ptr<Task> task;
    uint8_t basePriority;
    uint8_t currentPriority;
    uint64_t quantumLeft;
    bool inRunQueue{false};

    explicit WindowsTaskNode(std::unique_ptr<Task> t) : task(std::move(t)) {
        basePriority = static_cast<uint8_t>(15 - (std::max<uint8_t>(1, std::min<uint8_t>(10, task->getPriority())) * 1.5));
        currentPriority = basePriority;
        quantumLeft = WINDOWS_DEFAULT_QUANTUM;
    }
};

class WindowsScheduler : public IScheduler {
public:
    ~WindowsScheduler() override = default;

    [[nodiscard]] std::string getAlgorithmName() const override {
        return "Windows Priority-based MLFQ";
    }

    void addTask(std::unique_ptr<Task> task) override;
    void wakeTask(Task* task) override;
    [[nodiscard]] Task* getNextTask() override;
    [[nodiscard]] uint64_t calculateTimeSlice(Task* task) const override;
    void onTaskExecuted(Task* task, uint64_t elapsedTicks) override;
    void removeTask(uint16_t taskId) override;
    [[nodiscard]] bool canPreempt(Task* pRunningTask, Task* pNewTask) const override;
    Task* getTask(uint16_t taskId) override;
    [[nodiscard]] bool runQueueEmpty();
    [[nodiscard]] bool empty() override { return runQueueEmpty(); }

private:
    std::deque<std::shared_ptr<WindowsTaskNode>> mMultiLevelQueues[32];

    std::unordered_map<uint16_t, std::shared_ptr<WindowsTaskNode>> mNodeMap;

    [[nodiscard]] std::shared_ptr<WindowsTaskNode> findNode(const uint16_t taskId) const;
};

} // namespace os_simulator