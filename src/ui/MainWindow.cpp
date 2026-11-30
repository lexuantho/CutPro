#include "MainWindow.h"
#include "ResultDialog.h"
#include "model/JobStore.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QApplication>
#include <QFormLayout>
#include <QtConcurrent>
#include <QFutureWatcher>
#include <QRegularExpression>
#include <QFileInfo>

namespace cutpro {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    model_ = new OrderModel(this);
    setWindowTitle("CutPro v1.2 – Tính tỉ lệ bàn cắt (C++)");
    resize(1100, 720);
    buildUi();

    // Thử khôi phục draft
    Order draft;
    QString name;
    if (JobStore::loadDraft(draft, name)) {
        model_->order() = draft;
        jobName_ = name;
        sizesEdit_->setText([&]{
            QStringList L;
            for (auto& s : draft.sizes) L << QString::fromStdString(s.name);
            return L.join(' ');
        }());
        customerEdit_->setText(QString::fromStdString(draft.customer));
        styleEdit_->setText(QString::fromStdString(draft.styleCode));
        rebuildQtyTable();
        rebuildFabricTable();
        statusLabel_->setText("Đã khôi phục công việc dở dang" + (name.isEmpty() ? "" : ": " + name));
    }
}

void MainWindow::buildUi() {
    auto* central = new QWidget(this);
    setCentralWidget(central);
    auto* mainLay = new QVBoxLayout(central);

    // ---- Header info ----
    auto* infoLay = new QHBoxLayout;
    customerEdit_ = new QLineEdit;
    customerEdit_->setPlaceholderText("Khách hàng");
    styleEdit_ = new QLineEdit;
    styleEdit_->setPlaceholderText("Mã hàng");
    infoLay->addWidget(new QLabel("Khách:"));
    infoLay->addWidget(customerEdit_);
    infoLay->addWidget(new QLabel("Mã hàng:"));
    infoLay->addWidget(styleEdit_);
    mainLay->addLayout(infoLay);

    // ---- Sizes ----
    auto* sizeBox = new QGroupBox("1. Size (cách nhau bởi khoảng trắng hoặc dấu phẩy)");
    auto* sizeLay = new QHBoxLayout(sizeBox);
    sizesEdit_ = new QLineEdit;
    sizesEdit_->setPlaceholderText("Ví dụ: XS S M L XL XXL");
    sizesEdit_->setText("S M L XL");
    auto* btnApplySizes = new QPushButton("Áp dụng size");
    connect(btnApplySizes, &QPushButton::clicked, this, &MainWindow::onSizesChanged);
    sizeLay->addWidget(sizesEdit_);
    sizeLay->addWidget(btnApplySizes);
    mainLay->addWidget(sizeBox);

    // ---- Qty table ----
    auto* qtyBox = new QGroupBox("2. Đơn hàng (số lượng theo màu / size)");
    auto* qtyLay = new QVBoxLayout(qtyBox);
    qtyTable_ = new QTableWidget(0, 1);
    qtyTable_->horizontalHeader()->setStretchLastSection(true);
    qtyTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    qtyLay->addWidget(qtyTable_);
    auto* colorBtnLay = new QHBoxLayout;
    auto* btnAdd = new QPushButton("+ Thêm màu");
    auto* btnRem = new QPushButton("− Xóa màu");
    connect(btnAdd, &QPushButton::clicked, this, &MainWindow::onAddColor);
    connect(btnRem, &QPushButton::clicked, this, &MainWindow::onRemoveColor);
    colorBtnLay->addWidget(btnAdd);
    colorBtnLay->addWidget(btnRem);
    colorBtnLay->addStretch();
    qtyLay->addLayout(colorBtnLay);
    mainLay->addWidget(qtyBox);

    // ---- Fabric ----
    auto* fabBox = new QGroupBox("3. Loại vải & định mức");
    auto* fabLay = new QVBoxLayout(fabBox);
    fabricTable_ = new QTableWidget(0, 3);
    fabricTable_->setHorizontalHeaderLabels({"Tên vải", "Định mức (m/sp)", "Khổ vải"});
    fabricTable_->horizontalHeader()->setStretchLastSection(true);
    fabLay->addWidget(fabricTable_);
    mainLay->addWidget(fabBox);

    // ---- Constraints ----
    auto* conBox = new QGroupBox("4. Ràng buộc sơ đồ");
    auto* conForm = new QFormLayout(conBox);
    dminSpin_ = new QDoubleSpinBox; dminSpin_->setRange(0, 999); dminSpin_->setValue(1.5); dminSpin_->setSuffix(" m");
    dmaxSpin_ = new QDoubleSpinBox; dmaxSpin_->setRange(0, 999); dmaxSpin_->setValue(6.0); dmaxSpin_->setSuffix(" m");
    lopSpin_ = new QSpinBox; lopSpin_->setRange(1, 200); lopSpin_->setValue(40);
    banSpin_ = new QSpinBox; banSpin_->setRange(1, 50); banSpin_->setValue(8);
    conForm->addRow("Chiều dài tối thiểu:", dminSpin_);
    conForm->addRow("Chiều dài tối đa:", dmaxSpin_);
    conForm->addRow("Số lớp tối đa / bàn:", lopSpin_);
    conForm->addRow("Số bàn tối đa:", banSpin_);
    mainLay->addWidget(conBox);

    // ---- Actions ----
    auto* actLay = new QHBoxLayout;
    btnSuggest_ = new QPushButton("★ Gợi ý phương án");
    btnCalc_ = new QPushButton("▶ Tính toán");
    btnSuggest_->setStyleSheet("QPushButton { background:#0f766e; color:white; font-weight:600; padding:8px 16px; }");
    btnCalc_->setStyleSheet("QPushButton { background:#2563eb; color:white; font-weight:600; padding:8px 16px; }");
    connect(btnSuggest_, &QPushButton::clicked, this, &MainWindow::onSuggest);
    connect(btnCalc_, &QPushButton::clicked, this, &MainWindow::onCalculate);
    actLay->addWidget(btnSuggest_);
    actLay->addWidget(btnCalc_);
    actLay->addStretch();

    auto* btnNew = new QPushButton("Công việc mới");
    auto* btnSave = new QPushButton("Lưu…");
    auto* btnOpen = new QPushButton("Mở…");
    connect(btnNew, &QPushButton::clicked, this, &MainWindow::onNewJob);
    connect(btnSave, &QPushButton::clicked, this, &MainWindow::onSaveJob);
    connect(btnOpen, &QPushButton::clicked, this, &MainWindow::onOpenJob);
    actLay->addWidget(btnNew);
    actLay->addWidget(btnSave);
    actLay->addWidget(btnOpen);
    mainLay->addLayout(actLay);

    // Status
    progress_ = new QProgressBar;
    progress_->setVisible(false);
    progress_->setTextVisible(true);
    mainLay->addWidget(progress_);
    statusLabel_ = new QLabel("Sẵn sàng.");
    mainLay->addWidget(statusLabel_);

    // Init tables
    onSizesChanged();
    rebuildFabricTable();
}

void MainWindow::onSizesChanged() {
    QString text = sizesEdit_->text().trimmed();
    text.replace(',', ' ');
    QStringList parts = text.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    if (parts.isEmpty()) {
        QMessageBox::warning(this, "Size", "Hãy nhập ít nhất 1 size.");
        return;
    }
    model_->setSizes(parts);
    rebuildQtyTable();
}

void MainWindow::rebuildQtyTable() {
    const auto& o = model_->order();
    const int nS = static_cast<int>(o.sizes.size());
    const int nC = static_cast<int>(o.colors.size());

    qtyTable_->clear();
    qtyTable_->setColumnCount(nS + 1);
    QStringList headers;
    headers << "Màu";
    for (auto& s : o.sizes) headers << QString::fromStdString(s.name);
    qtyTable_->setHorizontalHeaderLabels(headers);
    qtyTable_->setRowCount(nC);

    for (int r = 0; r < nC; ++r) {
        auto* nameItem = new QTableWidgetItem(QString::fromStdString(o.colors[r].name));
        qtyTable_->setItem(r, 0, nameItem);
        for (int c = 0; c < nS; ++c) {
            int v = (c < static_cast<int>(o.colors[r].qty.size())) ? o.colors[r].qty[c] : 0;
            auto* it = new QTableWidgetItem(QString::number(v));
            it->setTextAlignment(Qt::AlignCenter);
            qtyTable_->setItem(r, c + 1, it);
        }
    }
    qtyTable_->resizeColumnsToContents();
}

void MainWindow::rebuildFabricTable() {
    const auto& o = model_->order();
    fabricTable_->setRowCount(static_cast<int>(o.fabrics.size()));
    for (int r = 0; r < static_cast<int>(o.fabrics.size()); ++r) {
        fabricTable_->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(o.fabrics[r].name)));
        fabricTable_->setItem(r, 1, new QTableWidgetItem(QString::number(o.fabrics[r].dm)));
        fabricTable_->setItem(r, 2, new QTableWidgetItem(QString::number(o.fabrics[r].kh)));
    }
    // Đảm bảo ít nhất 1 dòng
    if (o.fabrics.empty()) {
        fabricTable_->setRowCount(1);
        fabricTable_->setItem(0, 0, new QTableWidgetItem("Vải chính"));
        fabricTable_->setItem(0, 1, new QTableWidgetItem("0.25"));
        fabricTable_->setItem(0, 2, new QTableWidgetItem("60"));
    }
}

void MainWindow::onAddColor() {
    collectOrderFromUi();
    model_->addColor(QString("Màu %1").arg(model_->order().colors.size() + 1));
    rebuildQtyTable();
}

void MainWindow::onRemoveColor() {
    int row = qtyTable_->currentRow();
    if (row < 0) return;
    collectOrderFromUi();
    model_->removeColor(row);
    rebuildQtyTable();
}

void MainWindow::collectOrderFromUi() {
    auto& o = model_->order();
    o.customer = customerEdit_->text().toStdString();
    o.styleCode = styleEdit_->text().toStdString();

    // Colors + qty
    for (int r = 0; r < qtyTable_->rowCount(); ++r) {
        if (r >= static_cast<int>(o.colors.size())) break;
        auto* nameIt = qtyTable_->item(r, 0);
        if (nameIt) o.colors[r].name = nameIt->text().toStdString();
        o.colors[r].qty.resize(o.sizes.size(), 0);
        for (int c = 0; c < static_cast<int>(o.sizes.size()); ++c) {
            auto* it = qtyTable_->item(r, c + 1);
            o.colors[r].qty[c] = it ? it->text().toInt() : 0;
        }
    }

    // Fabrics
    o.fabrics.clear();
    for (int r = 0; r < fabricTable_->rowCount(); ++r) {
        Fabric f;
        auto* n = fabricTable_->item(r, 0);
        auto* d = fabricTable_->item(r, 1);
        auto* k = fabricTable_->item(r, 2);
        f.name = n ? n->text().toStdString() : "Vải";
        f.dm = d ? d->text().toDouble() : 0.0;
        f.kh = k ? k->text().toDouble() : 0.0;
        o.fabrics.push_back(f);
    }
    if (o.fabrics.empty())
        o.fabrics.push_back({"Vải chính", 0.25, 60});
}

PlanParams MainWindow::makeParams(const Fabric& f) const {
    PlanParams P;
    P.dm = f.dm > 0 ? f.dm : 0.25;
    P.dmin = dminSpin_->value();
    P.dmax = dmaxSpin_->value();
    P.lop = lopSpin_->value();
    P.ban = banSpin_->value();
    P.pmax = std::max(1, static_cast<int>(std::floor(P.dmax / P.dm + 1e-9)));
    P.pmin = std::max(1, static_cast<int>(std::ceil(P.dmin / P.dm - 1e-9)));
    P.pmin2 = P.pmin;
    P.lop2 = 1;
    P.timeMs = 2500;
    return P;
}

void MainWindow::onSuggest() {
    collectOrderFromUi();
    const auto& o = model_->order();
    if (o.sizes.empty()) {
        QMessageBox::warning(this, "Lỗi", "Chưa có size.");
        return;
    }

    // Lấy màu đầu tiên có số lượng > 0 để demo
    const ColorOrder* col = nullptr;
    for (auto& c : o.colors)
        if (std::any_of(c.qty.begin(), c.qty.end(), [](int v){ return v > 0; })) {
            col = &c; break;
        }
    if (!col) {
        QMessageBox::warning(this, "Lỗi", "Hãy nhập số lượng đơn hàng.");
        return;
    }

    std::vector<PlanParams> fps;
    for (auto& f : o.fabrics)
        fps.push_back(makeParams(f));

    btnSuggest_->setEnabled(false);
    btnCalc_->setEnabled(false);
    progress_->setVisible(true);
    progress_->setRange(0, 0); // indeterminate
    statusLabel_->setText("Đang tính gợi ý…");

    // Chạy ở background
    auto* watcher = new QFutureWatcher<std::vector<SuggestItem>>(this);
    connect(watcher, &QFutureWatcher<std::vector<SuggestItem>>::finished, this, [=]() {
        lastSuggest_ = watcher->result();
        progress_->setVisible(false);
        btnSuggest_->setEnabled(true);
        btnCalc_->setEnabled(true);
        statusLabel_->setText(QString("Có %1 gợi ý.").arg(lastSuggest_.size()));

        // Hiện dialog đơn giản
        QString msg;
        int i = 0;
        for (auto& s : lastSuggest_) {
            msg += QString("%1. %2 — %3 bàn, dư +%4 (%5%)\n")
                       .arg(++i)
                       .arg(QString::fromStdString(s.name))
                       .arg(s.tables)
                       .arg(s.over)
                       .arg(s.totalOrder ? QString::number(100.0 * s.over / s.totalOrder, 'f', 2) : "0");
            if (i >= 12) break;
        }
        QMessageBox::information(this, "Gợi ý phương án", msg.isEmpty() ? "Không tìm được phương án." : msg);
        watcher->deleteLater();
    });

    QFuture<std::vector<SuggestItem>> future = QtConcurrent::run([=]() {
        return suggestEngine_.suggest(col->qty, fps, 20);
    });
    watcher->setFuture(future);
}

void MainWindow::onCalculate() {
    collectOrderFromUi();
    const auto& o = model_->order();
    if (o.sizes.empty()) return;

    lastResults_.clear();
    QString report;

    for (auto& c : o.colors) {
        if (!std::any_of(c.qty.begin(), c.qty.end(), [](int v){ return v > 0; }))
            continue;

        for (auto& f : o.fabrics) {
            PlanParams P = makeParams(f);
            // Mặc định dùng “Đúng đơn hàng”
            P.scn = [](int,int){ return std::pair{0,0}; };
            P.scnName = "Đúng đơn hàng";

            auto r = planEngine_.plan(c.qty, P);
            lastResults_.push_back(r);

            report += QString("\n=== %1 · %2 ===\n")
                          .arg(QString::fromStdString(c.name))
                          .arg(QString::fromStdString(f.name));
            if (!r.ok) {
                report += "Không tìm được phương án.\n";
                continue;
            }
            report += QString("Số bàn: %1\n").arg(r.tableCount());
            for (int k = 0; k < r.tableCount(); ++k) {
                int pcs = 0;
                QString sizes;
                for (size_t i = 0; i < o.sizes.size(); ++i) {
                    if (r.m[k][i] > 0) {
                        sizes += QString("%1×%2 ").arg(QString::fromStdString(o.sizes[i].name)).arg(r.m[k][i]);
                        pcs += r.m[k][i];
                    }
                }
                report += QString("  Bàn %1: %2 lớp · %3 (%4 sp · %5 m)\n")
                              .arg(k + 1)
                              .arg(r.n[k])
                              .arg(sizes.trimmed())
                              .arg(pcs)
                              .arg(pcs * P.dm, 0, 'f', 2);
            }
            auto prod = r.produced(static_cast<int>(c.qty.size()));
            report += "Sản lượng: ";
            for (size_t i = 0; i < o.sizes.size(); ++i)
                report += QString("%1=%2 ").arg(QString::fromStdString(o.sizes[i].name)).arg(prod[i]);
            report += "\n";
        }
    }

    if (report.isEmpty())
        report = "Không có dữ liệu để tính.";

    auto* dlg = new ResultDialog(report, this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->show();
    statusLabel_->setText("Đã tính xong.");
}

void MainWindow::onNewJob() {
    if (QMessageBox::question(this, "Công việc mới", "Xóa toàn bộ dữ liệu hiện tại?") != QMessageBox::Yes)
        return;
    model_->clear();
    sizesEdit_->setText("S M L XL");
    customerEdit_->clear();
    styleEdit_->clear();
    onSizesChanged();
    rebuildFabricTable();
    jobName_.clear();
    statusLabel_->setText("Đã tạo công việc mới.");
}

void MainWindow::onSaveJob() {
    collectOrderFromUi();
    QString path = QFileDialog::getSaveFileName(this, "Lưu công việc",
                                                jobName_.isEmpty() ? "cong_viec.cutpro.json" : jobName_ + ".cutpro.json",
                                                "CutPro Job (*.cutpro.json)");
    if (path.isEmpty()) return;
    if (!path.endsWith(".cutpro.json")) path += ".cutpro.json";
    QString name = QFileInfo(path).baseName();
    if (JobStore::saveToFile(path, model_->order(), name)) {
        jobName_ = name;
        JobStore::saveDraft(model_->order(), name);
        statusLabel_->setText("Đã lưu: " + path);
    } else {
        QMessageBox::warning(this, "Lỗi", "Không lưu được file.");
    }
}

void MainWindow::onOpenJob() {
    QString path = QFileDialog::getOpenFileName(this, "Mở công việc", {}, "CutPro Job (*.cutpro.json *.json)");
    if (path.isEmpty()) return;
    Order o;
    QString name;
    if (!JobStore::loadFromFile(path, o, name)) {
        QMessageBox::warning(this, "Lỗi", "Không đọc được file hoặc không phải file CutPro.");
        return;
    }
    model_->order() = o;
    jobName_ = name;
    QStringList sz;
    for (auto& s : o.sizes) sz << QString::fromStdString(s.name);
    sizesEdit_->setText(sz.join(' '));
    customerEdit_->setText(QString::fromStdString(o.customer));
    styleEdit_->setText(QString::fromStdString(o.styleCode));
    rebuildQtyTable();
    rebuildFabricTable();
    statusLabel_->setText("Đã mở: " + name);
}

} // namespace cutpro
