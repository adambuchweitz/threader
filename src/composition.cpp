#include "composition.h"
#include <QImageReader>
#include <QPainter>
#include <QCoreApplication>

ThreadSlice::ThreadSlice() {
    connect(this, &ThreadSlice::changed, this, [this] { update(); });
}

void ThreadSlice::paint(QPainter *painter) {
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    painter->drawImage(boundingRect(), image, slice);
}

namespace {
constexpr int margin = 20;
constexpr int gap = 20;
constexpr qint64 pixelLimit = 100000000;

struct Shot {
    QImage image;
    QRect bounds;
    QRgb paper;
    bool uniform;
};

int difference(QRgb a, QRgb b) {
    return std::max({abs(qRed(a)-qRed(b)), abs(qGreen(a)-qGreen(b)), abs(qBlue(a)-qBlue(b))});
}

Shot analyze(QImage image, bool crop) {
    image.setDevicePixelRatio(1);
    image.convertTo(QImage::Format_ARGB32);
    const int w = image.width(), h = image.height();
    // Median edge channels tolerate a line of text touching one side.
    QList<QRgb> edge;
    for (int i = 0; i < 64; ++i) {
        int x = i*(w-1)/63, y = i*(h-1)/63;
        edge << image.pixel(x,0) << image.pixel(x,h-1) << image.pixel(0,y) << image.pixel(w-1,y);
    }
    auto median = [&](int shift) {
        QList<int> values;
        for (QRgb p : edge) values << int((p >> shift) & 255);
        std::sort(values.begin(), values.end());
        return values[values.size()/2];
    };
    QRgb paper = qRgb(median(16), median(8), median(0));
    bool uniform = std::count_if(edge.begin(), edge.end(), [paper](QRgb p) {
        return qAlpha(p) == 255 && difference(p,paper) <= 8;
    }) >= 180;
    QRect bounds = image.rect();
    if (crop && uniform) {
        int left = w, right = -1, top = h, bottom = -1;
        for (int y = 0; y < h; ++y) {
            const auto line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
            for (int x = 0; x < w; ++x) {
                if (difference(line[x],paper) <= 8 || !qAlpha(line[x])) continue;
                left = qMin(left,x);
                right = qMax(right,x);
                top = qMin(top,y);
                bottom = y;
            }
        }
        if (right >= left) bounds = QRect(QPoint(left,top), QPoint(right,bottom));
    }
    return {image,bounds,paper,uniform};
}
}

Composition compose(const QList<QUrl> &urls, bool crop) {
    QList<Shot> shots;
    int width = 0;
    qint64 height = 2*margin, pixels = 0;
    const auto tooLarge = [] {
        return Composition{{},{},QObject::tr("Select fewer or smaller screenshots.")};
    };
    for (const auto &url : urls) {
        QImageReader reader(url.toLocalFile());
        const QSize size = reader.size();
        pixels += qint64(size.width()) * size.height();
        if (pixels > pixelLimit) return tooLarge();
        QImage image = reader.read();
        if (image.isNull() || image.size() != size)
            return {{},{},QObject::tr("Cannot read %1").arg(url.fileName())};
        Shot shot = analyze(image,crop);
        width = qMax(width, shot.bounds.width());
        height += shot.bounds.height() + (shots.isEmpty() ? 0 : gap);
        shots << shot;
    }
    if (shots.isEmpty()) return {};
    width += 2*margin;
    if (height * width > pixelLimit) return tooLarge();
    Composition result;
    result.image = QImage(width, int(height), QImage::Format_ARGB32_Premultiplied);
    if (result.image.isNull()) return {{},{},QObject::tr("Not enough memory.")};

    // Choose the most common edge color, independent of the screenshot widths.
    QRgb paper = shots.first().paper;
    int best = 0;
    for (const auto &candidate : std::as_const(shots)) {
        const int count = std::count_if(shots.cbegin(),shots.cend(),[&](const Shot &s) {
            return s.uniform && s.paper == candidate.paper;
        });
        if (count > best) { best = count; paper = candidate.paper; }
    }
    result.image.fill(paper);
    QPainter painter(&result.image);
    int y = margin;
    for (int i = 0; i < shots.size(); ++i) {
        auto &shot = shots[i];
        const int start = i ? y : 0;
        if (i) {
            QColor ink = qGray(paper) > 128 ? Qt::black : Qt::white;
            ink.setAlpha(65);
            painter.fillRect(margin+5,y+2,2,gap-4,ink);
            y += gap;
        }
        // Only normalize near-identical papers. Preserve contrasting themes and
        // code block fills so that their text remains readable.
        if (crop && shot.uniform && shot.paper != paper && difference(shot.paper,paper) <= 16) {
            for (int row = shot.bounds.top(); row <= shot.bounds.bottom(); ++row) {
                auto line = reinterpret_cast<QRgb *>(shot.image.scanLine(row));
                for (int x = shot.bounds.left(); x <= shot.bounds.right(); ++x)
                    if (line[x] == shot.paper) line[x] = paper;
            }
        }
        painter.drawImage(QPoint(margin,y), shot.image, shot.bounds);
        y += shot.bounds.height();
        result.rows << QRect(0,start,width,y-start + (i == shots.size()-1 ? margin : 0));
    }
    painter.end();
    return result;
}
