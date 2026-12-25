#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QVariantMap>
#include <QVariantList>
#include <QString>

#include "../models/Recipe.h"
#include "../repositories/RecipeRepository.h"
#include "../repositories/FavoriteRepository.h"
#include "../repositories/AllergenRepository.h"
#include "../repositories/IngredientRepository.h"

class RecipeListModel : public QAbstractListModel
{
    Q_OBJECT

public:

    enum RecipeRoles {
        IdRole = Qt::UserRole + 1,
        TitleRole,
        DescriptionRole,
        CookingTimeRole,
        DifficultyRole,
        ServingsRole,
        CaloriesRole,
        ProteinsRole,
        FatsRole,
        CarbohydratesRole,
        ImagePathRole
    };

    explicit RecipeListModel(
        RecipeRepository *repository,
        FavoriteRepository *favoriteRepository,
        AllergenRepository *allergenRepository,
        IngredientRepository *ingredientRepository,
        QObject *parent = nullptr
    );

    // Основные методы модели

    int rowCount(
        const QModelIndex &parent = QModelIndex()
    ) const override;

    QVariant data(
        const QModelIndex &index,
        int role = Qt::DisplayRole
    ) const override;

    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void reload();

    // Рецепты

    Q_INVOKABLE QVariantMap getRecipe(
        int recipeId
    ) const;

    Q_INVOKABLE QVariantList getIngredients(
        int recipeId
    ) const;

    Q_INVOKABLE int createRecipe(
        const QVariantMap &recipeData,
        const QVariantList &ingredients
    );

    Q_INVOKABLE bool updateRecipe(
        int recipeId,
        const QVariantMap &recipeData,
        const QVariantList &ingredients
    );

    Q_INVOKABLE bool deleteRecipe(int recipeId);

    Q_INVOKABLE QString lastError() const;

    // Избранное

    Q_INVOKABLE bool isFavorite(
        int recipeId
    ) const;

    Q_INVOKABLE bool toggleFavorite(
        int recipeId
    );

    Q_INVOKABLE QVariantList getFavorites() const;

    // Управление ингредиентами

    Q_INVOKABLE QVariantList getAllIngredients() const;

    Q_INVOKABLE QVariantList getIngredientCategories() const;

    Q_INVOKABLE QVariantMap getIngredient(
        int ingredientId
    ) const;

    Q_INVOKABLE int createIngredient(
        const QString &name,
        const QString &category,
        const QVariantList &allergenIds,
        bool addToUserProducts
    );

    Q_INVOKABLE bool updateIngredient(
        int ingredientId,
        const QString &name,
        const QString &category,
        const QVariantList &allergenIds
    );

    Q_INVOKABLE bool deleteIngredient(
        int ingredientId
    );

    Q_INVOKABLE int getIngredientUsageCount(
        int ingredientId
    ) const;

    // Продукты пользователя

    Q_INVOKABLE QVariantList getUserIngredients() const;

    Q_INVOKABLE bool addUserIngredient(
        int ingredientId
    );

    Q_INVOKABLE bool removeUserIngredient(
        int ingredientId
    );

    Q_INVOKABLE QVariantList getMissingIngredients(
        int recipeId
    ) const;

    Q_INVOKABLE void filterRecipes(
        bool requireAll
    );

    // Поиск, фильтрация и сортировка

    Q_INVOKABLE QVariantList getAllCategories() const;

    Q_INVOKABLE void applyFilters(
        const QString &searchText,
        int categoryId,
        int minCookingTime,
        int maxCookingTime,
        const QString &difficulty,
        const QString &sortBy
    );

    Q_INVOKABLE void clearFilter();

    // Аллергены

    Q_INVOKABLE QVariantList getAllAllergens() const;

    Q_INVOKABLE QVariantList getUserAllergens() const;

    Q_INVOKABLE bool isUserAllergen(
        int allergenId
    ) const;

    Q_INVOKABLE bool addUserAllergen(
        int allergenId
    );

    Q_INVOKABLE bool removeUserAllergen(
        int allergenId
    );

    Q_INVOKABLE bool toggleUserAllergen(
        int allergenId
    );

    Q_INVOKABLE QVariantList getIngredientAllergens(
        int ingredientId
    ) const;

    Q_INVOKABLE QVariantList getRecipeAllergens(
        int recipeId
    ) const;

    Q_INVOKABLE bool hasExcludedAllergens(
        int recipeId
    ) const;

signals:

    void favoritesChanged();
    void ingredientsChanged();
    void recipesChanged();
    void allergensChanged();

private:

    RecipeRepository *m_repository;
    FavoriteRepository *m_favoriteRepository;
    AllergenRepository *m_allergenRepository;
    IngredientRepository *m_ingredientRepository;

    QString m_lastError;

    void refreshProductFilter();

    bool parseRecipeData(
        const QVariantMap &recipeData,
        const QVariantList &ingredients,
        Recipe &recipe,
        QList<RecipeIngredient> &parsedIngredients
    );

    QList<Recipe> m_recipes;

    // Фильтрация по продуктам

    QList<int> m_selectedIngredientIds;

    bool m_productFilterActive = false;
    bool m_requireAllIngredients = false;

    // Поиск, фильтры и сортировка

    QString m_searchText;
    int m_categoryId = -1;
    int m_minCookingTime = 0;
    int m_maxCookingTime = 0;
    QString m_difficulty;
    QString m_sortBy = "title";
};