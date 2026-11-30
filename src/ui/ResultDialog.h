#pragma once
#include <QDialog>
#include <QPlainTextEdit>

namespace cutpro {

class ResultDialog : public QDialog {
    Q_OBJECT
public:
    explicit ResultDialog(const QString& report, QWidget* parent = nullptr);
};

} // namespace cutpro
