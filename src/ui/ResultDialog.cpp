#include "ResultDialog.h"
#include <QVBoxLayout>
#include <QPushButton>
#include <QHBoxLayout>

namespace cutpro {

ResultDialog::ResultDialog(const QString& report, QWidget* parent) : QDialog(parent) {
    setWindowTitle("Kết quả tính tỉ lệ bàn cắt");
    resize(720, 520);
    setModal(false);

    auto* lay = new QVBoxLayout(this);
    auto* edit = new QPlainTextEdit;
    edit->setReadOnly(true);
    edit->setPlainText(report);
    edit->setFont(QFont("Consolas", 11));
    lay->addWidget(edit);

    auto* btnLay = new QHBoxLayout;
    btnLay->addStretch();
    auto* btnClose = new QPushButton("Đóng");
    connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);
    btnLay->addWidget(btnClose);
    lay->addLayout(btnLay);
}

} // namespace cutpro
