#pragma once
#include "Types.h"
#include "PlanEngine.h"
#include <functional>

namespace cutpro {

struct Scenario {
    std::string name;
    std::string desc;
    // f(qty, maxQty) → {minExtra, maxExtra}
    std::function<std::pair<int,int>(int,int)> f;
};

class SuggestEngine {
public:
    SuggestEngine();

    // Danh sách phương án dư mặc định (port từ SCN[] của JS)
    const std::vector<Scenario>& scenarios() const { return scenarios_; }

    // Chạy gợi ý cho 1 màu + danh sách vải
    // Trả về tối đa maxSuggest phương án tốt nhất
    std::vector<SuggestItem> suggest(const std::vector<int>& qty,
                                     const std::vector<PlanParams>& fabricParams,
                                     int maxSuggest = 30,
                                     std::function<void(int,int)> onProgress = nullptr);

private:
    std::vector<Scenario> scenarios_;
    PlanEngine engine_;
};

} // namespace cutpro
