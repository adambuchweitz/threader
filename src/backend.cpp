#include "backend.h"
#include <QClipboard>
#include <QDir>
#include <QEventLoopLocker>
#include <QFileSystemWatcher>
#include <QFutureWatcher>
#include <QGuiApplication>
#include <QImageReader>
#include <QPainter>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QtConcurrentRun>

static QString pictures() {
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
}

Backend::Backend(QString path)
    : folder(path.isEmpty() ? pictures() + "/Screenshots" : path) {
    auto watcher = new QFileSystemWatcher(this);
    auto timer = new QTimer(this);
    timer->setSingleShot(true);
    connect(watcher, &QFileSystemWatcher::directoryChanged, this, [timer] { timer->start(350); });
    connect(timer, &QTimer::timeout, this, &Backend::refresh);
    watcher->addPath(folder);
    refresh();
}

void Backend::refresh() {
    shots.clear();
    QDir dir(folder);
    for (const auto &file : dir.entryInfoList({"*.png", "*.jpg", "*.jpeg", "*.webp"}, QDir::Files, QDir::Time)) {
        const QSize size = QImageReader(file.filePath()).size();
        if (size.isEmpty()) continue;
        shots.append(QVariantMap{{"url", QUrl::fromLocalFile(file.filePath())},
                                 {"date", file.lastModified()}, {"w", size.width()}, {"h", size.height()}});
        if (shots.size() == 10) break;
    }
    emit refreshed();
}

QImage Backend::stitch(const QList<QUrl> &urls, QString &error) {
    int width = 0;
    qint64 height = 0;
    QList<QSize> sizes;
    for (const auto &url : urls) {
        const auto size = QImageReader(url.toLocalFile()).size();
        if (size.isEmpty()) {
            error = tr("Cannot read %1").arg(url.fileName());
            return {};
        }
        sizes << size;
        width = qMax(width, size.width());
        height += size.height();
    }
    if (!width || height > 100000000 / width) {
        error = tr("Select fewer or smaller screenshots.");
        return {};
    }
    QImage result(width, int(height), QImage::Format_ARGB32_Premultiplied);
    if (result.isNull()) {
        error = tr("Not enough memory.");
        return {};
    }
    result.fill(Qt::transparent);
    QPainter painter(&result);
    int y = 0;
    for (int i = 0; i < urls.size(); ++i) {
        QImage image(urls[i].toLocalFile());
        if (image.isNull() || image.size() != sizes[i]) {
            error = tr("Cannot read %1").arg(urls[i].fileName());
            return {};
        }
        image.setDevicePixelRatio(1);
        painter.drawImage((width - image.width()) / 2, y, image);
        y += image.height();
    }
    painter.end();
    return result;
}

void Backend::output(const QList<QUrl> &urls, bool save) {
    if (working || urls.isEmpty()) return;
    working = true;
    emit busyChanged();
    using Result = QPair<QImage, QString>;
    auto job = new QFutureWatcher<Result>(this);
    auto lock = std::make_shared<QEventLoopLocker>();
    connect(job, &QFutureWatcher<Result>::finished, this, [this, job, lock] {
        const auto [image, status] = job->result();
        if (!image.isNull()) QGuiApplication::clipboard()->setImage(image);
        working = false;
        emit busyChanged();
        emit message(status);
        job->deleteLater();
    });
    job->setFuture(QtConcurrent::run([urls, save]() -> Result {
        QString error;
        const QImage image = stitch(urls, error);
        if (image.isNull()) return {{}, error};
        if (!save) return {image, tr("Image copied")};
        QDir dir(pictures() + "/Threads");
        const QString path = dir.filePath(QDateTime::currentDateTime().toString("'Thread-'yyyyMMdd-HHmmss-zzz'.png'"));
        QSaveFile file(path);
        file.setDirectWriteFallback(false);
        if (!dir.mkpath(".") || !file.open(QIODevice::WriteOnly) || !image.save(&file, "PNG") || !file.commit())
            return {{}, tr("Could not save %1").arg(path)};
        return {{}, tr("Saved %1").arg(path)};
    }));
}
