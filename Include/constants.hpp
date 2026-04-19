#pragma once

#include <cstdint>

namespace os_simulator {
constexpr uint8_t MIN_PRIORITY = 1;
constexpr uint8_t MAX_PRIORITY = 10;
constexpr uint64_t USER_CPU_HERTZ = 100;

constexpr uint32_t PAGE_SIZE_BYTES = 4096;
constexpr uint32_t PHYSICAL_FRAME_COUNT = 1024;
constexpr uint64_t VIRTUAL_ADDRESS_SPACE = 1ULL << 32;

constexpr uint32_t BACKING_STORE_READ_LATENCY_MS = 10;
constexpr uint32_t BACKING_STORE_WRITE_LATENCY_MS = 40;
constexpr uint64_t CONTEXT_SWITCH_COST_MS = 2;

// Linux Constants
constexpr uint64_t LINUX_MIN_GRANULARITY_MS = 10;
constexpr uint64_t LINUX_TARGET_LATENCY_MS = 20;
constexpr uint64_t LINUX_DELTA_EXEC_NS = 1'000'000;
constexpr uint8_t LINUX_MGLRU_MAX_GENERATIONS = 4;
constexpr float LINUX_MGLRU_PROACTIVE_AGING_WATERMARK = 0.80f;
constexpr uint64_t LINUX_MGLRU_AGING_SWEEP_INTERVAL_MS = 500;
constexpr uint64_t LINUX_MGLRU_DAEMON_WAKEUP_LATENCY_MS = 50;

// Windows Constants
constexpr uint8_t WINDOWS_MAX_PRIORITY = 31;
constexpr uint8_t WINDOWS_IO_BOOST = 2;
constexpr uint64_t WINDOWS_DEFAULT_QUANTUM = 30;
constexpr uint64_t WINDOWS_MIN_QUANTUM = 10;

constexpr uint32_t WINDOWS_WS_MIN_PAGES = 16;
constexpr uint32_t WINDOWS_WS_MAX_PAGES = 64;
constexpr uint64_t WINDOWS_WS_TRIM_INTERVAL_MS = 500;

}  // namespace os_simulator