#pragma once

#include <vector>
#include <unordered_map>
#include <memory>
#include <string>

#include "constants.hpp"
#include "memory.hpp"
#include "task.hpp"

namespace os_simulator {

struct WindowsPageNode {
    uint64_t vpn;
    bool isReferenced{true};
    bool isDirty{false};

    WindowsPageNode(uint64_t v, bool d) : vpn(v), isDirty(d) {}
};

struct LocalWindowsMemoryState {
    std::vector<std::shared_ptr<WindowsPageNode>> workingSet;
    
    std::unordered_map<uint64_t, std::shared_ptr<WindowsPageNode>> pageMap;

    size_t mHandIndex{0};

    uint32_t currentFramesUsed{0};
};

class WindowsMemoryManager : public IMemoryManager {
public:
    explicit WindowsMemoryManager()
        : mGlobalFramesUsed(0), mGlobalFrameLimit(PHYSICAL_FRAME_COUNT) {}

    std::string getAlgorithmName() const override { return "Windows Working Set (Clock)"; }

    void initializeTaskMemory(Task *pTask) override;

    [[nodiscard]] MemoryAccessStatus accessMemory(
        Task *pTask, const MemoryPageAccess &rMemoryPageAccess) override;

    bool handlePageFault(Task *pTask,
                         const MemoryPageAccess &rMemoryPageAccess) override;

    void cleanupTaskMemory(Task *task) override;

    bool needsOsAction() override;

    void performOsAction() override;

    [[nodiscard]] uint64_t getOsActionDelay() override {
        return 500; 
    }

private:
    uint32_t mGlobalFramesUsed;
    uint32_t mGlobalFrameLimit;

    std::unordered_map<uint16_t, LocalWindowsMemoryState> mTaskMemoryStates;

    bool evictClock(LocalWindowsMemoryState& rState);
};

}  // namespace os_simulator