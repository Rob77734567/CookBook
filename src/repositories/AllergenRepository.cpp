
#include "AllergenRepository.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariantMap>
#include <QDebug>

// =====================================================
// Конструктор
// =====================================================

AllergenRepository::AllergenRepository(
    const QSqlDatabase &database
)
    : m_database(database)
{
}

// =====================================================
// Получение всех аллергенов
// =====================================================

QVariantList AllergenRepository::getAllAllergens() const
{
    QVariantList result;

    QSqlQuery query(m_database);

    if (!query.exec(R"(
        SELECT id, name
        FROM allergens
        ORDER BY name
    )")) {
        qCritical() << "Get all allergens error:"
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
// Получение аллергенов пользователя
// =====================================================

QVariantList AllergenRepository::getUserAllergens() const
{
    QVariantList result;

    QSqlQuery query(m_database);

    if (!query.exec(R"(
        SELECT a.id, a.name
        FROM user_allergens ua
        JOIN allergens a
            ON a.id = ua.allergen_id
        ORDER BY a.name
    )")) {
        qCritical() << "Get user allergens error:"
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
// Добавление аллергена в ограничения пользователя
// =====================================================

bool AllergenRepository::addUserAllergen(int allergenId)
{
    QSqlQuery query(m_database);

    query.prepare(R"(
        INSERT OR IGNORE INTO user_allergens (
            allergen_id
        )
        VALUES (
            :allergenId
        )
    )");

    query.bindValue(":allergenId", allergenId);

    if (!query.exec()) {
        qCritical() << "Add user allergen error:"
                    << query.lastError().text();

        return false;
    }

    return true;
}

// =====================================================
// Удаление аллергена из ограничений пользователя
// =====================================================

bool AllergenRepository::removeUserAllergen(int allergenId)
{
    QSqlQuery query(m_database);

    query.prepare(R"(
        DELETE FROM user_allergens
        WHERE allergen_id = :allergenId
    )");

    query.bindValue(":allergenId", allergenId);

    if (!query.exec()) {
        qCritical() << "Remove user allergen error:"
                    << query.lastError().text();

        return false;
    }

    return true;
}

// =====================================================
// Проверка наличия аллергена в ограничениях
// =====================================================

bool AllergenRepository::isUserAllergen(int allergenId) const
{
    QSqlQuery query(m_database);

    query.prepare(R"(
        SELECT 1
        FROM user_allergens
        WHERE allergen_id = :allergenId
        LIMIT 1
    )");

    query.bindValue(":allergenId", allergenId);

    if (!query.exec()) {
        qCritical() << "Check user allergen error:"
                    << query.lastError().text();

        return false;
    }

    return query.next();
}

// =====================================================
// Получение аллергенов конкретного ингредиента
// =====================================================

QVariantList AllergenRepository::getIngredientAllergens(
    int ingredientId
) const
{
    QVariantList result;

    QSqlQuery query(m_database);

    query.prepare(R"(
        SELECT a.id, a.name
        FROM ingredient_allergens ia
        JOIN allergens a
            ON a.id = ia.allergen_id
        WHERE ia.ingredient_id = :ingredientId
        ORDER BY a.name
    )");

    query.bindValue(":ingredientId", ingredientId);

    if (!query.exec()) {
        qCritical() << "Get ingredient allergens error:"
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
// Получение аллергенов конкретного рецепта
// =====================================================

QVariantList AllergenRepository::getRecipeAllergens(
    int recipeId
) const
{
    QVariantList result;

    QSqlQuery query(m_database);

    query.prepare(R"(
        SELECT DISTINCT
            a.id,
            a.name
        FROM recipe_ingredients ri

        JOIN ingredient_allergens ia
            ON ia.ingredient_id = ri.ingredient_id

        JOIN allergens a
            ON a.id = ia.allergen_id

        WHERE ri.recipe_id = :recipeId

        ORDER BY a.name
    )");

    query.bindValue(":recipeId", recipeId);

    if (!query.exec()) {
        qCritical() << "Get recipe allergens error:"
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
