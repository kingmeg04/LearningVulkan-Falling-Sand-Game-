#pragma once

#include <functional>
#include <vector>

namespace zzpp {
namespace vk {

    class DeletionQueue {
    public:
        void push(std::function<void()> fn);       // queue a destroy lambda
        void flush();                              // run all in reverse order, then clear
        bool empty() const { return fns_.empty(); }
        std::size_t size() const { return fns_.size(); }
    private:
        std::vector<std::function<void()>> fns_;
    };

} // vk
} // zzpp
