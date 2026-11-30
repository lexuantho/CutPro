#pragma once
#include <vector>
#include <string>
#include <map>
#include <optional>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <functional>

namespace cutpro {

// Một size trong đơn hàng
struct SizeInfo {
    std::string name;   // "S", "M", "L"...
    std::string group;  // nhóm size (MG)
};

// Số lượng theo size của 1 màu
struct ColorOrder {
    std::string name;           // "Đen", "Trắng"...
    std::string code;           // mã màu (optional)
    std::vector<int> qty;       // số sp theo từng size (cùng thứ tự với Order.sizes)
    std::vector<double> dm;     // định mức riêng theo size (nếu PC = true)
};

// Loại vải
struct Fabric {
    std::string name;
    double dm = 0.0;    // định mức (m/sp)
    double kh = 0.0;    // khổ vải (inch hoặc cm tùy cấu hình)
};

// Ràng buộc tính toán (tương ứng các ô trong mục 3 của bản JS)
struct PlanParams {
    int   dmn  = 0;         // số bàn tối thiểu
    int   dmx  = 0;         // số bàn tối đa (0 = không giới hạn)
    double tol = 0.0;       // dung sai %
    int   tolsp = 0;        // dung sai số sp
    int   lop  = 40;        // số lớp tối đa / bàn
    int   ban  = 8;         // số bàn tối đa
    double dl2 = 0.0;       // chiều dài tối thiểu bàn phụ (m)
    int   lop2 = 1;         // lớp tối thiểu bàn phụ
    int   lopT = 0;         // ngưỡng cân bằng lớp–chiều dài

    double dmin = 0.0;      // chiều dài sơ đồ tối thiểu (m)
    double dmax = 0.0;      // chiều dài sơ đồ tối đa (m)

    // Được tính từ Fabric + Color
    double dm   = 0.0;      // định mức hiệu dụng
    int    pmin = 1;        // sp tối thiểu / sơ đồ
    int    pmax = 100;      // sp tối đa / sơ đồ
    int    pmin2 = 1;       // sp tối thiểu bàn phụ

    int timeMs = 2500;      // thời gian cho phép (ms)

    // Hàm dư cho phép theo size: trả về [minExtra, maxExtra]
    // Nếu null → dùng mặc định [0,0] (đúng đơn)
    std::function<std::pair<int,int>(int qty, int maxQty)> scn;

    // Tên phương án dư (để hiển thị)
    std::string scnName;
};

// Một bàn cắt
struct Table {
    int layers = 0;                 // số lớp
    std::vector<int> pieces;        // số sp mỗi size trên 1 lớp
};

// Kết quả plan cho 1 màu + 1 loại vải
struct PlanResult {
    std::vector<int> n;             // số lớp từng bàn
    std::vector<std::vector<int>> m; // m[k][size] = số sp size trên 1 lớp của bàn k
    std::string key;                // cache key
    bool ok = false;

    int tableCount() const { return static_cast<int>(n.size()); }

    // Tổng sản phẩm thực tế theo size
    std::vector<int> produced(int nSizes) const {
        std::vector<int> p(nSizes, 0);
        for (size_t k = 0; k < n.size(); ++k) {
            for (int i = 0; i < nSizes; ++i)
                p[i] += n[k] * m[k][i];
        }
        return p;
    }

    int totalOver(const std::vector<int>& order) const {
        auto p = produced(static_cast<int>(order.size()));
        int o = 0;
        for (size_t i = 0; i < order.size(); ++i)
            o += std::max(0, p[i] - order[i]);
        return o;
    }
};

// Một gợi ý (phương án dư)
struct SuggestItem {
    std::string name;
    std::string desc;
    int tables = 0;
    int over = 0;
    int totalOrder = 0;
    int gap = 0;            // lệch giữa các loại vải
    bool ok = false;
    // Kết quả chi tiết theo màu
    // (sẽ mở rộng sau)
};

// Toàn bộ đơn hàng đang làm
struct Order {
    std::vector<SizeInfo> sizes;
    std::vector<ColorOrder> colors;
    std::vector<Fabric> fabrics;
    bool perColorDm = false;    // định mức riêng theo màu
    PlanParams globalParams;
    std::string customer;
    std::string styleCode;      // mã hàng
};

} // namespace cutpro
