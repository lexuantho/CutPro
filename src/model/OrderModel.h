#pragma once
#include "core/Types.h"
#include <QObject>
#include <QString>

namespace cutpro {

class OrderModel : public QObject {
    Q_OBJECT
public:
    explicit OrderModel(QObject* parent = nullptr);

    Order& order() { return order_; }
    const Order& order() const { return order_; }

    void setSizes(const QStringList& names);
    void addColor(const QString& name);
    void removeColor(int index);
    void setQty(int colorIndex, int sizeIndex, int qty);
    void setFabricCount(int n);
    void setFabric(int index, const QString& name, double dm, double kh);

    void clear();

signals:
    void dataChanged();

private:
    Order order_;
};

} // namespace cutpro
