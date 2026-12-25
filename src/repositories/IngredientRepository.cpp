#include "IngredientRepository.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QSet>

// =====================================================
// Конструктор
// =====================================================

IngredientRepository::IngredientRepository(
    const QSqlDatabase &database
)
    : m_database(database)
{
}

// =====================================================
// Получение всех ингредиентов
// =====================================================

QVariantList IngredientRepository::getAll() const
{
    QVariantList result;

    QSqlQuery query(m_database);

    if (!query.exec(R"(
        SELECT id, name, category
        FROM ingredients
        ORDER BY name
    )")) {
        qCritical() << "Get ingredients error:"
                    << query.lastError().text();

        return result;
    }

    while (query.next()) {

        QVariantMap ingredient;

        ingredient["id"] = query.value(0).toInt();
        ingredient["name"] = query.value(1).toString();
        ingredient["category"] = query.value(2).toString();

        result.append(ingredient);
    }

    return result;
}

// =====================================================
// Получение ингредиента по ID
// =====================================================

QVariantMap IngredientRepository::getById(
    int ingredientId
) const
{
    QSqlQuery query(m_database);

    query.prepare(R"(
        SELECT id, name, category
        FROM ingredients
        WHERE id = :id
    )");

    query.bindValue(":id", ingredientId);

    if (!query.exec()) {
        qCritical() << "Get ingredient error:"
                    << query.lastError().text();

        return {};
    }

    if (!query.next()) {
        return {};
    }

    QVariantMap ingredient;

    ingredient["id"] = query.value(0).toInt();
    ingredient["name"] = query.value(1).toString();
    ingredient["category"] = query.value(2).toString();

    return ingredient;
}

// =====================================================
// Получение категорий ингредиентов
// =====================================================

QVariantList IngredientRepository::getAllCategories() const
{
    QVariantList result;

    QSqlQuery query(m_database);

    if (!query.exec(R"(
        SELECT DISTINCT category
        FROM ingredients
        WHERE category IS NOT NULL
          AND TRIM(category) <> ''
        ORDER BY category
    )")) {
        qCritical() << "Get ingredient categories error:"
                    << query.lastError().text();

        return result;
    }

    while (query.next()) {
        result.append(query.value(0).toString());
    }

    return result;
}

// =====================================================
// Проверка существования ингредиента
// =====================================================

bool IngredientRepository::exists(
    const QString &name
) const
{
    const QString normalizedName = name.simplified();

    QSqlQuery query(m_database);

    if (!query.exec("SELECT name FROM ingredients")) {

        qCritical() << "Ingredient existence check error:"
                    << query.lastError().text();

        return false;
    }

    while (query.next()) {

        const QString existingName =
            query.value(0).toString().simplified();

        if (existingName.compare(
                normalizedName,
                Qt::CaseInsensitive
            ) == 0) {

            return true;
        }
    }

    return false;
}

// =====================================================
// Добавление нового ингредиента
// =====================================================

int IngredientRepository::add(
    const QString &name,
    const QString &category,
    const QList<int> &allergenIds,
    bool addToUserProducts
)
{
    m_lastError.clear();

    // =================================================
    // 1. Подготовка и проверка данных
    // =================================================

    const QString normalizedName = name.simplified();

    QString normalizedCategory = category.simplified();

    if (normalizedName.isEmpty()) {
        m_lastError = "Введите название ингредиента.";
        return -1;
    }

    if (normalizedCategory.isEmpty()) {
        normalizedCategory = "Прочее";
    }

    // =================================================
    // 2. Начало транзакции
    // =================================================

    if (!m_database.transaction()) {

        m_lastError =
            "Не удалось начать транзакцию.";

        qCritical() << m_database.lastError().text();

        return -1;
    }

    // Общая функция обработки ошибок и отката.

    auto fail = [this](
        const QString &message,
        const QString &details = QString()
    ) -> int {

        m_lastError = message;

        qCritical() << message << details;

        if (!m_database.rollback()) {
            qCritical() << "Rollback error:"
                        << m_database.lastError().text();
        }

        return -1;
    };

    // =================================================
    // 3. Проверка дублирования названия
    // =================================================

    {
        QSqlQuery checkQuery(m_database);

        if (!checkQuery.exec(
                "SELECT name FROM ingredients"
            )) {

            return fail(
                "Не удалось проверить название ингредиента.",
                checkQuery.lastError().text()
            );
        }

        while (checkQuery.next()) {

            const QString existingName =
                checkQuery.value(0)
                    .toString()
                    .simplified();

            if (existingName.compare(
                    normalizedName,
                    Qt::CaseInsensitive
                ) == 0) {

                checkQuery.finish();

                return fail(
                    "Ингредиент с таким названием уже существует."
                );
            }
        }
    }

    // =================================================
    // 4. Создание ингредиента
    // =================================================

    int ingredientId = -1;

    {
        QSqlQuery insertQuery(m_database);

        insertQuery.prepare(R"(
            INSERT INTO ingredients (
                name,
                category
            )
            VALUES (
                :name,
                :category
            )
        )");

        insertQuery.bindValue(
            ":name",
            normalizedName
        );

        insertQuery.bindValue(
            ":category",
            normalizedCategory
        );

        if (!insertQuery.exec()) {

            return fail(
                "Не удалось создать ингредиент.",
                insertQuery.lastError().text()
            );
        }

        bool idOk = false;

        ingredientId =
            insertQuery.lastInsertId().toInt(&idOk);

        if (!idOk || ingredientId <= 0) {

            return fail(
                "Не удалось получить ID ингредиента."
            );
        }
    }

    // =================================================
    // 5. Привязка аллергенов
    // =================================================

    QSet<int> processedAllergens;

    for (int allergenId : allergenIds) {

        if (allergenId <= 0) {

            return fail(
                "Некорректный идентификатор аллергена."
            );
        }

        // Пропускаем повторяющиеся ID.

        if (processedAllergens.contains(allergenId)) {
            continue;
        }

        processedAllergens.insert(allergenId);

        // Проверяем существование аллергена.

        {
            QSqlQuery checkQuery(m_database);

            checkQuery.prepare(R"(
                SELECT id
                FROM allergens
                WHERE id = :id
            )");

            checkQuery.bindValue(
                ":id",
                allergenId
            );

            if (!checkQuery.exec()) {

                return fail(
                    "Не удалось проверить аллерген.",
                    checkQuery.lastError().text()
                );
            }

            if (!checkQuery.next()) {

                return fail(
                    "Выбранный аллерген не существует."
                );
            }
        }

        // Создаём связь ингредиента с аллергеном.

        QSqlQuery linkQuery(m_database);

        linkQuery.prepare(R"(
            INSERT INTO ingredient_allergens (
                ingredient_id,
                allergen_id
            )
            VALUES (
                :ingredientId,
                :allergenId
            )
        )");

        linkQuery.bindValue(
            ":ingredientId",
            ingredientId
        );

        linkQuery.bindValue(
            ":allergenId",
            allergenId
        );

        if (!linkQuery.exec()) {

            return fail(
                "Не удалось сохранить аллерген ингредиента.",
                linkQuery.lastError().text()
            );
        }
    }

    // =================================================
    // 6. Добавление в продукты пользователя
    // =================================================

    if (addToUserProducts) {

        QSqlQuery userQuery(m_database);

        userQuery.prepare(R"(
            INSERT INTO user_ingredients (
                ingredient_id
            )
            VALUES (
                :ingredientId
            )
        )");

        userQuery.bindValue(
            ":ingredientId",
            ingredientId
        );

        if (!userQuery.exec()) {

            return fail(
                "Не удалось добавить ингредиент в Мои продукты.",
                userQuery.lastError().text()
            );
        }
    }

    // =================================================
    // 7. Завершение транзакции
    // =================================================

    if (!m_database.commit()) {

        return fail(
            "Не удалось сохранить изменения.",
            m_database.lastError().text()
        );
    }

    qDebug() << "Ingredient created:"
             << ingredientId
             << normalizedName;

    return ingredientId;
}

// =====================================================
// Получение последней ошибки
// =====================================================

QString IngredientRepository::lastError() const
{
    return m_lastError;
}
// Количество рецептов, использующих ингредиент.
int IngredientRepository::getUsageCount(int ingredientId) const
{
    QSqlQuery query(m_database);
    query.prepare("SELECT COUNT(DISTINCT recipe_id) FROM recipe_ingredients WHERE ingredient_id = :id");
    query.bindValue(":id", ingredientId);
    if (!query.exec() || !query.next()) {
        qCritical() << "Ingredient usage error:" << query.lastError().text();
        return -1;
    }
    return query.value(0).toInt();
}

bool IngredientRepository::update(int ingredientId, const QString &name,
                                  const QString &category, const QList<int> &allergenIds)
{
    m_lastError.clear();
    const QString normalizedName = name.simplified();
    const QString normalizedCategory = category.simplified().isEmpty()
        ? QStringLiteral("Прочее") : category.simplified();
    if (ingredientId <= 0 || normalizedName.isEmpty()) {
        m_lastError = "Некорректный ингредиент или пустое название.";
        return false;
    }
    if (!m_database.transaction()) {
        m_lastError = "Не удалось начать транзакцию.";
        return false;
    }
    auto fail = [this](const QString &message) {
        m_lastError = message;
        qWarning() << message;
        if (!m_database.rollback())
            qCritical() << m_database.lastError().text();
        return false;
    };
    {
        QSqlQuery q(m_database);
        q.prepare("SELECT id, name FROM ingredients");
        if (!q.exec()) return fail("Не удалось проверить название ингредиента.");
        bool found = false;
        bool duplicate = false;
        while (q.next()) {
            if (q.value(0).toInt() == ingredientId) found = true;
            else if (q.value(1).toString().simplified().compare(normalizedName, Qt::CaseInsensitive) == 0)
                duplicate = true;
        }
        q.finish();
        if (!found) return fail("Ингредиент не найден.");
        if (duplicate) return fail("Ингредиент с таким названием уже существует.");
    }
    {
        QSqlQuery q(m_database);
        q.prepare("UPDATE ingredients SET name = :name, category = :category WHERE id = :id");
        q.bindValue(":name", normalizedName);
        q.bindValue(":category", normalizedCategory);
        q.bindValue(":id", ingredientId);
        if (!q.exec()) return fail("Не удалось обновить ингредиент.");
    }
    {
        QSqlQuery q(m_database);
        q.prepare("DELETE FROM ingredient_allergens WHERE ingredient_id = :id");
        q.bindValue(":id", ingredientId);
        if (!q.exec()) return fail("Не удалось обновить связи с аллергенами.");
    }
    QSet<int> uniqueIds;
    for (int id : allergenIds) {
        if (id <= 0) return fail("Некорректный идентификатор аллергена.");
        if (uniqueIds.contains(id)) continue;
        uniqueIds.insert(id);
        QSqlQuery q(m_database);
        q.prepare("INSERT INTO ingredient_allergens (ingredient_id, allergen_id) "
                  "SELECT :ingredient, id FROM allergens WHERE id = :allergen");
        q.bindValue(":ingredient", ingredientId);
        q.bindValue(":allergen", id);
        if (!q.exec() || q.numRowsAffected() != 1)
            return fail("Не удалось сохранить выбранный аллерген.");
    }
    if (!m_database.commit()) return fail("Не удалось сохранить изменения.");
    return true;
}

bool IngredientRepository::remove(int ingredientId)
{
    m_lastError.clear();
    if (ingredientId <= 0) {
        m_lastError = "Некорректный идентификатор ингредиента.";
        return false;
    }
    if (!m_database.transaction()) {
        m_lastError = "Не удалось начать транзакцию.";
        return false;
    }
    auto fail = [this](const QString &message) {
        m_lastError = message;
        if (!m_database.rollback())
            qCritical() << m_database.lastError().text();
        return false;
    };
    const int count = getUsageCount(ingredientId);
    if (count < 0) return fail("Не удалось проверить использование ингредиента.");
    if (count > 0) return fail(QStringLiteral("Ингредиент используется в рецептах (%1). Сначала удалите его из их состава.").arg(count));
    {
        QSqlQuery q(m_database);
        q.prepare("DELETE FROM ingredients WHERE id = :id AND NOT EXISTS "
                  "(SELECT 1 FROM recipe_ingredients WHERE ingredient_id = :usedId)");
        q.bindValue(":id", ingredientId);
        q.bindValue(":usedId", ingredientId);
        if (!q.exec()) return fail("Не удалось удалить ингредиент.");
        if (q.numRowsAffected() != 1) return fail("Ингредиент не найден или используется в рецептах.");
    }
    if (!m_database.commit()) return fail("Не удалось сохранить удаление.");
    return true;
}
