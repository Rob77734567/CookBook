
#include "RecipeListModel.h"

#include <QDebug>
#include <QVariantMap>
#include <QVariantList>
#include <QSet>
#include <cmath>
#include <limits>

// =====================================================
// Конструктор
// =====================================================

RecipeListModel::RecipeListModel(
    RecipeRepository *repository,
    FavoriteRepository *favoriteRepository,
    AllergenRepository *allergenRepository,
    IngredientRepository *ingredientRepository,
    QObject *parent
)
    : QAbstractListModel(parent),
      m_repository(repository),
      m_favoriteRepository(favoriteRepository),
      m_allergenRepository(allergenRepository),
      m_ingredientRepository(ingredientRepository)
{
    reload();
}

// =====================================================
// Количество рецептов
// =====================================================

int RecipeListModel::rowCount(
    const QModelIndex &parent
) const
{
    if (parent.isValid()) {
        return 0;
    }

    return m_recipes.size();
}

// =====================================================
// Получение данных рецепта
// =====================================================

QVariant RecipeListModel::data(
    const QModelIndex &index,
    int role
) const
{
    if (!index.isValid() ||
        index.row() < 0 ||
        index.row() >= m_recipes.size()) {
        return {};
    }

    const Recipe &recipe = m_recipes.at(index.row());

    switch (role) {
    case IdRole:
        return recipe.id;

    case TitleRole:
        return recipe.title;

    case DescriptionRole:
        return recipe.description;

    case CookingTimeRole:
        return recipe.cookingTime;

    case DifficultyRole:
        return recipe.difficulty;

    case ServingsRole:
        return recipe.servings;

    case CaloriesRole:
        return recipe.calories;

    case ProteinsRole:
        return recipe.proteins;

    case FatsRole:
        return recipe.fats;

    case CarbohydratesRole:
        return recipe.carbohydrates;

    case ImagePathRole:
        return recipe.imagePath;

    default:
        return {};
    }
}

// =====================================================
// Названия ролей для QML
// =====================================================

QHash<int, QByteArray> RecipeListModel::roleNames() const
{
    return {
        {IdRole, "recipeId"},
        {TitleRole, "title"},
        {DescriptionRole, "description"},
        {CookingTimeRole, "cookingTime"},
        {DifficultyRole, "difficulty"},
        {ServingsRole, "servings"},
        {CaloriesRole, "calories"},
        {ProteinsRole, "proteins"},
        {FatsRole, "fats"},
        {CarbohydratesRole, "carbohydrates"},
        {ImagePathRole, "imagePath"}
    };
}

// =====================================================
// Вспомогательный метод обновления списка
// =====================================================

static QList<Recipe> intersectRecipes(
    const QList<Recipe> &source,
    const QList<Recipe> &allowed
)
{
    QSet<int> allowedIds;

    for (const Recipe &recipe : allowed) {
        allowedIds.insert(recipe.id);
    }

    QList<Recipe> result;

    for (const Recipe &recipe : source) {
        if (allowedIds.contains(recipe.id)) {
            result.append(recipe);
        }
    }

    return result;
}

// =====================================================
// Применение текущих фильтров
// =====================================================

void RecipeListModel::reload()
{
    QList<Recipe> recipes =
        m_repository->getFilteredRecipes(
            m_searchText,
            m_categoryId,
            m_minCookingTime,
            m_maxCookingTime,
            m_difficulty,
            m_sortBy
        );

    // Дополнительно применяем фильтр по продуктам
    if (m_productFilterActive) {
        const QList<Recipe> productRecipes =
            m_repository->getByIngredients(
                m_selectedIngredientIds,
                m_requireAllIngredients
            );

        recipes = intersectRecipes(
            recipes,
            productRecipes
        );
    }

    // Исключаем рецепты с выбранными аллергенами.
    const QVariantList excluded = getUserAllergens();
    QSet<int> excludedIds;
    for (const QVariant &item : excluded) {
        excludedIds.insert(item.toMap().value("id").toInt());
    }

    if (!excludedIds.isEmpty()) {
        QList<Recipe> allowed;
        for (const Recipe &recipe : recipes) {
            bool conflict = false;
            for (const QVariant &item : getRecipeAllergens(recipe.id)) {
                if (excludedIds.contains(item.toMap().value("id").toInt())) {
                    conflict = true;
                    break;
                }
            }
            if (!conflict) {
                allowed.append(recipe);
            }
        }
        recipes = allowed;
    }

    beginResetModel();

    m_recipes = recipes;

    endResetModel();

    emit recipesChanged();
}

// =====================================================
// Получение подробной информации о рецепте
// =====================================================

QVariantMap RecipeListModel::getRecipe(int id) const
{
    const auto recipe = m_repository->getById(id);

    if (!recipe.has_value()) {
        return {};
    }

    return {
        {"id", recipe->id},
        {"title", recipe->title},
        {"description", recipe->description},
        {"categoryId", recipe->categoryId},
        {"cookingTime", recipe->cookingTime},
        {"difficulty", recipe->difficulty},
        {"servings", recipe->servings},
        {"instructions", recipe->instructions},
        {"imagePath", recipe->imagePath},
        {"calories", recipe->calories},
        {"proteins", recipe->proteins},
        {"fats", recipe->fats},
        {"carbohydrates", recipe->carbohydrates}
    };
}

// =====================================================
// Получение ингредиентов рецепта
// =====================================================

QVariantList RecipeListModel::getIngredients(
    int recipeId
) const
{
    QVariantList result;

    const QList<RecipeIngredient> ingredients =
        m_repository->getIngredients(recipeId);

    for (const RecipeIngredient &ingredient : ingredients) {
        result.append(QVariantMap{
            {"id", ingredient.ingredientId},
            {"name", ingredient.name},
            {"amount", ingredient.amount},
            {"unit", ingredient.unit}
        });
    }

    return result;
}

// =====================================================
// Избранное
// =====================================================

bool RecipeListModel::isFavorite(int recipeId) const
{
    return m_favoriteRepository->isFavorite(recipeId);
}

bool RecipeListModel::toggleFavorite(int recipeId)
{
    const bool currentlyFavorite =
        m_favoriteRepository->isFavorite(recipeId);

    bool success = false;

    if (currentlyFavorite) {
        success = m_favoriteRepository->remove(recipeId);
    } else {
        success = m_favoriteRepository->add(recipeId);
    }

    if (!success) {
        return currentlyFavorite;
    }

    emit favoritesChanged();

    return m_favoriteRepository->isFavorite(recipeId);
}

QVariantList RecipeListModel::getFavorites() const
{
    QVariantList result;

    const QList<Recipe> recipes = m_repository->getAll();

    for (const Recipe &recipe : recipes) {
        if (!m_favoriteRepository->isFavorite(recipe.id)) {
            continue;
        }

        result.append(QVariantMap{
            {"id", recipe.id},
            {"title", recipe.title},
            {"description", recipe.description},
            {"cookingTime", recipe.cookingTime},
            {"difficulty", recipe.difficulty},
            {"calories", recipe.calories},
            {"imagePath", recipe.imagePath}
        });
    }

    return result;
}

// =====================================================
// Продукты пользователя
// =====================================================

QVariantList RecipeListModel::getAllIngredients() const
{
    return m_repository->getAllIngredients();
}

QVariantList RecipeListModel::getUserIngredients() const
{
    return m_repository->getUserIngredients();
}

bool RecipeListModel::addUserIngredient(int ingredientId)
{
    if (!m_repository->addUserIngredient(ingredientId)) {
        return false;
    }

    refreshProductFilter();
    emit ingredientsChanged();

    return true;
}

bool RecipeListModel::removeUserIngredient(int ingredientId)
{
    if (!m_repository->removeUserIngredient(ingredientId)) {
        return false;
    }

    refreshProductFilter();
    emit ingredientsChanged();

    return true;
}

// =====================================================
// Получение недостающих продуктов
// =====================================================

QVariantList RecipeListModel::getMissingIngredients(
    int recipeId
) const
{
    const QVariantList userIngredients =
        m_repository->getUserIngredients();

    QList<int> ingredientIds;

    for (const QVariant &item : userIngredients) {
        ingredientIds.append(
            item.toMap().value("id").toInt()
        );
    }

    return m_repository->getMissingIngredients(
        recipeId,
        ingredientIds
    );
}

// =====================================================
// Фильтрация по продуктам пользователя
// =====================================================

void RecipeListModel::filterRecipes(bool requireAll)
{
    const QVariantList userIngredients =
        m_repository->getUserIngredients();

    m_selectedIngredientIds.clear();

    for (const QVariant &item : userIngredients) {
        m_selectedIngredientIds.append(
            item.toMap().value("id").toInt()
        );
    }

    m_productFilterActive = true;
    m_requireAllIngredients = requireAll;

    reload();
}

// =====================================================
// Получение категорий
// =====================================================

QVariantList RecipeListModel::getAllCategories() const
{
    return m_repository->getAllCategories();
}

// =====================================================
// Применение поиска и фильтров
// =====================================================

void RecipeListModel::applyFilters(
    const QString &searchText,
    int categoryId,
    int minCookingTime,
    int maxCookingTime,
    const QString &difficulty,
    const QString &sortBy
)
{
    m_searchText = searchText;
    m_categoryId = categoryId;
    m_minCookingTime = minCookingTime;
    m_maxCookingTime = maxCookingTime;
    m_difficulty = difficulty;
    m_sortBy = sortBy;

    reload();
}

// =====================================================
// Сброс всех фильтров
// =====================================================

void RecipeListModel::clearFilter()
{
    m_searchText.clear();

    m_categoryId = -1;
    m_minCookingTime = 0;
    m_maxCookingTime = 0;

    m_difficulty.clear();
    m_sortBy = "title";

    m_selectedIngredientIds.clear();

    m_productFilterActive = false;
    m_requireAllIngredients = false;

    reload();
}

// =====================================================
// Аллергены
// =====================================================

QVariantList RecipeListModel::getAllAllergens() const
{
    return m_allergenRepository->getAllAllergens();
}

QVariantList RecipeListModel::getUserAllergens() const
{
    return m_allergenRepository->getUserAllergens();
}

bool RecipeListModel::isUserAllergen(int allergenId) const
{
    return m_allergenRepository->isUserAllergen(allergenId);
}

bool RecipeListModel::addUserAllergen(int allergenId)
{
    if (!m_allergenRepository->addUserAllergen(allergenId)) {
        return false;
    }

    reload();
    emit allergensChanged();
    return true;
}

bool RecipeListModel::removeUserAllergen(int allergenId)
{
    if (!m_allergenRepository->removeUserAllergen(allergenId)) {
        return false;
    }

    reload();
    emit allergensChanged();
    return true;
}

bool RecipeListModel::toggleUserAllergen(int allergenId)
{
    if (isUserAllergen(allergenId)) {
        return removeUserAllergen(allergenId);
    }
    return addUserAllergen(allergenId);
}

QVariantList RecipeListModel::getIngredientAllergens(int ingredientId) const
{
    return m_allergenRepository->getIngredientAllergens(ingredientId);
}

QVariantList RecipeListModel::getRecipeAllergens(int recipeId) const
{
    return m_allergenRepository->getRecipeAllergens(recipeId);
}

bool RecipeListModel::hasExcludedAllergens(int recipeId) const
{
    QSet<int> excludedIds;
    for (const QVariant &item : getUserAllergens()) {
        excludedIds.insert(item.toMap().value("id").toInt());
    }

    if (excludedIds.isEmpty()) {
        return false;
    }

    for (const QVariant &item : getRecipeAllergens(recipeId)) {
        if (excludedIds.contains(item.toMap().value("id").toInt())) {
            return true;
        }
    }

    return false;
}


// =====================================================
// Преобразование данных редактора QML
// =====================================================

static bool readInteger(const QVariant &value, int &result)
{
    bool ok = false;
    const double number = value.toDouble(&ok);
    if (!ok || !std::isfinite(number) || std::trunc(number) != number
        || number < std::numeric_limits<int>::min()
        || number > std::numeric_limits<int>::max()) {
        return false;
    }
    result = static_cast<int>(number);
    return true;
}

template <typename T>
static bool readNumber(const QVariant &value, T &result)
{
    bool ok = false;
    const double number = value.toDouble(&ok);
    if (!ok || !std::isfinite(number)
        || number < std::numeric_limits<T>::lowest()
        || number > std::numeric_limits<T>::max()) {
        return false;
    }
    result = static_cast<T>(number);
    return true;
}

bool RecipeListModel::parseRecipeData(
    const QVariantMap &recipeData,
    const QVariantList &ingredients,
    Recipe &recipe,
    QList<RecipeIngredient> &parsedIngredients
)
{
    recipe.title = recipeData.value("title").toString().simplified();
    recipe.description = recipeData.value("description").toString().trimmed();
    recipe.difficulty = recipeData.value("difficulty").toString().trimmed();
    recipe.instructions = recipeData.value("instructions").toString().trimmed();
    recipe.imagePath = recipeData.value("imagePath").toString();

    if (!readInteger(recipeData.value("categoryId"), recipe.categoryId)
        || !readInteger(recipeData.value("cookingTime"), recipe.cookingTime)
        || !readInteger(recipeData.value("servings"), recipe.servings)) {
        m_lastError = "Некорректная категория, время или количество порций.";
        return false;
    }

    if (!readNumber(recipeData.value("calories", 0), recipe.calories)
        || !readNumber(recipeData.value("proteins", 0), recipe.proteins)
        || !readNumber(recipeData.value("fats", 0), recipe.fats)
        || !readNumber(recipeData.value("carbohydrates", 0), recipe.carbohydrates)) {
        m_lastError = "Введите корректные значения КБЖУ.";
        return false;
    }

    parsedIngredients.clear();
    for (const QVariant &item : ingredients) {
        const QVariantMap data = item.toMap();
        RecipeIngredient ingredient{};
        if (!readInteger(data.value("id"), ingredient.ingredientId)
            || !readNumber(data.value("amount"), ingredient.amount)) {
            m_lastError = "Некорректный ингредиент или его количество.";
            return false;
        }
        ingredient.name = data.value("name").toString();
        ingredient.unit = data.value("unit").toString().trimmed();
        parsedIngredients.append(ingredient);
    }
    return true;
}

// =====================================================
// CRUD рецептов
// =====================================================

int RecipeListModel::createRecipe(
    const QVariantMap &recipeData,
    const QVariantList &ingredients
)
{
    m_lastError.clear();
    Recipe recipe{};
    QList<RecipeIngredient> parsedIngredients;
    if (!parseRecipeData(recipeData, ingredients, recipe, parsedIngredients)) {
        return -1;
    }
    const int id = m_repository->addWithIngredients(recipe, parsedIngredients);
    if (id <= 0) {
        m_lastError = m_repository->lastError();
        return -1;
    }
    reload();
    return id;
}

bool RecipeListModel::updateRecipe(
    int recipeId,
    const QVariantMap &recipeData,
    const QVariantList &ingredients
)
{
    m_lastError.clear();
    const auto existing = m_repository->getById(recipeId);
    if (!existing.has_value()) {
        m_lastError = "Рецепт не найден.";
        return false;
    }
    Recipe recipe = *existing;
    QList<RecipeIngredient> parsedIngredients;
    if (!parseRecipeData(recipeData, ingredients, recipe, parsedIngredients)) {
        return false;
    }
    recipe.id = recipeId;
    if (!recipeData.contains("imagePath")) {
        recipe.imagePath = existing->imagePath;
    }
    if (!m_repository->updateWithIngredients(recipe, parsedIngredients)) {
        m_lastError = m_repository->lastError();
        return false;
    }
    reload();
    emit favoritesChanged();
    return true;
}

bool RecipeListModel::deleteRecipe(int recipeId)
{
    m_lastError.clear();
    if (!m_repository->remove(recipeId)) {
        m_lastError = m_repository->lastError();
        return false;
    }
    reload();
    emit favoritesChanged();
    return true;
}

QString RecipeListModel::lastError() const
{
    return m_lastError;
}

// =====================================================
// Создание пользовательских ингредиентов
// =====================================================

QVariantList RecipeListModel::getIngredientCategories() const
{
    return m_ingredientRepository->getAllCategories();
}

int RecipeListModel::createIngredient(
    const QString &name,
    const QString &category,
    const QVariantList &allergenIds,
    bool addToUserProducts
)
{
    m_lastError.clear();
    QList<int> ids;
    for (const QVariant &item : allergenIds) {
        int id = -1;
        if (!readInteger(item, id) || id <= 0) {
            m_lastError = "Некорректный идентификатор аллергена.";
            return -1;
        }
        ids.append(id);
    }
    const int id = m_ingredientRepository->add(
        name, category, ids, addToUserProducts
    );
    if (id <= 0) {
        m_lastError = m_ingredientRepository->lastError();
        return -1;
    }
    if (addToUserProducts) {
        refreshProductFilter();
    }
    emit ingredientsChanged();
    return id;
}

// =====================================================
// Обновление активного фильтра по продуктам
// =====================================================

void RecipeListModel::refreshProductFilter()
{
    if (m_productFilterActive) {
        filterRecipes(m_requireAllIngredients);
    }
}

// =====================================================
// Редактирование и удаление ингредиентов
// =====================================================

QVariantMap RecipeListModel::getIngredient(int ingredientId) const
{
    return m_ingredientRepository->getById(ingredientId);
}

int RecipeListModel::getIngredientUsageCount(int ingredientId) const
{
    return m_ingredientRepository->getUsageCount(ingredientId);
}

bool RecipeListModel::updateIngredient(
    int ingredientId,
    const QString &name,
    const QString &category,
    const QVariantList &allergenIds
)
{
    m_lastError.clear();
    QList<int> ids;

    for (const QVariant &item : allergenIds) {
        int id = -1;
        if (!readInteger(item, id) || id <= 0) {
            m_lastError = "Некорректный идентификатор аллергена.";
            return false;
        }
        ids.append(id);
    }

    if (!m_ingredientRepository->update(
            ingredientId, name, category, ids)) {
        m_lastError = m_ingredientRepository->lastError();
        return false;
    }

    // Пересчитываем каталог с учётом изменённых аллергенов.
    reload();
    emit ingredientsChanged();
    emit allergensChanged();
    return true;
}

bool RecipeListModel::deleteIngredient(int ingredientId)
{
    m_lastError.clear();

    // Репозиторий проверяет наличие связанных рецептов.
    if (!m_ingredientRepository->remove(ingredientId)) {
        m_lastError = m_ingredientRepository->lastError();
        return false;
    }

    // Удалённый ингредиент мог находиться в продуктах пользователя.
    if (m_productFilterActive) {
        refreshProductFilter();
    } else {
        reload();
    }

    emit ingredientsChanged();
    emit allergensChanged();
    return true;
}
