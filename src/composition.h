#pragma once
#include <QImage>
#include <QUrl>
#include <QQuickPaintedItem>

struct Composition {
    QImage image;
    QList<QRect> rows;
    QString error;
};

Composition compose(const QList<QUrl> &urls, bool crop, bool merge = false);
int countLines(const QUrl &url);

// Each row references the same full-resolution pixels that go to the clipboard.
class ThreadSlice : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QImage image MEMBER image NOTIFY changed)
    Q_PROPERTY(QRect slice MEMBER slice NOTIFY changed)
public:
    ThreadSlice();
    void paint(QPainter *painter) override;
signals:
    void changed();
private:
    QImage image;
    QRect slice;
};
