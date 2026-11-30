#pragma once
#include "core/Types.h"
#include <QString>
#include <QJsonObject>

namespace cutpro {

class JobStore {
public:
    // Lưu / đọc file .cutpro.json
    static bool saveToFile(const QString& path, const Order& order, const QString& jobName);
    static bool loadFromFile(const QString& path, Order& order, QString& jobName);

    // Draft trong QSettings (tương đương localStorage)
    static void saveDraft(const Order& order, const QString& jobName);
    static bool loadDraft(Order& order, QString& jobName);

private:
    static QJsonObject orderToJson(const Order& o);
    static bool orderFromJson(const QJsonObject& obj, Order& o);
};

} // namespace cutpro
