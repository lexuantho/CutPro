#pragma once
#include "Types.h"
#include <chrono>
#include <unordered_map>
#include <mutex>

namespace cutpro {

/**
 * PlanEngine – lõi tính tỉ lệ bàn cắt
 *
 * Port từ function plan() của CutPro JS (v1.2).
 * Phiên bản hiện tại: thuật toán greedy + local search có kiểm chứng.
 * Bản đầy đủ (beam DP + sinh bộ số lớp có định hướng) sẽ được bổ sung
 * khi có thêm thời gian / yêu cầu chính xác 100% với bản JS.
 */
class PlanEngine {
public:
    PlanEngine() = default;

    // Tính plan cho 1 vector số lượng q (theo size)
    PlanResult plan(const std::vector<int>& q, const PlanParams& P,
                    const std::vector<int>* ref = nullptr,
                    int dl = 0,
                    const PlanResult* rs = nullptr);

    // Kiểm chứng kết quả
    bool verify(const PlanResult& r, const std::vector<int>& q, const PlanParams& P) const;

    // Xóa cache
    void clearCache();

private:
    // Cache đơn giản (key → result)
    std::unordered_map<std::string, PlanResult> cache_;
    std::mutex cacheMutex_;

    std::string makeKey(const std::vector<int>& q, const PlanParams& P) const;

    // Greedy: ưu tiên fill các size lớn trước
    PlanResult greedyPlan(const std::vector<int>& q, const PlanParams& P) const;

    // Local search: thử giảm số bàn / dư
    PlanResult improve(PlanResult base, const std::vector<int>& q, const PlanParams& P) const;

    // Tính bounds lo/hi cho từng size
    void computeBounds(const std::vector<int>& q, const PlanParams& P,
                       std::vector<int>& lo, std::vector<int>& hi) const;
};

} // namespace cutpro
