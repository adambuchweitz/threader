#include "composition.h"
#include <QImageReader>
#include <QPainter>
#include <QPainterPath>
#include <QCoreApplication>

ThreadSlice::ThreadSlice() {
    connect(this, &ThreadSlice::changed, this, [this] { update(); });
}

void ThreadSlice::paint(QPainter *painter) {
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    painter->setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;
    // Clip away the export canvas baked into the rounded corners on dark desktops.
    if (slice.isEmpty()) return;
    const qreal scaledCorner = 18.0 * width() / slice.width();
    const qreal radius = qMax(scaledCorner, qMin(12.0, qMin(width(), height()) / 4));
    clip.addRoundedRect(boundingRect(), radius, radius);
    painter->setClipPath(clip);
    painter->drawImage(boundingRect(), image, slice);
}

namespace {
constexpr int margin = 20;
constexpr int gap = 32;
constexpr int outer = gap;

void drawShadow(QPainter &painter, const QRect &card) {
    // Expand the same translucent layers used by the preview at export resolution.
    const qreal scale = qBound(1.0, card.width()/560.0, 2.5);
    painter.setBrush(QColor(16,33,60,6));
    for (int layer = 1; layer <= 5; ++layer) {
        const qreal spread = layer * scale;
        const QRectF shadow = QRectF(card).adjusted(-spread,0.15*spread,spread,1.65*spread);
        painter.drawRoundedRect(shadow,18+spread,18+spread);
    }
}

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

// Ignore blank side margins when comparing captures made at different widths.
QList<QByteArrayView> scanRows(const Shot &shot) {
    QList<QByteArrayView> rows;
    for (int y = shot.bounds.top(); y <= shot.bounds.bottom(); ++y) {
        const auto line = reinterpret_cast<const QRgb *>(shot.image.constScanLine(y));
        int a = shot.bounds.left(), b = shot.bounds.right();
        while (a <= b && difference(line[a],shot.paper) <= 8) ++a;
        while (b >= a && difference(line[b],shot.paper) <= 8) --b;
        rows << QByteArrayView(reinterpret_cast<const char *>(line+a), (b-a+1)*4);
    }
    return rows;
}

void mergeOverlap(const Shot &previous, Shot &next) {
    if (!previous.uniform || !next.uniform || previous.paper != next.paper) return;
    auto before = scanRows(previous);
    auto after = scanRows(next);
    while (!before.isEmpty() && before.last().isEmpty()) before.removeLast();
    int start = 0;
    while (start < after.size() && after[start].isEmpty()) ++start;
    // Require a substantial, varied match. A shared divider alone is ambiguous.
    for (int n = qMin(before.size(), after.size()-start); n >= 12; --n) {
        int ink = 0, changes = 0;
        int i = 0;
        for (; i < n; ++i) {
            auto row = after[start+i];
            if (row != before[before.size()-n+i]) break;
            if (!row.isEmpty()) ++ink;
            if (i && row != after[start+i-1]) ++changes;
        }
        if (i != n || ink < 10 || changes < 6) continue;
        int cut = start + n;
        while (cut < after.size() && after[cut].isEmpty()) ++cut;
        if (cut < after.size()) next.bounds.setTop(next.bounds.top()+cut);
        return;
    }
}
}

int countLines(const QUrl &url) {
    QImage image(url.toLocalFile());
    if (image.isNull()) return 0;
    auto shot = analyze(image,false);
    if (!shot.uniform) return 0;
    int count = 0, last = -10;
    const auto rows = scanRows(shot);
    for (int i = 0; i < rows.size(); ++i) {
        if (rows[i].size() < 12) continue;
        if (i-last > 3) ++count;
        last = i;
    }
    return count;
}

Composition compose(const QList<QUrl> &urls, bool crop, bool merge) {
    QList<Shot> shots;
    int width = 0;
    qint64 height = 0, pixels = 0;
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
        if (merge && !shots.isEmpty()) mergeOverlap(shots.last(),shot);
        width = qMax(width, shot.bounds.width());
        height += shot.bounds.height() + 2*margin + (shots.isEmpty() ? 0 : gap);
        shots << shot;
    }
    if (shots.isEmpty()) return {};
    width += 2*margin;
    const int cardWidth = width;
    width += 2*outer;
    height += 2*outer;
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
    result.image.fill(qRgb(238,243,249));
    QPainter painter(&result.image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    int y = outer;
    for (int i = 0; i < shots.size(); ++i) {
        auto &shot = shots[i];
        if (i) {
            painter.fillRect(QRectF((width-5)/2.0,y,5,gap),QColor("#344260"));
            y += gap;
        }
        const QRect card(outer,y,cardWidth,shot.bounds.height()+2*margin);
        drawShadow(painter,card);
        const bool contrasting = shot.uniform && difference(shot.paper,paper) > 16;
        painter.setBrush(QColor::fromRgb(contrasting ? shot.paper : paper));
        painter.drawRoundedRect(card,18,18);
        // Only normalize near-identical papers. Preserve contrasting themes and
        // code block fills so that their text remains readable.
        if (crop && shot.uniform && shot.paper != paper && difference(shot.paper,paper) <= 16) {
            for (int row = shot.bounds.top(); row <= shot.bounds.bottom(); ++row) {
                auto line = reinterpret_cast<QRgb *>(shot.image.scanLine(row));
                for (int x = shot.bounds.left(); x <= shot.bounds.right(); ++x)
                    if (line[x] == shot.paper) line[x] = paper;
            }
        }
        painter.drawImage(card.topLeft()+QPoint(margin,margin), shot.image, shot.bounds);
        result.rows << card;
        y += card.height();
    }
    painter.end();
    return result;
}
