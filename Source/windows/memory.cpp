#include <windows_memory.hpp>
#include <constants.hpp>
#include <iostream>
#include <algorithm>

using namespace std;
using namespace os_simulator;

void WindowsMemoryManager::initializeTaskMemory(Task* pTask) {
    mTaskMemoryStates.emplace(piecewise_construct,
                              forward_as_tuple(pTask->getId()),
                              forward_as_tuple());
}

[[nodiscard]] MemoryAccessStatus WindowsMemoryManager::accessMemory(
    Task* pTask, const MemoryPageAccess& rMemoryPageAccess) {
    
    auto it_state = mTaskMemoryStates.find(pTask->getId());
    if (it_state == mTaskMemoryStates.end()) {
        cerr << "[FATAL] Windows accessMemory called for unknown Task: " << pTask->getId() << endl;
        exit(1);
    }

    auto& rState = it_state->second;
    auto it = rState.pageMap.find(rMemoryPageAccess.vpn);

    if (it != rState.pageMap.end()) {
        it->second->isReferenced = true;
        if (rMemoryPageAccess.type == MemoryPageAccessType::WRITE) {
            it->second->isDirty = true;
        }
        return MemoryAccessStatus::PAGE_HIT;
    }

    return MemoryAccessStatus::PAGE_FAULT;
}

bool WindowsMemoryManager::handlePageFault(
    Task* pTask, const MemoryPageAccess& rMemoryPageAccess) {
    
    auto it_state = mTaskMemoryStates.find(pTask->getId());
    if (it_state == mTaskMemoryStates.end()) return false;

    auto& rState = it_state->second;
    bool dirtyEvictionOccurred = false;

    if (rState.currentFramesUsed >= WINDOWS_WS_MAX_PAGES) {
        dirtyEvictionOccurred = evictClock(rState);
    } else if (mGlobalFramesUsed >= PHYSICAL_FRAME_COUNT) {
        dirtyEvictionOccurred = evictClock(rState);
    }

    auto newNode = make_shared<WindowsPageNode>(
        rMemoryPageAccess.vpn, 
        (rMemoryPageAccess.type == MemoryPageAccessType::WRITE)
    );
    
    rState.workingSet.push_back(newNode);
    rState.pageMap[rMemoryPageAccess.vpn] = newNode;
    rState.currentFramesUsed++;
    mGlobalFramesUsed++;

    return dirtyEvictionOccurred;
}

bool WindowsMemoryManager::evictClock(LocalWindowsMemoryState& rState) {
    if (rState.workingSet.empty()) return false;

    while (true) {
        if (rState.mHandIndex >= rState.workingSet.size()) {
            rState.mHandIndex = 0;
        }

        auto& candidate = rState.workingSet[rState.mHandIndex];

        if (candidate->isReferenced) {
            candidate->isReferenced = false;
            rState.mHandIndex++;
        } else {
            bool wasDirty = candidate->isDirty;
            uint64_t vpnToEvict = candidate->vpn;

            rState.pageMap.erase(vpnToEvict);
            rState.workingSet.erase(rState.workingSet.begin() + rState.mHandIndex);
            
            rState.currentFramesUsed--;
            mGlobalFramesUsed--;

            return wasDirty;
        }
    }
}

void WindowsMemoryManager::cleanupTaskMemory(Task* pTask) {
    auto it = mTaskMemoryStates.find(pTask->getId());
    if (it != mTaskMemoryStates.end()) {
        mGlobalFramesUsed -= it->second.currentFramesUsed;
        mTaskMemoryStates.erase(it);
    }
}

bool WindowsMemoryManager::needsOsAction() {
    return mGlobalFramesUsed > (PHYSICAL_FRAME_COUNT * 0.9);
}

void WindowsMemoryManager::performOsAction() {
    for (auto& [id, state] : mTaskMemoryStates) {
        if (state.currentFramesUsed > WINDOWS_WS_MIN_PAGES) {
            evictClock(state);
        }
    }
}