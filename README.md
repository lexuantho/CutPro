# CutPro v1.2 (C++ / Qt6)

Port C++ của phần mềm **CutPro – Tính tỉ lệ bàn cắt** (bản gốc HTML/JS của Lê Xuân Thọ).

## Trạng thái hiện tại

| Thành phần              | Trạng thái                          |
|-------------------------|------------------------------------|
| Cấu trúc dự án + CMake  | ✅ Hoàn thành                      |
| Core Types              | ✅                                 |
| PlanEngine (greedy)     | ✅ Chạy được, chưa bằng beam-DP JS |
| SuggestEngine           | ✅ Các phương án dư chính          |
| OrderModel + JobStore   | ✅ Lưu/mở `.cutpro.json` + draft   |
| MainWindow (UI cơ bản)  | ✅ Nhập size, màu, vải, ràng buộc  |
| Gợi ý + Tính toán       | ✅ Chạy nền (QtConcurrent)         |
| Tính viền               | ❌ Chưa port                       |
| Xuất CSV AccuMark       | ❌ Chưa port                       |
| Xuất Excel Cut Plan     | ❌ Chưa port                       |
| Beam DP đầy đủ          | ❌ Cần bổ sung (xem PlanEngine)    |

## Yêu cầu

- CMake ≥ 3.21
- Qt 6 (Widgets + Concurrent)
- Trình biên dịch C++17 (MSVC 2019+, GCC 9+, Clang 10+)

## Build

```bash
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.x/gcc_64   # hoặc msvc2019_64
cmake --build . --config Release
```

Chạy:

```bash
./CutPro          # Linux/macOS
Release\CutPro.exe  # Windows
```

## Cấu trúc thư mục

```
src/
  core/       ← thuật toán thuần (PlanEngine, SuggestEngine)
  model/      ← OrderModel, JobStore
  ui/         ← MainWindow, ResultDialog
  utils/
```

## Hướng phát triển tiếp theo

1. **Port đầy đủ `plan()` beam-DP** từ JS (file gốc khoảng dòng 1158–1450) vào `PlanEngine::plan`.
2. Hỗ trợ nhiều màu + đồng bộ dư giữa các loại vải (`solveColor`).
3. Dialog kết quả dạng bảng (thay vì text).
4. Tính viền + Xuất Gerber CSV + Xuất Excel.
5. Worker pool / progress chi tiết hơn.

## Ghi chú bản quyền

Bản gốc: © 2026 Lê Xuân Thọ.  
Port C++ này chỉ nhằm mục đích học tập / tái sử dụng nội bộ.  
Liên hệ tác giả gốc trước khi phân phối thương mại.
