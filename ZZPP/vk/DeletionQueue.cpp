#include "DeletionQueue.h"

namespace zzpp {
namespace vk {
    void DeletionQueue::push(std::function<void()> fn) {
        fns_.push_back(std::move(fn));
    }

    void DeletionQueue::flush() {
        // Swap into a local first: a destroy lambda that pushes onto this queue
        // would otherwise invalidate the container while we iterate it.
        std::vector<std::function<void()>> pending;
        pending.swap(fns_);

        for (auto it = pending.rbegin(); it != pending.rend(); ++it)
            (*it)();    // invokes destroy()
    }
} // vk
} // zzpp