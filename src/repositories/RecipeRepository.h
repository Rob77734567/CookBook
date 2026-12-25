#pragma once

#include "../models/Recipe.h"
#include "../models/RecipeIngredient.h"

#include <QList>
#include <QSqlDatabase>
#include <QString>
#include <QVariantList>

#include <optional>

class RecipeRepository
{
public:
    explicit RecipeRepository(
        const QSqlDatabase &database
    );

    // Работа с рецептами
    QList<Recipe> getAll() const;

    std::optional<Recipe> getById(int id) const;

    bool add(const Recipe &recipe);

    bool update(const Recipe &recipe);

    bool remove(int id);

    // Создание рецепта вместе с ингредиентами
    int addWithIngredients(
        const Recipe &recipe,
        const QList<RecipeIngredient> &ingredients
    );

    // Обновление рецепта вместе с ингредиентами
    bool updateWithIngredients(
        const Recipe &recipe,
        const QList<RecipeIngredient> &ingredients
    );

    // Получение последней ошибки
    QString lastError() const;

    // Работа с ингредиентами рецепта
    QList<RecipeIngredient> getIngredients(
        int recipeId
    ) const;

    // Справочник продуктов
    QVariantList getAllIngredients() const;

    // Продукты пользователя
    QVariantList getUserIngredients() const;

    bool addUserIngredient(int ingredientId);

    bool removeUserIngredient(int ingredientId);

    // Фильтрация по имеющимся продуктам
    QList<Recipe> getByIngredients(
        const QList<int> &ingredientIds,
        bool requireAll
    ) const;

    // Получение недостающих продуктов
    QVariantList getMissingIngredients(
        int recipeId,
        const QList<int> &availableIngredientIds
    ) const;

    // Получение категорий
    QVariantList getAllCategories() const;

    // Поиск и фильтрация рецептов
    QList<Recipe> getFilteredRecipes(
        const QString &searchText,
        int categoryId,
        int minCookingTime,
        int maxCookingTime,
        const QString &difficulty,
        const QString &sortBy
    ) const;

private:
    QSqlDatabase m_database;

    QString m_lastError;

    // Добавление записи рецепта без транзакции
    int insertRecipe(const Recipe &recipe);

    // Сохранение состава рецепта
    bool saveIngredients(
        int recipeId,
        const QList<RecipeIngredient> &ingredients
    );

    // Проверка данных рецепта и ингредиентов
    bool validateRecipe(
        const Recipe &recipe,
        const QList<RecipeIngredient> &ingredients
    );
};