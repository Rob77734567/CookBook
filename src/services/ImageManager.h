#pragma once

#include <QObject>
#include <QString>
#include <QUrl>

class ImageManager : public QObject
{
    Q_OBJECT

public:
    explicit ImageManager(QObject *parent = nullptr);

    // Проверяет изображение и сохраняет его копию в папке приложения.
    // Возвращает относительный путь или пустую строку при ошибке.
    Q_INVOKABLE QString importImage(const QUrl &sourceUrl);

    // Преобразует сохранённый путь в URL для QML Image.source.
    Q_INVOKABLE QUrl imageUrl(const QString &imagePath) const;

    // Удаляет только управляемую приложением копию изображения.
    Q_INVOKABLE bool removeImage(const QString &imagePath);

    // Возвращает описание последней ошибки импорта или удаления.
    Q_INVOKABLE QString lastError() const;

private:
    QString imagesDirectory() const;
    QString managedFilePath(const QString &imagePath) const;

    QString m_lastError;
};
