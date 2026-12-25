#include "ImageManager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QStandardPaths>
#include <QUuid>
#include <QRegularExpression>
#include <QImage>

ImageManager::ImageManager(QObject *parent)
    : QObject(parent)
{
}

QString ImageManager::imagesDirectory() const
{
    const QString root = QStandardPaths::writableLocation(
        QStandardPaths::AppDataLocation);
    return root.isEmpty() ? QString() : QDir(root).filePath("images");
}

QString ImageManager::managedFilePath(const QString &imagePath) const
{
    static const QRegularExpression pattern(
        QStringLiteral("\\Aimages/[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}\\.(jpg|png|webp)\\z"));
    if (!pattern.match(imagePath).hasMatch())
        return {};

    const QString directory = imagesDirectory();
    if (directory.isEmpty() || QFileInfo(directory).isSymLink())
        return {};

    const QString path = QDir(directory).filePath(QFileInfo(imagePath).fileName());
    if (QFileInfo(path).isSymLink())
        return {};
    return path;
}

QString ImageManager::importImage(const QUrl &sourceUrl)
{
    m_lastError.clear();
    if (!sourceUrl.isLocalFile()) {
        m_lastError = QStringLiteral("Выберите локальный файл изображения.");
        return {};
    }

    const QString source = sourceUrl.toLocalFile();
    const QFileInfo info(source);
    if (!info.isFile() || !info.isReadable() || info.size() > 25 * 1024 * 1024) {
        m_lastError = QStringLiteral("Файл недоступен или превышает 25 МБ.");
        return {};
    }

    QImageReader reader(source);
    reader.setDecideFormatFromContent(true);
    reader.setAutoTransform(true);
    QByteArray format = reader.format().toLower();
    if (format == "jpeg") format = "jpg";
    if (format != "jpg" && format != "png" && format != "webp") {
        m_lastError = QStringLiteral("Поддерживаются только JPEG, PNG и WebP.");
        return {};
    }
    const QSize size = reader.size();
    if (!size.isValid() || qint64(size.width()) * size.height() > 40000000) {
        m_lastError = QStringLiteral("Недопустимый размер изображения (максимум 40 Мп).");
        return {};
    }
    if (reader.read().isNull()) {
        m_lastError = QStringLiteral("Не удалось прочитать изображение: ") + reader.errorString();
        return {};
    }

    const QString directory = imagesDirectory();
    if (directory.isEmpty() || QFileInfo(directory).isSymLink() || !QDir().mkpath(directory)) {
        m_lastError = QStringLiteral("Не удалось создать папку изображений.");
        return {};
    }
    const QString relativePath = QStringLiteral("images/")
        + QUuid::createUuid().toString(QUuid::WithoutBraces)
        + QStringLiteral(".") + QString::fromLatin1(format);
    const QString destination = managedFilePath(relativePath);
    if (destination.isEmpty() || QFileInfo::exists(destination) || !QFile::copy(source, destination)) {
        m_lastError = QStringLiteral("Не удалось скопировать фотографию.");
        return {};
    }
    return relativePath;
}

QUrl ImageManager::imageUrl(const QString &imagePath) const
{
    const QString path = managedFilePath(imagePath);
    if (path.isEmpty() || !QFileInfo(path).isFile())
        return {};
    return QUrl::fromLocalFile(path);
}

bool ImageManager::removeImage(const QString &imagePath)
{
    m_lastError.clear();
    if (imagePath.isEmpty()) return true;
    const QString path = managedFilePath(imagePath);
    if (path.isEmpty()) {
        m_lastError = QStringLiteral("Недопустимый путь к фотографии.");
        return false;
    }
    if (!QFileInfo::exists(path)) return true;
    if (!QFileInfo(path).isFile() || !QFile::remove(path)) {
        m_lastError = QStringLiteral("Не удалось удалить фотографию.");
        return false;
    }
    return true;
}

QString ImageManager::lastError() const
{
    return m_lastError;
}
