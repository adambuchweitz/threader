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
    auto job = new QFutureWatcher<QVariantMap>(this);
    connect(job, &QFutureWatcher<QVariantMap>::finished, this, [this,job,id=++revision] {
        job->deleteLater();
        if (id != revision) return;
        lines = job->result();
        emit linesChanged();
    });
    job->setFuture(QtConcurrent::run([files=shots] {
        QVariantMap result;
        for (const auto &shot : files) {
            auto url = shot.toMap()["url"].toUrl();
            result.insert(url.toString(), countLines(url));
        }
        return result;
    }));
}

QVariantList Backend::rows() const {
    QVariantList list;
    for (const QRect &rect : current.rows)
        list << QVariantMap{{"image", current.image}, {"slice", rect}};
    return list;
}

void Backend::arrange(const QList<QUrl> &urls, bool autoCrop, bool mergeRows) {
    merge = mergeRows;
    selection = urls;
    crop = autoCrop;
    if (rendering) return;
    if (urls.isEmpty()) {
        current = {};
        emit rendered();
        emit busyChanged();
        return;
    }
    rendering = true;
    emit busyChanged();
    auto job = new QFutureWatcher<Composition>(this);
    auto lock = std::make_shared<QEventLoopLocker>();
    connect(job, &QFutureWatcher<Composition>::finished, this, [this, job, urls, autoCrop, mergeRows, lock] {
        job->deleteLater();
        rendering = false;
        // Coalesce rapid clicks into one new render of the latest selection.
        if (selection != urls || crop != autoCrop || merge != mergeRows) {
            arrange(selection, crop, merge);
            return;
        }
        current = job->result();
        emit rendered();
        emit busyChanged();
        if (!current.error.isEmpty()) emit message(current.error);
    });
    job->setFuture(QtConcurrent::run(compose, urls, autoCrop, mergeRows));
}

void Backend::output(bool save) {
    if (busy() || current.image.isNull()) return;
    if (!save) {
        QGuiApplication::clipboard()->setImage(current.image);
        emit message(tr("Image copied"));
        return;
    }
    working = true;
    emit busyChanged();
    auto job = new QFutureWatcher<QString>(this);
    auto lock = std::make_shared<QEventLoopLocker>();
    connect(job, &QFutureWatcher<QString>::finished, this, [this, job, lock] {
        working = false;
        emit busyChanged();
        emit message(job->result());
        job->deleteLater();
    });
    job->setFuture(QtConcurrent::run([image = current.image]() {
        QDir dir(pictures() + "/Threads");
        const QString path = dir.filePath(QDateTime::currentDateTime().toString("'Thread-'yyyyMMdd-HHmmss-zzz'.png'"));
        QSaveFile file(path);
        file.setDirectWriteFallback(false);
        if (!dir.mkpath(".") || !file.open(QIODevice::WriteOnly) || !image.save(&file, "PNG") || !file.commit())
            return tr("Could not save %1").arg(path);
        return tr("Saved %1").arg(path);
    }));
}
