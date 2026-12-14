#pragma once
#include <QUrl>
#include <QObject>
#include <QVariantList>
#include <QImage>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList recent READ recent NOTIFY refreshed)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
public:
    explicit Backend(QString folder = {});
    QVariantList recent() const { return shots; }
    bool busy() const { return working; }
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void output(const QList<QUrl> &urls, bool save);
    static QImage stitch(const QList<QUrl> &urls, QString &error);
signals:
    void refreshed();
    void busyChanged();
    void message(QString text);
private:
    QString folder;
    QVariantList shots;
    bool working = false;
};
