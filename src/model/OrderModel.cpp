#include "OrderModel.h"

namespace cutpro {

OrderModel::OrderModel(QObject* parent) : QObject(parent) {
    // Mặc định 1 màu, 1 vải
    order_.colors.push_back({"Màu 1", "", {}, {}});
    order_.fabrics.push_back({"Vải chính", 0.0, 0.0});
}

void OrderModel::setSizes(const QStringList& names) {
    order_.sizes.clear();
    for (const auto& n : names)
        order_.sizes.push_back({n.toStdString(), ""});
    for (auto& c : order_.colors) {
        c.qty.assign(order_.sizes.size(), 0);
        c.dm.assign(order_.sizes.size(), 0.0);
    }
    emit dataChanged();
}

void OrderModel::addColor(const QString& name) {
    ColorOrder c;
    c.name = name.toStdString();
    c.qty.assign(order_.sizes.size(), 0);
    c.dm.assign(order_.sizes.size(), 0.0);
    order_.colors.push_back(c);
    emit dataChanged();
}

void OrderModel::removeColor(int index) {
    if (index >= 0 && index < static_cast<int>(order_.colors.size()) && order_.colors.size() > 1) {
        order_.colors.erase(order_.colors.begin() + index);
        emit dataChanged();
    }
}

void OrderModel::setQty(int colorIndex, int sizeIndex, int qty) {
    if (colorIndex < 0 || colorIndex >= static_cast<int>(order_.colors.size())) return;
    if (sizeIndex < 0 || sizeIndex >= static_cast<int>(order_.sizes.size())) return;
    order_.colors[colorIndex].qty[sizeIndex] = std::max(0, qty);
    emit dataChanged();
}

void OrderModel::setFabricCount(int n) {
    n = std::max(1, n);
    while (static_cast<int>(order_.fabrics.size()) < n)
        order_.fabrics.push_back({"Vải " + std::to_string(order_.fabrics.size()+1), 0.0, 0.0});
    while (static_cast<int>(order_.fabrics.size()) > n)
        order_.fabrics.pop_back();
    emit dataChanged();
}

void OrderModel::setFabric(int index, const QString& name, double dm, double kh) {
    if (index < 0 || index >= static_cast<int>(order_.fabrics.size())) return;
    order_.fabrics[index].name = name.toStdString();
    order_.fabrics[index].dm = dm;
    order_.fabrics[index].kh = kh;
    emit dataChanged();
}

void OrderModel::clear() {
    order_ = Order{};
    order_.colors.push_back({"Màu 1", "", {}, {}});
    order_.fabrics.push_back({"Vải chính", 0.0, 0.0});
    emit dataChanged();
}

} // namespace cutpro
