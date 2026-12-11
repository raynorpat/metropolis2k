#pragma once

#include <array>

namespace sc2k::sim::detail {
struct TilePoint { int x, y; };

// Fixed native FIFO shared by power/water:511 pending entries in512 slots.
// Callers check Empty before Pop. A full Push drops the oldest pending point.
class TraversalQueue
{
public:
    void Reset(TilePoint root) { head_ = tail_ = 0; Push(root); }
    bool Empty() const { return head_ == tail_; }
    void Push(TilePoint point)
    {
        cells_[tail_] = point;
        tail_ = (tail_ + 1) & 511;
        if (tail_ == head_) head_ = (head_ + 1) & 511;
    }
    TilePoint Pop()
    {
        const auto point = cells_[head_];
        head_ = (head_ + 1) & 511;
        return point;
    }
    // Native0040F366/0040F39B path-stack operations. Callers retain their own
    // depth: Back can read the known root slot after ring eviction makes Empty
    // true. Never use these before a corresponding initialized path push.
    TilePoint PopBack()
    {
        tail_=(tail_-1)&511;
        return cells_[tail_];
    }
    TilePoint Back() const { return cells_[(tail_-1)&511]; }
private:
    std::array<TilePoint, 512> cells_{};
    unsigned head_ = 0, tail_ = 0;
};
} // namespace sc2k::sim::detail
