#include <factory.hpp>
#include <windows_memory.hpp>
#include <windows_scheduler.hpp>
#include <memory>

using namespace std;

namespace os_simulator {

shared_ptr<IScheduler> createScheduler() {
  return make_shared<WindowsScheduler>();
}

shared_ptr<IMemoryManager> createMemoryManager() {
  return make_shared<WindowsMemoryManager>();
}

}  // namespace os_simulator