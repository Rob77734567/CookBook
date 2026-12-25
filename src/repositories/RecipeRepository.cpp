
#include "RecipeRepository.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QVariantMap>
#include <QDebug>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <QSet>

// =====================================================
// Преобразование SQL-записи в Recipe
// =====================================================

static Recipe readRecipe(const QSqlQuery &query)
{
    Recipe recipe;

    recipe.id = query.value("id").toInt();
    recipe.title = query.value("title").toString();
    recipe.description = query.value("description").toString();

    recipe.categoryId = query.value("category_id").isNull()
        ? -1
        : query.value("category_id").toInt();

    recipe.cookingTime = query.value("cooking_time").toInt();
    recipe.difficulty = query.value("difficulty").toString();
    recipe.servings = query.value("servings").toInt();

    recipe.instructions = query.value("instructions").toString();
    recipe.imagePath = query.value("image_path").toString();

    recipe.calories = query.value("calories").toDouble();
    recipe.proteins = query.value("proteins").toDouble();
    recipe.fats = query.value("fats").toDouble();
    recipe.carbohydrates = query.value("carbohydrates").toDouble();

    return recipe;
}

// =====================================================
// Конструктор
// =====================================================

RecipeRepository::RecipeRepository(
    const QSqlDatabase &database
)
    : m_database(database)
{
}

// =====================================================
// Получение всех рецептов
// =====================================================

QList<Recipe> RecipeRepository::getAll() const
{
    QList<Recipe> recipes;

    QSqlQuery query(m_database);

    if (!query.exec(R"(
        SELECT *
        FROM recipes
        ORDER BY title
    )")) {
        qCritical() << "Get recipes error:"
                    << query.lastError().text();
        return recipes;
    }

    while (query.next()) {
        recipes.append(readRecipe(query));
    }

    return recipes;
}

// =====================================================
// Получение рецепта по ID
// =====================================================

std::optional<Recipe> RecipeRepository::getById(int id) const
{
    QSqlQuery query(m_database);

    query.prepare(R"(
        SELECT *
        FROM recipes
        WHERE id = :id
    )");

    query.bindValue(":id", id);

    if (!query.exec()) {
        qCritical() << "Get recipe error:"
                    << query.lastError().text();
        return std::nullopt;
    }

    if (!query.next()) {
        return std::nullopt;
    }

    return readRecipe(query);
}

// =====================================================
// Добавление рецепта
// =====================================================

bool RecipeRepository::add(const Recipe &recipe)
{
    m_lastError.clear();
    return insertRecipe(recipe) > 0;
}

int RecipeRepository::insertRecipe(const Recipe &recipe)
{
    QSqlQuery query(m_database);

    query.prepare(R"(
        INSERT INTO recipes (
            title,
            description,
            category_id,
            cooking_time,
            difficulty,
            servings,
            instructions,
            image_path,
            calories,
            proteins,
            fats,
            carbohydrates
        )
        VALUES (
            :title,
            :description,
            :category_id,
            :cooking_time,
            :difficulty,
            :servings,
            :instructions,
            :image_path,
            :calories,
            :proteins,
            :fats,
            :carbohydrates
        )
    )");

    query.bindValue(":title", recipe.title);
    query.bindValue(":description", recipe.description);

    query.bindValue(
        ":category_id",
        recipe.categoryId < 0
            ? QVariant()
            : QVariant(recipe.categoryId)
    );

    query.bindValue(":cooking_time", recipe.cookingTime);
    query.bindValue(":difficulty", recipe.difficulty);
    query.bindValue(":servings", recipe.servings);

    query.bindValue(":instructions", recipe.instructions);
    query.bindValue(":image_path", recipe.imagePath);

    query.bindValue(":calories", recipe.calories);
    query.bindValue(":proteins", recipe.proteins);
    query.bindValue(":fats", recipe.fats);
    query.bindValue(":carbohydrates", recipe.carbohydrates);

    if (!query.exec()) {
        qCritical() << "Add recipe error:"
                    << query.lastError().text();
        m_lastError = "Не удалось добавить рецепт: " + query.lastError().text();
        return -1;
    }

    bool ok = false;
    const int id = query.lastInsertId().toInt(&ok);
    if (!ok || id <= 0) {
        m_lastError = "Не удалось получить ID рецепта.";
        return -1;
    }
    return id;
}

// =====================================================
// Обновление рецепта
// =====================================================

bool RecipeRepository::update(const Recipe &recipe)
{
    m_lastError.clear();
    if (recipe.id <= 0) {
        m_lastError = "Некорректный ID рецепта.";
        return false;
    }

    QSqlQuery query(m_database);

    query.prepare(R"(
        UPDATE recipes SET
            title = :title,
            description = :description,
            category_id = :category_id,
            cooking_time = :cooking_time,
            difficulty = :difficulty,
            servings = :servings,
            instructions = :instructions,
            image_path = :image_path,
            calories = :calories,
            proteins = :proteins,
            fats = :fats,
            carbohydrates = :carbohydrates
        WHERE id = :id
    )");

    query.bindValue(":id", recipe.id);
    query.bindValue(":title", recipe.title);
    query.bindValue(":description", recipe.description);

    query.bindValue(
        ":category_id",
        recipe.categoryId < 0
            ? QVariant()
            : QVariant(recipe.categoryId)
    );

    query.bindValue(":cooking_time", recipe.cookingTime);
    query.bindValue(":difficulty", recipe.difficulty);
    query.bindValue(":servings", recipe.servings);

    query.bindValue(":instructions", recipe.instructions);
    query.bindValue(":image_path", recipe.imagePath);

    query.bindValue(":calories", recipe.calories);
    query.bindValue(":proteins", recipe.proteins);
    query.bindValue(":fats", recipe.fats);
    query.bindValue(":carbohydrates", recipe.carbohydrates);

    if (!query.exec()) {
        qCritical() << "Update recipe error:"
                    << query.lastError().text();
        m_lastError = query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() <= 0) {
        m_lastError = "Рецепт не найден.";
        return false;
    }
    return true;
}

// =====================================================
// Удаление рецепта
// =====================================================

bool RecipeRepository::remove(int id)
{
    m_lastError.clear();
    QSqlQuery query(m_database);

    query.prepare(R"(
        DELETE FROM recipes
        WHERE id = :id
    )");

    query.bindValue(":id", id);

    if (!query.exec()) {
        qCritical() << "Remove recipe error:"
                    << query.lastError().text();
        m_lastError = query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() <= 0) {
        m_lastError = "Рецепт не найден.";
        return false;
    }
    return true;
}

// =====================================================
// Получение ингредиентов рецепта
// =====================================================

QList<RecipeIngredient> RecipeRepository::getIngredients(
    int recipeId
) const
{
    QList<RecipeIngredient> ingredients;

    QSqlQuery query(m_database);

    query.prepare(R"(
        SELECT
            ingredients.id,
            ingredients.name,
            recipe_ingredients.amount,
            recipe_ingredients.unit
        FROM recipe_ingredients
        JOIN ingredients
            ON ingredients.id = recipe_ingredients.ingredient_id
        WHERE recipe_ingredients.recipe_id = :recipeId
        ORDER BY ingredients.name
    )");

    query.bindValue(":recipeId", recipeId);

    if (!query.exec()) {
        qCritical() << "Get ingredients error:"
                    << query.lastError().text();
        return ingredients;
    }

    while (query.next()) {
        RecipeIngredient ingredient;

        ingredient.ingredientId = query.value(0).toInt();
        ingredient.name = query.value(1).toString();
        ingredient.amount = query.value(2).toDouble();
        ingredient.unit = query.value(3).toString();

        ingredients.append(ingredient);
    }

    return ingredients;
}

// =====================================================
// Получение всех продуктов
// =====================================================

QVariantList RecipeRepository::getAllIngredients() const
{
    QVariantList result;

    QSqlQuery query(m_database);

    if (!query.exec(R"(
        SELECT id, name, category
        FROM ingredients
        ORDER BY category, name
    )")) {
        qCritical() << "Get all ingredients error:"
                    << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.append(QVariantMap{
            {"id", query.value("id").toInt()},
            {"name", query.value("name").toString()},
            {"category", query.value("category").toString()}
        });
    }

    return result;
}

// =====================================================
// Получение продуктов пользователя
// =====================================================

QVariantList RecipeRepository::getUserIngredients() const
{
    QVariantList result;

    QSqlQuery query(m_database);

    if (!query.exec(R"(
        SELECT
            ingredients.id,
            ingredients.name,
            ingredients.category
        FROM user_ingredients
        JOIN ingredients
            ON ingredients.id = user_ingredients.ingredient_id
        ORDER BY ingredients.name
    )")) {
        qCritical() << "Get user ingredients error:"
                    << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.append(QVariantMap{
            {"id", query.value("id").toInt()},
            {"name", query.value("name").toString()},
            {"category", query.value("category").toString()}
        });
    }

    return result;
}

// =====================================================
// Добавление продукта пользователя
// =====================================================

bool RecipeRepository::addUserIngredient(int ingredientId)
{
    QSqlQuery query(m_database);

    query.prepare(R"(
        INSERT OR IGNORE INTO user_ingredients (ingredient_id)
        VALUES (:ingredientId)
    )");

    query.bindValue(":ingredientId", ingredientId);

    if (!query.exec()) {
        qCritical() << "Add user ingredient error:"
                    << query.lastError().text();
        return false;
    }

    return true;
}

// =====================================================
// Удаление продукта пользователя
// =====================================================

bool RecipeRepository::removeUserIngredient(int ingredientId)
{
    QSqlQuery query(m_database);

    query.prepare(R"(
        DELETE FROM user_ingredients
        WHERE ingredient_id = :ingredientId
    )");

    query.bindValue(":ingredientId", ingredientId);

    if (!query.exec()) {
        qCritical() << "Remove user ingredient error:"
                    << query.lastError().text();
        return false;
    }

    return true;
}

// =====================================================
// Подбор рецептов по продуктам
// =====================================================

QList<Recipe> RecipeRepository::getByIngredients(
    const QList<int> &ingredientIds,
    bool requireAll
) const
{
    QList<Recipe> recipes;

    if (ingredientIds.isEmpty()) {
        return recipes;
    }

    QStringList placeholders;

    for (int i = 0; i < ingredientIds.size(); ++i) {
        placeholders.append(
            QString(":ingredient%1").arg(i)
        );
    }

    QString sql = QString(R"(
        SELECT r.*
        FROM recipes r
        WHERE
            (
                SELECT COUNT(DISTINCT ri.ingredient_id)
                FROM recipe_ingredients ri
                WHERE ri.recipe_id = r.id
                  AND ri.ingredient_id IN (%1)
            )
    )").arg(placeholders.join(", "));

    if (requireAll) {
        sql += R"(
            =
            (
                SELECT COUNT(DISTINCT ri2.ingredient_id)
                FROM recipe_ingredients ri2
                WHERE ri2.recipe_id = r.id
            )
        )";
    } else {
        sql += " > 0";
    }

    sql += " ORDER BY r.title";

    QSqlQuery query(m_database);

    query.prepare(sql);

    for (int i = 0; i < ingredientIds.size(); ++i) {
        query.bindValue(
            placeholders.at(i),
            ingredientIds.at(i)
        );
    }

    if (!query.exec()) {
        qCritical() << "Filter recipes error:"
                    << query.lastError().text();
        return recipes;
    }

    while (query.next()) {
        recipes.append(readRecipe(query));
    }

    return recipes;
}

// =====================================================
// Получение недостающих ингредиентов
// =====================================================

QVariantList RecipeRepository::getMissingIngredients(
    int recipeId,
    const QList<int> &availableIngredientIds
) const
{
    QVariantList result;

    QString sql = R"(
        SELECT
            i.id,
            i.name,
            ri.amount,
            ri.unit
        FROM recipe_ingredients ri
        JOIN ingredients i
            ON i.id = ri.ingredient_id
        WHERE ri.recipe_id = :recipeId
    )";

    QStringList placeholders;

    for (int i = 0; i < availableIngredientIds.size(); ++i) {
        placeholders.append(
            QString(":ingredient%1").arg(i)
        );
    }

    if (!availableIngredientIds.isEmpty()) {
        sql += QString(
            " AND i.id NOT IN (%1)"
        ).arg(placeholders.join(", "));
    }

    sql += " ORDER BY i.name";

    QSqlQuery query(m_database);

    query.prepare(sql);
    query.bindValue(":recipeId", recipeId);

    for (int i = 0; i < availableIngredientIds.size(); ++i) {
        query.bindValue(
            placeholders.at(i),
            availableIngredientIds.at(i)
        );
    }

    if (!query.exec()) {
        qCritical() << "Get missing ingredients error:"
                    << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.append(QVariantMap{
            {"id", query.value("id").toInt()},
            {"name", query.value("name").toString()},
            {"amount", query.value("amount").toDouble()},
            {"unit", query.value("unit").toString()}
        });
    }

    return result;
}

// =====================================================
// Получение категорий
// =====================================================

QVariantList RecipeRepository::getAllCategories() const
{
    QVariantList result;

    QSqlQuery query(m_database);

    if (!query.exec(R"(
        SELECT id, name
        FROM categories
        ORDER BY name
    )")) {
        qCritical() << "Get categories error:"
                    << query.lastError().text();
        return result;
    }

    while (query.next()) {
        result.append(QVariantMap{
            {"id", query.value("id").toInt()},
            {"name", query.value("name").toString()}
        });
    }

    return result;
}

// =====================================================
// Поиск и фильтрация рецептов
// =====================================================

QList<Recipe> RecipeRepository::getFilteredRecipes(
    const QString &searchText,
    int categoryId,
    int minCookingTime,
    int maxCookingTime,
    const QString &difficulty,
    const QString &sortBy
) const
{
    QList<Recipe> recipes;

    QString sql = R"(
        SELECT *
        FROM recipes
        WHERE 1 = 1
    )";

    // Фильтр по категории
    if (categoryId >= 0) {
        sql += " AND category_id = :categoryId";
    }

    if (minCookingTime > 0) {
        sql += " AND cooking_time >= :minCookingTime";
    }

    // Фильтр по времени
    if (maxCookingTime > 0) {
        sql += " AND cooking_time <= :maxCookingTime";
    }

    // Фильтр по сложности
    if (!difficulty.isEmpty() && difficulty != "Любая") {
        sql += " AND difficulty = :difficulty";
    }

    QSqlQuery query(m_database);

    query.prepare(sql);

    if (categoryId >= 0) {
        query.bindValue(":categoryId", categoryId);
    }

    if (minCookingTime > 0) {
        query.bindValue(":minCookingTime", minCookingTime);
    }

    if (maxCookingTime > 0) {
        query.bindValue(":maxCookingTime", maxCookingTime);
    }

    if (!difficulty.isEmpty() && difficulty != "Любая") {
        query.bindValue(":difficulty", difficulty);
    }

    if (!query.exec()) {
        qCritical() << "Filtered recipes error:"
                    << query.lastError().text();
        return recipes;
    }

    // Получаем записи, прошедшие SQL-фильтры
    while (query.next()) {
        Recipe recipe = readRecipe(query);

        // Поиск без учёта регистра
        if (!searchText.trimmed().isEmpty()) {
            if (!recipe.title.contains(
                    searchText.trimmed(),
                    Qt::CaseInsensitive)) {
                continue;
            }
        }

        recipes.append(recipe);
    }

    // Сортировка
    if (sortBy == "cookingTime") {
        std::sort(recipes.begin(), recipes.end(),
            [](const Recipe &a, const Recipe &b) {
                return a.cookingTime < b.cookingTime;
            });

    } else if (sortBy == "cookingTimeDesc") {
        std::sort(recipes.begin(), recipes.end(),
            [](const Recipe &a, const Recipe &b) {
                return a.cookingTime > b.cookingTime;
            });

    } else if (sortBy == "calories") {
        std::sort(recipes.begin(), recipes.end(),
            [](const Recipe &a, const Recipe &b) {
                return a.calories < b.calories;
            });

    } else if (sortBy == "caloriesDesc") {
        std::sort(recipes.begin(), recipes.end(),
            [](const Recipe &a, const Recipe &b) { return a.calories > b.calories; });
    } else if (sortBy == "titleDesc") {
        std::sort(recipes.begin(), recipes.end(),
            [](const Recipe &a, const Recipe &b) {
                return QString::localeAwareCompare(
                    a.title, b.title
                ) > 0;
            });

    } else {
        std::sort(recipes.begin(), recipes.end(),
            [](const Recipe &a, const Recipe &b) {
                return QString::localeAwareCompare(
                    a.title, b.title
                ) < 0;
            });
    }

    return recipes;
}

// =====================================================
// Проверка данных рецепта
// =====================================================

QString RecipeRepository::lastError() const
{
    return m_lastError;
}

bool RecipeRepository::validateRecipe(
    const Recipe &recipe,
    const QList<RecipeIngredient> &ingredients)
{
    auto fail = [this](const QString &message) {
        m_lastError = message;
        return false;
    };

    if (recipe.title.trimmed().isEmpty())
        return fail("Введите название рецепта.");
    if (recipe.categoryId <= 0)
        return fail("Выберите категорию.");
    if (recipe.cookingTime <= 0 || recipe.servings <= 0)
        return fail("Время и количество порций должны быть положительными.");
    if (recipe.difficulty != "Легко" && recipe.difficulty != "Средне"
        && recipe.difficulty != "Сложно")
        return fail("Выберите допустимую сложность.");
    if (recipe.instructions.trimmed().isEmpty())
        return fail("Введите инструкцию приготовления.");
    for (double value : {recipe.calories, recipe.proteins,
                         recipe.fats, recipe.carbohydrates}) {
        if (!std::isfinite(value) || value < 0)
            return fail("КБЖУ должны быть конечными неотрицательными числами.");
    }
    if (ingredients.isEmpty())
        return fail("Добавьте хотя бы один ингредиент.");

    QSqlQuery categoryQuery(m_database);
    if (!categoryQuery.prepare("SELECT 1 FROM categories WHERE id = :id"))
        return fail(categoryQuery.lastError().text());
    categoryQuery.bindValue(":id", recipe.categoryId);
    if (!categoryQuery.exec())
        return fail(categoryQuery.lastError().text());
    if (!categoryQuery.next())
        return fail("Категория не найдена.");
    categoryQuery.finish();

    QSet<int> seen;
    QSqlQuery check(m_database);
    if (!check.prepare("SELECT 1 FROM ingredients WHERE id = :id"))
        return fail(check.lastError().text());
    for (const auto &ingredient : ingredients) {
        if (ingredient.ingredientId <= 0 || !std::isfinite(ingredient.amount)
            || ingredient.amount <= 0 || ingredient.unit.trimmed().isEmpty())
            return fail("Проверьте количество, единицу измерения и ID ингредиента.");
        if (seen.contains(ingredient.ingredientId))
            return fail("Ингредиенты не должны повторяться.");
        seen.insert(ingredient.ingredientId);
        check.bindValue(":id", ingredient.ingredientId);
        if (!check.exec())
            return fail(check.lastError().text());
        if (!check.next())
            return fail("Ингредиент не найден.");
        check.finish();
    }
    return true;
}

// Вызывается только внутри транзакции.
bool RecipeRepository::saveIngredients(
    int recipeId, const QList<RecipeIngredient> &ingredients)
{
    QSqlQuery query(m_database);
    if (!query.prepare(R"(
        INSERT INTO recipe_ingredients (recipe_id, ingredient_id, amount, unit)
        VALUES (:recipeId, :ingredientId, :amount, :unit)
    )")) {
        m_lastError = query.lastError().text();
        return false;
    }
    for (const auto &ingredient : ingredients) {
        query.bindValue(":recipeId", recipeId);
        query.bindValue(":ingredientId", ingredient.ingredientId);
        query.bindValue(":amount", ingredient.amount);
        query.bindValue(":unit", ingredient.unit.trimmed());
        if (!query.exec()) {
            m_lastError = "Не удалось сохранить состав: " + query.lastError().text();
            return false;
        }
    }
    return true;
}

int RecipeRepository::addWithIngredients(
    const Recipe &recipe, const QList<RecipeIngredient> &ingredients)
{
    m_lastError.clear();
    if (!m_database.transaction()) {
        m_lastError = m_database.lastError().text();
        return -1;
    }
    auto fail = [this]() {
        if (!m_database.rollback())
            qCritical() << "Rollback error:" << m_database.lastError().text();
        return -1;
    };
    if (!validateRecipe(recipe, ingredients))
        return fail();
    Recipe normalized = recipe;
    normalized.title = recipe.title.trimmed();
    const int id = insertRecipe(normalized);
    if (id <= 0 || !saveIngredients(id, ingredients))
        return fail();
    if (!m_database.commit()) {
        m_lastError = m_database.lastError().text();
        return fail();
    }
    return id;
}

bool RecipeRepository::updateWithIngredients(
    const Recipe &recipe, const QList<RecipeIngredient> &ingredients)
{
    m_lastError.clear();
    if (!m_database.transaction()) {
        m_lastError = m_database.lastError().text();
        return false;
    }
    auto fail = [this]() {
        if (!m_database.rollback())
            qCritical() << "Rollback error:" << m_database.lastError().text();
        return false;
    };
    if (!validateRecipe(recipe, ingredients))
        return fail();
    Recipe normalized = recipe;
    normalized.title = recipe.title.trimmed();
    if (!update(normalized))
        return fail();
    bool deleted = false;
    {
        QSqlQuery query(m_database);
        if (query.prepare("DELETE FROM recipe_ingredients WHERE recipe_id = :id")) {
            query.bindValue(":id", recipe.id);
            deleted = query.exec();
        }
        if (!deleted)
            m_lastError = query.lastError().text();
    }
    if (!deleted || !saveIngredients(recipe.id, ingredients))
        return fail();
    if (!m_database.commit()) {
        m_lastError = m_database.lastError().text();
        return fail();
    }
    return true;
}
