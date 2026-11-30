#include "JobStore.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QSettings>
#include <QDateTime>

namespace cutpro {

QJsonObject JobStore::orderToJson(const Order& o) {
    QJsonObject root;
    root["app"] = "CutPro";
    root["version"] = 1;
    root["saved"] = QDateTime::currentMSecsSinceEpoch();

    QJsonArray sizes;
    for (const auto& s : o.sizes) {
        QJsonObject so;
        so["name"] = QString::fromStdString(s.name);
        so["group"] = QString::fromStdString(s.group);
        sizes.append(so);
    }
    root["sizes"] = sizes;

    QJsonArray colors;
    for (const auto& c : o.colors) {
        QJsonObject co;
        co["name"] = QString::fromStdString(c.name);
        co["code"] = QString::fromStdString(c.code);
        QJsonArray q;
        for (int v : c.qty) q.append(v);
        co["qty"] = q;
        colors.append(co);
    }
    root["colors"] = colors;

    QJsonArray fabs;
    for (const auto& f : o.fabrics) {
        QJsonObject fo;
        fo["name"] = QString::fromStdString(f.name);
        fo["dm"] = f.dm;
        fo["kh"] = f.kh;
        fabs.append(fo);
    }
    root["fabrics"] = fabs;

    root["customer"] = QString::fromStdString(o.customer);
    root["styleCode"] = QString::fromStdString(o.styleCode);
    root["perColorDm"] = o.perColorDm;

    return root;
}

bool JobStore::orderFromJson(const QJsonObject& obj, Order& o) {
    o = Order{};
    if (obj["app"].toString() != "CutPro") return false;

    for (const auto& v : obj["sizes"].toArray()) {
        auto so = v.toObject();
        o.sizes.push_back({so["name"].toString().toStdString(),
                           so["group"].toString().toStdString()});
    }

    for (const auto& v : obj["colors"].toArray()) {
        auto co = v.toObject();
        ColorOrder c;
        c.name = co["name"].toString().toStdString();
        c.code = co["code"].toString().toStdString();
        for (const auto& qv : co["qty"].toArray())
            c.qty.push_back(qv.toInt());
        while (c.qty.size() < o.sizes.size()) c.qty.push_back(0);
        o.colors.push_back(c);
    }
    if (o.colors.empty())
        o.colors.push_back({"Màu 1", "", std::vector<int>(o.sizes.size(), 0), {}});

    for (const auto& v : obj["fabrics"].toArray()) {
        auto fo = v.toObject();
        o.fabrics.push_back({fo["name"].toString().toStdString(),
                             fo["dm"].toDouble(), fo["kh"].toDouble()});
    }
    if (o.fabrics.empty())
        o.fabrics.push_back({"Vải chính", 0.0, 0.0});

    o.customer = obj["customer"].toString().toStdString();
    o.styleCode = obj["styleCode"].toString().toStdString();
    o.perColorDm = obj["perColorDm"].toBool();
    return true;
}

bool JobStore::saveToFile(const QString& path, const Order& order, const QString& jobName) {
    QJsonObject root = orderToJson(order);
    root["name"] = jobName;
    QJsonDocument doc(root);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(doc.toJson(QJsonDocument::Indented));
    return true;
}

bool JobStore::loadFromFile(const QString& path, Order& order, QString& jobName) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    auto doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isObject()) return false;
    auto obj = doc.object();
    jobName = obj["name"].toString();
    return orderFromJson(obj, order);
}

void JobStore::saveDraft(const Order& order, const QString& jobName) {
    QSettings s("CutPro", "CutPro");
    QJsonObject root = orderToJson(order);
    root["name"] = jobName;
    s.setValue("draft", QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact)));
}

bool JobStore::loadDraft(Order& order, QString& jobName) {
    QSettings s("CutPro", "CutPro");
    auto str = s.value("draft").toString();
    if (str.isEmpty()) return false;
    auto doc = QJsonDocument::fromJson(str.toUtf8());
    if (!doc.isObject()) return false;
    auto obj = doc.object();
    jobName = obj["name"].toString();
    return orderFromJson(obj, order);
}

} // namespace cutpro
