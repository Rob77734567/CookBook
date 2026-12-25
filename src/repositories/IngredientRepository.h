#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QList>
#include <QVariantList>
#include <QVariantMap>

class IngredientRepository
{
public:
    explicit IngredientRepository(
        const QSqlDatabase &database
    );

    // Получение всех ингредиентов
    QVariantList getAll() const;

    // Получение ингредиента по ID
    QVariantMap getById(int ingredientId) const;

    // Получение существующих категорий
    QVariantList getAllCategories() const;

    // Проверка существования ингредиента
    bool exists(const QString &name) const;

    // Добавление нового ингредиента
    int add(
        const QString &name,
        const QString &category,
        const QList<int> &allergenIds,
        bool addToUserProducts = false
    );

    // Редактирование ингредиента
    bool update(
        int ingredientId,
        const QString &name,
        const QString &category,
        const QList<int> &allergenIds
    );

    // Удаление ингредиента
    bool remove(int ingredientId);

    // Количество рецептов с этим ингредиентом
    // Возвращает -1 при ошибке запроса
    int getUsageCount(int ingredientId) const;

    // Получение текста последней ошибки
    QString lastError() const;

private:
    QSqlDatabase m_database;

    QString m_lastError;
};