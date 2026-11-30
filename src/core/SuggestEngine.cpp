
#include "SuggestEngine.h"

#include <algorithm>
#include <set>
#include <numeric>
#include <cmath>

namespace cutpro {

SuggestEngine::SuggestEngine() {

    auto pc = [](double k) {
        return [k](int x, int) -> std::pair<int, int> {
            return {
                0,
                std::min(10, static_cast<int>(
                    std::floor(x * k + 1e-9)
                ))
            };
        };
    };

    scenarios_ = {
        {"Đúng đơn hàng", "Không cắt dư",
            [](int, int) { return std::pair{0, 0}; }},

        {"Dư 0.3%", "Mỗi size dư tối đa 0.3% (≤10 sp)", pc(0.003)},
        {"Dư 0.5%", "Mỗi size dư tối đa 0.5% (≤10 sp)", pc(0.005)},
        {"Dư 0.75%", "Mỗi size dư tối đa 0.75% (≤10 sp)", pc(0.0075)},
        {"Dư 1%", "Mỗi size dư tối đa 1% (≤10 sp)", pc(0.01)},
        {"Dư 1.5%", "Mỗi size dư tối đa 1.5% (≤10 sp)", pc(0.015)},
        {"Dư 2%", "Mỗi size dư tối đa 2% (≤10 sp)", pc(0.02)},
        {"Dư 2.5%", "Mỗi size dư tối đa 2.5% (≤10 sp)", pc(0.025)},
        {"Dư 3%", "Mỗi size dư tối đa 3% (≤10 sp)", pc(0.03)},
        {"Dư 4%", "Mỗi size dư tối đa 4% (≤10 sp)", pc(0.04)},
        {"Dư 5%", "Mỗi size dư tối đa 5% (≤10 sp)", pc(0.05)},

        {"Dư đều ≤ 1 sp", "Mọi size dư 0–1 sp",
            [](int, int) { return std::pair{0, 1}; }},

        {"Dư đều ≤ 2 sp", "Mọi size dư 0–2 sp",
            [](int, int) { return std::pair{0, 2}; }},

        {"Dư đều ≤ 3 sp", "Mọi size dư 0–3 sp",
            [](int, int) { return std::pair{0, 3}; }},

        {"Dư đều ≤ 5 sp", "Mọi size dư 0–5 sp",
            [](int, int) { return std::pair{0, 5}; }},

        {"Dư đều ≤ 10 sp", "Mọi size dư 0–10 sp",
            [](int, int) { return std::pair{0, 10}; }},

        {"Theo cỡ size, max 5",
            "Size lớn dư tối đa 5, size nhỏ theo tỉ lệ",
            [](int x, int m) {
                return std::pair{
                    0,
                    static_cast<int>(
                        std::round(5.0 * x / std::max(1, m))
                    )
                };
            }
        },

        {"Theo cỡ size, max 10",
            "Size lớn dư tối đa 10, size nhỏ theo tỉ lệ",
            [](int x, int m) {
                return std::pair{
                    0,
                    static_cast<int>(
                        std::round(10.0 * x / std::max(1, m))
                    )
                };
            }
        },

        {"Dư 1–3 sp đều", "Mọi size dư tối thiểu 1, tối đa 3",
            [](int, int) { return std::pair{1, 3}; }}
    };
}


// =====================================================
// GỢI Ý PHƯƠNG ÁN SẢN XUẤT
// =====================================================

std::vector<SuggestItem> SuggestEngine::suggest(
    const std::vector<int>& qty,
    const std::vector<PlanParams>& fabricParams,
    int maxSuggest,
    std::function<void(int, int)> onProgress)
{
    std::vector<SuggestItem> results;

    if (qty.empty() || fabricParams.empty())
        return results;

    const int totalTasks = static_cast<int>(scenarios_.size());
    int done = 0;

    for (const auto& sc : scenarios_) {

        SuggestItem item;

        item.name = sc.name;
        item.desc = sc.desc;
        item.ok = true;

        item.totalOrder = std::accumulate(
            qty.begin(),
            qty.end(),
            0
        );

        int totalTables = 0;
        int totalOver = 0;
        int maxGap = 0;

        std::vector<std::vector<int>> prods;

        // Xử lý từng loại vải
        for (const auto& baseP : fabricParams) {

            PlanParams P = baseP;

            P.scn = sc.f;
            P.scnName = sc.name;

            auto r = engine_.plan(qty, P);

            if (!r.ok) {
                item.ok = false;
                break;
            }

            totalTables += r.tableCount();

            auto p = r.produced(
                static_cast<int>(qty.size())
            );

            prods.push_back(p);

            for (size_t i = 0; i < qty.size(); ++i) {
                totalOver += std::max(0, p[i] - qty[i]);
            }
        }

        // Tính độ chênh lệch giữa các loại vải
        if (item.ok && prods.size() > 1) {

            for (size_t i = 0; i < qty.size(); ++i) {

                int mn = prods[0][i];
                int mx = prods[0][i];

                for (size_t f = 1; f < prods.size(); ++f) {

                    mn = std::min(mn, prods[f][i]);
                    mx = std::max(mx, prods[f][i]);
                }

                maxGap = std::max(maxGap, mx - mn);
            }
        }

        item.tables = totalTables;
        item.over = totalOver;
        item.gap = maxGap;

        if (item.ok)
            results.push_back(item);

        ++done;

        if (onProgress)
            onProgress(done, totalTasks);
    }

    // Lọc trùng và sắp xếp:
    // Ít bàn → gap nhỏ → dư ít
    std::sort(
        results.begin(),
        results.end(),
        [](const SuggestItem& a, const SuggestItem& b) {

            if (a.tables != b.tables)
                return a.tables < b.tables;

            if (a.gap != b.gap)
                return a.gap < b.gap;

            return a.over < b.over;
        }
    );

    // Giới hạn số gợi ý
    if (static_cast<int>(results.size()) > maxSuggest) {
        results.resize(maxSuggest);
    }

    return results;
}

} // namespace cutpro
