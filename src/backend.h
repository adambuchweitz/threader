#pragma once
#include <QUrl>
#include <QObject>
#include <QVariantList>
#include "composition.h"

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList recent READ recent NOTIFY refreshed)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QVariantList rows READ rows NOTIFY rendered)
    Q_PROPERTY(QSize dimensions READ dimensions NOTIFY rendered)
public:
    QVariantList rows() const;
    QSize dimensions() const { return current.image.isNull() ? QSize(0,0) : current.image.size(); }
    explicit Backend(QString folder = {});
    QVariantList recent() const { return shots; }
    bool busy() const { return working; }
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void arrange(const QList<QUrl> &urls, bool crop);
    Q_INVOKABLE void output(bool save);
signals:
    void rendered();
    void refreshed();
    void busyChanged();
    void message(QString text);
private:
    QString folder;
    QVariantList shots;
    bool working = false;
    bool rendering = false;
    bool crop = true;
    QList<QUrl> selection;
    Composition current;
};
