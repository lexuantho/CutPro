#pragma once
#include <QMainWindow>
#include <QTableWidget>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QStatusBar>
#include <QProgressBar>
#include "model/OrderModel.h"
#include "core/SuggestEngine.h"
#include "core/PlanEngine.h"

namespace cutpro {

class ResultDialog;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onSizesChanged();
    void onAddColor();
    void onRemoveColor();
    void onSuggest();
    void onCalculate();
    void onNewJob();
    void onSaveJob();
    void onOpenJob();
    void rebuildQtyTable();
    void rebuildFabricTable();

private:
    void buildUi();
    void collectOrderFromUi();
    PlanParams makeParams(const Fabric& f) const;

    OrderModel* model_ = nullptr;
    SuggestEngine suggestEngine_;
    PlanEngine planEngine_;

    // UI
    QLineEdit* sizesEdit_ = nullptr;
    QLineEdit* customerEdit_ = nullptr;
    QLineEdit* styleEdit_ = nullptr;
    QTableWidget* qtyTable_ = nullptr;
    QTableWidget* fabricTable_ = nullptr;

    QDoubleSpinBox* dminSpin_ = nullptr;
    QDoubleSpinBox* dmaxSpin_ = nullptr;
    QSpinBox* lopSpin_ = nullptr;
    QSpinBox* banSpin_ = nullptr;

    QPushButton* btnSuggest_ = nullptr;
    QPushButton* btnCalc_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QProgressBar* progress_ = nullptr;

    QString jobName_;
    std::vector<SuggestItem> lastSuggest_;
    std::vector<PlanResult> lastResults_;
};

} // namespace cutpro
