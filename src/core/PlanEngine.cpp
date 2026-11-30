#include "PlanEngine.h"
#include <sstream>
#include <iomanip>
#include <queue>
#include <set>

namespace cutpro {

std::string PlanEngine::makeKey(const std::vector<int>& q, const PlanParams& P) const {
    std::ostringstream os;
    for (int v : q) os << v << ',';
    os << '|' << P.pmin << '|' << P.pmax << '|' << P.lop << '|' << P.ban
       << '|' << P.dmn << '|' << P.dmx << '|' << P.lop2 << '|' << P.pmin2;
    if (P.scn) {
        // đơn giản hóa: chỉ lấy max extra của size lớn nhất
        int mx = *std::max_element(q.begin(), q.end());
        auto [a,b] = P.scn(mx, mx);
        os << "|scn" << a << '-' << b;
    }
    return os.str();
}

void PlanEngine::computeBounds(const std::vector<int>& q, const PlanParams& P,
                               std::vector<int>& lo, std::vector<int>& hi) const {
    const int n = static_cast<int>(q.size());
    lo.assign(n, 0);
    hi.assign(n, 0);
    int maxQ = n ? *std::max_element(q.begin(), q.end()) : 0;

    for (int i = 0; i < n; ++i) {
        int extraMin = 0, extraMax = 0;
        if (P.scn) {
            auto pr = P.scn(q[i], maxQ);
            extraMin = pr.first;
            extraMax = pr.second;
        }
        lo[i] = q[i] + extraMin;
        hi[i] = q[i] + extraMax;
        if (hi[i] < lo[i]) hi[i] = lo[i];
    }
}

bool PlanEngine::verify(const PlanResult& r, const std::vector<int>& q, const PlanParams& P) const {
    if (!r.ok || r.n.empty()) return false;
    const int K = r.tableCount();
    const int nS = static_cast<int>(q.size());

    for (int k = 0; k < K; ++k) {
        int p = 0;
        for (int v : r.m[k]) p += v;
        int minP = (k == 0) ? P.pmin : P.pmin2;
        int minL = (k == 0) ? 1 : P.lop2;
        if (p < minP || p > P.pmax) return false;
        if (r.n[k] < minL || r.n[k] > P.lop) return false;
        // thứ tự giảm dần (ưu tiên)
        if (k > 0) {
            int prevP = 0;
            for (int v : r.m[k-1]) prevP += v;
            if (p > prevP || r.n[k] > r.n[k-1]) return false;
        }
    }

    std::vector<int> lo, hi;
    computeBounds(q, P, lo, hi);
    auto prod = r.produced(nS);
    for (int i = 0; i < nS; ++i)
        if (prod[i] < lo[i] || prod[i] > hi[i]) return false;
    return true;
}

PlanResult PlanEngine::greedyPlan(const std::vector<int>& q, const PlanParams& P) const {
    PlanResult best;
    best.ok = false;
    const int nS = static_cast<int>(q.size());
    if (nS == 0) return best;

    std::vector<int> lo, hi;
    computeBounds(q, P, lo, hi);

    // remaining cần đạt
    std::vector<int> rem = lo;

    std::vector<int> layers;
    std::vector<std::vector<int>> matrices;

    auto stillNeed = [&]() {
        return std::any_of(rem.begin(), rem.end(), [](int v){ return v > 0; });
    };

    int maxTables = P.ban > 0 ? P.ban : 20;
    if (P.dmx > 0) maxTables = std::min(maxTables, P.dmx);

    while (stillNeed() && static_cast<int>(layers.size()) < maxTables) {
        // Tạo 1 bàn: ưu tiên size còn thiếu nhiều
        std::vector<int> row(nS, 0);
        int capacity = P.pmax;

        // Sắp xếp size theo remaining giảm dần
        std::vector<int> order(nS);
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](int a, int b){
            return rem[a] > rem[b];
        });

        for (int i : order) {
            if (rem[i] <= 0 || capacity <= 0) continue;
            // Ước lượng số lớp có thể
            int need = rem[i];
            // Thử đặt càng nhiều sp trên 1 lớp càng tốt (nhưng không vượt capacity)
            int take = std::min(need, capacity);
            // Để chia hết lớp sau này, ưu tiên số chia được
            row[i] = take;
            capacity -= take;
        }

        int piecesPerLayer = std::accumulate(row.begin(), row.end(), 0);
        if (piecesPerLayer < P.pmin) {
            // Không đủ → ép thêm vào size còn thiếu
            for (int i : order) {
                if (piecesPerLayer >= P.pmin) break;
                if (row[i] == 0 && rem[i] > 0) {
                    int add = std::min(P.pmin - piecesPerLayer, rem[i]);
                    row[i] += add;
                    piecesPerLayer += add;
                }
            }
        }
        if (piecesPerLayer == 0) break;

        // Số lớp = max( ceil(rem[i]/row[i]) cho các size có row[i]>0 )
        int ly = 1;
        for (int i = 0; i < nS; ++i) {
            if (row[i] > 0) {
                int needLy = (rem[i] + row[i] - 1) / row[i];
                ly = std::max(ly, needLy);
            }
        }
        ly = std::min(ly, P.lop);
        ly = std::max(ly, layers.empty() ? 1 : P.lop2);

        // Cập nhật remaining
        for (int i = 0; i < nS; ++i)
            rem[i] = std::max(0, rem[i] - ly * row[i]);

        layers.push_back(ly);
        matrices.push_back(row);
    }

    // Kiểm tra đã cover lo chưa
    auto prod = [&]() {
        std::vector<int> p(nS, 0);
        for (size_t k = 0; k < layers.size(); ++k)
            for (int i = 0; i < nS; ++i)
                p[i] += layers[k] * matrices[k][i];
        return p;
    }();

    bool cover = true;
    for (int i = 0; i < nS; ++i)
        if (prod[i] < lo[i]) { cover = false; break; }

    if (cover) {
        best.n = layers;
        best.m = matrices;
        best.ok = true;
        best.key = makeKey(q, P);
    }
    return best;
}

PlanResult PlanEngine::improve(PlanResult base, const std::vector<int>& q, const PlanParams& P) const {
    if (!base.ok) return base;
    // Hiện tại giữ nguyên. Sau này sẽ thêm:
    // - beam search trên không gian số lớp
    // - DP theo tổng sp mỗi bàn
    // - cân bằng lớp–chiều dài (lopT)
    return base;
}

PlanResult PlanEngine::plan(const std::vector<int>& q, const PlanParams& P,
                            const std::vector<int>* /*ref*/,
                            int /*dl*/,
                            const PlanResult* /*rs*/) {
    if (q.empty()) return {};

    std::string key = makeKey(q, P);
    {
        std::lock_guard<std::mutex> lock(cacheMutex_);
        auto it = cache_.find(key);
        if (it != cache_.end()) return it->second;
    }

    auto t0 = std::chrono::steady_clock::now();

    PlanResult r = greedyPlan(q, P);
    r = improve(r, q, P);

    // Nếu còn thời gian và chưa đạt, có thể thử thêm chiến lược khác ở đây

    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                       std::chrono::steady_clock::now() - t0).count();
    (void)elapsed;

    if (r.ok) {
        std::lock_guard<std::mutex> lock(cacheMutex_);
        cache_[key] = r;
    }
    return r;
}

void PlanEngine::clearCache() {
    std::lock_guard<std::mutex> lock(cacheMutex_);
    cache_.clear();
}

} // namespace cutpro
