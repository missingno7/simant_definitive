#pragma once
#include "world.hpp"
#include "strings.hpp"
#include <QObject>
#include <QVariant>

class Model : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap labels MEMBER labels CONSTANT)
    Q_PROPERTY(QStringList names MEMBER names CONSTANT)
    Q_PROPERTY(QStringList colors MEMBER colors CONSTANT)
    Q_PROPERTY(int step READ step NOTIFY changed)
    Q_PROPERTY(QString identity MEMBER identity NOTIFY changed)
    Q_PROPERTY(QString loss MEMBER loss NOTIFY changed)
    Q_PROPERTY(QString plane READ plane NOTIFY changed)
    Q_PROPERTY(QVariantList fields MEMBER fields NOTIFY changed)
    Q_PROPERTY(QVariantList orders MEMBER orders NOTIFY changed)
    Q_PROPERTY(QVariantList recent MEMBER recent NOTIFY changed)
    Q_PROPERTY(QVariantList census MEMBER census NOTIFY changed)
public:
    explicit Model(trial::Strings strings);
    trial::Session session;
    double fraction = 1;
    QStringList colors{"#69ddc6", "#ff8e83", "#edc16c", "#e596ec", "#83bfff",
                       "#bbabff", "#bddc72", "#f599bd", "#a9becb", "#ff9d59"};
    int step() const { return session.step(); }
    QString plane() const;
    void refresh();
    Q_INVOKABLE void unpin();
    Q_INVOKABLE void execute(int index);

signals:
    void changed();
    void historyChanged();

private:
    trial::Strings strings;
    QVariantMap labels;
    QStringList names;
    QString identity, loss;
    QVariantList fields, orders, recent, census;
    std::vector<simant::Command> commands;
    std::vector<simant::HistoryPoint> samples;

    QString text(auto key) const { return QString::fromUtf8(strings(key)); }
    QString optional(const auto& key) const { return key ? text(*key) : text(trial::Label::none); }
};
