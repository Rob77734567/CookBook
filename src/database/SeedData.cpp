
#include "SeedData.h"

#include <QSqlQuery>
#include <QSqlDatabase>
#include <QSqlError>
#include <QDebug>
#include <QList>
#include <QPair>
#include <QStringList>
#include <QVariantList>

static bool populateDemoData(RecipeRepository &repository)
{
    // =====================================================
    // 1. Создаём категории
    // =====================================================

    QSqlQuery categoryQuery;

    if (!categoryQuery.exec(R"(
        INSERT OR IGNORE INTO categories (name)
        VALUES
            ('Завтраки'),
            ('Обеды'),
            ('Ужины'),
            ('Десерты')
    )")) {
        qCritical() << "Category creation error:"
                    << categoryQuery.lastError().text();
        return false;
    }

    // Получаем ID категории по названию.

    auto getCategoryId = [](const QString &name) -> int {
        QSqlQuery query;

        query.prepare(R"(
            SELECT id FROM categories
            WHERE name = :name
        )");

        query.bindValue(":name", name);

        if (!query.exec() || !query.next()) {
            return -1;
        }

        return query.value(0).toInt();
    };

    // =====================================================
    // 2. Создаём демонстрационные рецепты
    // =====================================================

    {

        Recipe recipe;

        recipe.title = "Паста с курицей";
        recipe.description =
            "Паста в сливочном соусе с курицей.";
        recipe.categoryId = getCategoryId("Обеды");
        recipe.cookingTime = 30;
        recipe.difficulty = "Легко";
        recipe.servings = 2;

        recipe.instructions =
            "1. Отварить пасту.\n"
            "2. Обжарить курицу.\n"
            "3. Добавить сливки.\n"
            "4. Смешать с пастой.";

        recipe.calories = 450;
        recipe.proteins = 32;
        recipe.fats = 18;
        recipe.carbohydrates = 40;

        if (!repository.add(recipe)) {
            return false;
        }

        // Омлет с овощами

        recipe = Recipe{};

        recipe.title = "Омлет с овощами";
        recipe.description =
            "Простой омлет с помидорами.";
        recipe.categoryId = getCategoryId("Завтраки");
        recipe.cookingTime = 15;
        recipe.difficulty = "Легко";
        recipe.servings = 2;

        recipe.instructions =
            "1. Нарезать овощи.\n"
            "2. Взбить яйца.\n"
            "3. Обжарить овощи.\n"
            "4. Добавить яйца.";

        recipe.calories = 280;
        recipe.proteins = 18;
        recipe.fats = 20;
        recipe.carbohydrates = 8;

        if (!repository.add(recipe)) {
            return false;
        }

        // Панкейки

        recipe = Recipe{};

        recipe.title = "Панкейки";
        recipe.description =
            "Пышные домашние панкейки.";
        recipe.categoryId = getCategoryId("Завтраки");
        recipe.cookingTime = 20;
        recipe.difficulty = "Легко";
        recipe.servings = 3;

        recipe.instructions =
            "1. Смешать ингредиенты.\n"
            "2. Подготовить тесто.\n"
            "3. Обжарить панкейки с двух сторон.";

        recipe.calories = 350;
        recipe.proteins = 10;
        recipe.fats = 12;
        recipe.carbohydrates = 48;

        if (!repository.add(recipe)) {
            return false;
        }

        qDebug() << "Demo recipes initialized";
    }

    // =====================================================
    // 3. Добавляем продукты в справочник
    // =====================================================

    const QList<QPair<QString, QString>> ingredients = {
        {"Курица", "Мясо"},
        {"Макароны", "Крупы"},
        {"Сливки", "Молочные продукты"},
        {"Сыр", "Молочные продукты"},
        {"Яйца", "Яйца"},
        {"Помидоры", "Овощи"},
        {"Мука", "Крупы"},
        {"Молоко", "Молочные продукты"},
        {"Сахар", "Бакалея"}
    };

    QSqlQuery ingredientQuery;

    ingredientQuery.prepare(R"(
        INSERT OR IGNORE INTO ingredients (name, category)
        VALUES (:name, :category)
    )");

    for (const auto &item : ingredients) {

        ingredientQuery.bindValue(":name", item.first);
        ingredientQuery.bindValue(":category", item.second);

        if (!ingredientQuery.exec()) {
            qCritical() << "Ingredient creation error:"
                        << ingredientQuery.lastError().text();
            return false;
        }
    }

    // =====================================================
    // 4. Создаём связи между рецептами и продуктами
    // =====================================================

    struct IngredientLink {
        QString recipeName;
        QString ingredientName;
        double amount;
        QString unit;
    };

    const QList<IngredientLink> links = {
        {"Паста с курицей", "Курица", 300, "г"},
        {"Паста с курицей", "Макароны", 200, "г"},
        {"Паста с курицей", "Сливки", 150, "мл"},
        {"Паста с курицей", "Сыр", 50, "г"},

        {"Омлет с овощами", "Яйца", 4, "шт."},
        {"Омлет с овощами", "Помидоры", 100, "г"},

        {"Панкейки", "Мука", 200, "г"},
        {"Панкейки", "Молоко", 200, "мл"},
        {"Панкейки", "Яйца", 2, "шт."}
    };

    QSqlQuery linkQuery;

    linkQuery.prepare(R"(
        INSERT OR IGNORE INTO recipe_ingredients (
            recipe_id,
            ingredient_id,
            amount,
            unit
        )
        SELECT
            recipes.id,
            ingredients.id,
            :amount,
            :unit
        FROM recipes, ingredients
        WHERE recipes.title = :recipeName
          AND ingredients.name = :ingredientName
    )");

    for (const auto &link : links) {

        linkQuery.bindValue(":recipeName", link.recipeName);
        linkQuery.bindValue(":ingredientName", link.ingredientName);
        linkQuery.bindValue(":amount", link.amount);
        linkQuery.bindValue(":unit", link.unit);

        if (!linkQuery.exec()) {
            qCritical() << "Recipe ingredient link error:"
                        << linkQuery.lastError().text();
            return false;
        }
    }

    // =====================================================
    // 5. Создаём связи ингредиентов с аллергенами
    // =====================================================

    struct AllergenLink {
        QString ingredientName;
        QString allergenName;
    };

    const QList<AllergenLink> allergenLinks = {

        // Глютенсодержащие злаки

        {"Макароны", "Глютенсодержащие злаки"},
        {"Мука", "Глютенсодержащие злаки"},

        // Молочные продукты

        {"Молоко", "Молоко"},
        {"Сливки", "Молоко"},
        {"Сыр", "Молоко"},

        // Яйца

        {"Яйца", "Яйца"}
    };

    QSqlQuery allergenLinkQuery;

    if (!allergenLinkQuery.prepare(R"(
        INSERT OR IGNORE INTO ingredient_allergens (
            ingredient_id,
            allergen_id
        )
        VALUES (
            (
                SELECT id
                FROM ingredients
                WHERE name = :ingredientName
            ),
            (
                SELECT id
                FROM allergens
                WHERE name = :allergenName
            )
        )
    )")) {
        qCritical() << "Allergen link preparation error:"
                    << allergenLinkQuery.lastError().text();
        return false;
    }

    for (const auto &link : allergenLinks) {

        // Проверяем существование ингредиента и аллергена.

        QSqlQuery checkQuery;

        checkQuery.prepare(R"(
            SELECT
                EXISTS(
                    SELECT 1 FROM ingredients
                    WHERE name = :ingredientName
                ),
                EXISTS(
                    SELECT 1 FROM allergens
                    WHERE name = :allergenName
                )
        )");

        checkQuery.bindValue(
            ":ingredientName",
            link.ingredientName
        );

        checkQuery.bindValue(
            ":allergenName",
            link.allergenName
        );

        if (!checkQuery.exec() || !checkQuery.next()
            || !checkQuery.value(0).toBool()
            || !checkQuery.value(1).toBool()) {

            qCritical() << "Missing ingredient or allergen:"
                        << link.ingredientName
                        << link.allergenName;

            return false;
        }

        allergenLinkQuery.bindValue(
            ":ingredientName",
            link.ingredientName
        );

        allergenLinkQuery.bindValue(
            ":allergenName",
            link.allergenName
        );

        if (!allergenLinkQuery.exec()) {
            qCritical() << "Ingredient allergen link error:"
                        << allergenLinkQuery.lastError().text();

            return false;
        }
    }

    qDebug() << "Ingredient allergen links initialized";
    qDebug() << "Seed data initialized successfully";

    return true;
}


// Version 2: runs inside the existing seed transaction.
static bool populateRecipesV2(const QSqlDatabase &db)
{
    auto run = [&db](const QString &sql, const QVariantList &args) {
        QSqlQuery query(db);
        if (!query.prepare(sql)) { qCritical() << query.lastError(); return false; }
        for (const auto &arg : args) query.addBindValue(arg);
        if (!query.exec()) { qCritical() << query.lastError(); return false; }
        return true;
    };
    auto idFor = [&db](const QString &sql, const QString &name) -> int {
        QSqlQuery query(db);
        if (!query.prepare(sql)) return -1;
        query.addBindValue(name);
        if (!query.exec()) { qCritical() << query.lastError(); return -1; }
        return query.next() ? query.value(0).toInt() : 0;
    };
    const QList<QPair<QString, QString>> products = {
        {"Творог", "Молочные продукты"},
        {"Молоко", "Молочные продукты"},
        {"Сыр", "Молочные продукты"},
        {"Сливки", "Молочные продукты"},
        {"Сливочное масло", "Молочные продукты"},
        {"Йогурт", "Молочные продукты"},
        {"Фета", "Молочные продукты"},
        {"Курица", "Мясо"},
        {"Говядина", "Мясо"},
        {"Фарш говяжий", "Мясо"},
        {"Лосось", "Рыба"},
        {"Тунец консервированный", "Рыба"},
        {"Мука", "Крупы"},
        {"Овсяные хлопья", "Крупы"},
        {"Рис", "Крупы"},
        {"Гречка", "Крупы"},
        {"Макароны", "Крупы"},
        {"Манная крупа", "Крупы"},
        {"Помидоры", "Овощи"},
        {"Лук", "Овощи"},
        {"Чеснок", "Овощи"},
        {"Морковь", "Овощи"},
        {"Картофель", "Овощи"},
        {"Свёкла", "Овощи"},
        {"Капуста", "Овощи"},
        {"Перец сладкий", "Овощи"},
        {"Кабачок", "Овощи"},
        {"Огурец", "Овощи"},
        {"Банан", "Фрукты и ягоды"},
        {"Яблоко", "Фрукты и ягоды"},
        {"Лимон", "Фрукты и ягоды"},
        {"Ягоды", "Фрукты и ягоды"},
        {"Сахар", "Бакалея"},
        {"Соль", "Бакалея"},
        {"Растительное масло", "Бакалея"},
        {"Мёд", "Бакалея"},
        {"Соевый соус", "Бакалея"},
        {"Кунжут", "Бакалея"},
        {"Разрыхлитель", "Бакалея"},
        {"Какао", "Бакалея"},
        {"Шоколад тёмный", "Бакалея"},
        {"Томатная паста", "Бакалея"},
        {"Чечевица", "Бакалея"},
        {"Нут консервированный", "Бакалея"},
        {"Оливки", "Бакалея"},
        {"Перец чёрный", "Бакалея"},
        {"Паприка", "Бакалея"},
        {"Вода", "Бакалея"},
        {"Яйца", "Яйца"},
        {"Шампиньоны", "Грибы"},
        {"Хлеб пшеничный", "Хлеб"},
    };
    for (const auto &product : products) {
        if (!run("INSERT OR IGNORE INTO ingredients(name,category) VALUES (?,?)", {product.first, product.second})) return false;
    }
    const QList<QPair<QString, QString>> allergyLinks = {
        {"Творог", "Молоко"},
        {"Молоко", "Молоко"},
        {"Сыр", "Молоко"},
        {"Сливки", "Молоко"},
        {"Сливочное масло", "Молоко"},
        {"Йогурт", "Молоко"},
        {"Фета", "Молоко"},
        {"Мука", "Глютенсодержащие злаки"},
        {"Овсяные хлопья", "Глютенсодержащие злаки"},
        {"Макароны", "Глютенсодержащие злаки"},
        {"Манная крупа", "Глютенсодержащие злаки"},
        {"Хлеб пшеничный", "Глютенсодержащие злаки"},
        {"Яйца", "Яйца"},
        {"Лосось", "Рыба"},
        {"Тунец консервированный", "Рыба"},
        {"Соевый соус", "Соя"},
        {"Соевый соус", "Глютенсодержащие злаки"},
        {"Кунжут", "Кунжут"},
    };
    for (const auto &link : allergyLinks) {
        // Match existing allergen labels, including common alternative spellings.
        QStringList names{link.second};
        if (link.second == "Соя") names << "Соевые бобы" << "Соя и продукты её переработки";
        if (link.second == "Кунжут") names << "Семена кунжута";
        if (link.second == "Рыба") names << "Рыба и рыбные продукты";
        int allergenId = 0;
        for (const auto &name : names) {
            allergenId = idFor("SELECT id FROM allergens WHERE name = ?", name);
            if (allergenId < 0) return false;
            if (allergenId > 0) break;
        }
        if (!allergenId) { qWarning() << "Missing allergen label:" << link.second; continue; }
        const int ingredientId = idFor("SELECT id FROM ingredients WHERE name = ?", link.first);
        if (ingredientId <= 0 || !run("INSERT OR IGNORE INTO ingredient_allergens(ingredient_id,allergen_id) VALUES (?,?)", {ingredientId, allergenId})) return false;
    }
    struct Item { QString name; double amount; QString unit; };
    struct Dish { QString title, category; int minutes, servings; QString difficulty; double kcal, protein, fat, carbs; QString description, instructions; QList<Item> items; };
    const QList<Dish> dishes = {
        {"Сырники", "Завтраки", 25, 2, "Легко", 390,25,17,34, "Нежные творожные сырники с золотистой корочкой.", "1. Разомните творог вилкой, смешайте с яйцом и сахаром.\n2. Вмешайте муку, оставив немного для обваливания.\n3. Сформируйте шесть шайб и обваляйте в муке.\n4. Жарьте на среднем огне по 4 минуты с каждой стороны до готовности.", {
            {"Творог", 300, "г"},
            {"Яйца", 1, "шт."},
            {"Мука", 45, "г"},
            {"Сахар", 20, "г"},
            {"Растительное масло", 10, "мл"},
        }},
        {"Овсяная каша с бананом", "Завтраки", 15, 2, "Легко", 330,12,8,52, "Молочная овсянка с бананом и мёдом.", "1. Доведите молоко до слабого кипения.\n2. Всыпьте хлопья и варите 7–10 минут, помешивая.\n3. Нарежьте банан, добавьте в кашу.\n4. Разложите по тарелкам и полейте мёдом.", {
            {"Овсяные хлопья", 80, "г"},
            {"Молоко", 400, "мл"},
            {"Банан", 120, "г"},
            {"Мёд", 15, "г"},
        }},
        {"Шакшука", "Завтраки", 30, 2, "Легко", 270,15,18,12, "Яйца в густом томатном соусе со сладким перцем.", "1. Нарежьте лук, перец и помидоры.\n2. Обжарьте лук и перец 5 минут, добавьте чеснок и паприку.\n3. Добавьте помидоры и тушите 10 минут.\n4. Сделайте четыре углубления, разбейте яйца и готовьте под крышкой до полного схватывания белка и желтка.", {
            {"Яйца", 4, "шт."},
            {"Помидоры", 400, "г"},
            {"Перец сладкий", 150, "г"},
            {"Лук", 80, "г"},
            {"Чеснок", 8, "г"},
            {"Растительное масло", 15, "мл"},
            {"Паприка", 1, "ч. л."},
            {"Соль", 2, "г"},
        }},
        {"Гренки с яблоком", "Завтраки", 20, 2, "Легко", 340,12,12,46, "Мягкие молочные гренки с карамелизированным яблоком.", "1. Взбейте яйца с молоком.\n2. Обмакните ломтики хлеба и обжарьте на половине масла с обеих сторон.\n3. Нарежьте яблоко тонкими дольками.\n4. Потушите яблоко с оставшимся маслом и сахаром 5 минут, выложите на гренки.", {
            {"Хлеб пшеничный", 140, "г"},
            {"Яйца", 2, "шт."},
            {"Молоко", 100, "мл"},
            {"Яблоко", 180, "г"},
            {"Сливочное масло", 15, "г"},
            {"Сахар", 15, "г"},
        }},
        {"Гречка с грибами", "Обеды", 35, 2, "Легко", 350,12,12,49, "Рассыпчатая гречка с жареными шампиньонами и луком.", "1. Промойте гречку и варите в подсоленной воде 15–20 минут.\n2. Нарежьте грибы и лук.\n3. Обжарьте лук 3 минуты, добавьте грибы и готовьте до испарения жидкости.\n4. Смешайте с гречкой и прогрейте 2 минуты.", {
            {"Гречка", 150, "г"},
            {"Шампиньоны", 250, "г"},
            {"Лук", 100, "г"},
            {"Растительное масло", 20, "мл"},
            {"Вода", 300, "мл"},
            {"Соль", 3, "г"},
        }},
        {"Куриный суп с рисом", "Обеды", 50, 4, "Легко", 260,25,5,29, "Лёгкий суп с курицей, рисом и овощами.", "1. Залейте курицу водой, доведите до кипения и снимите пену.\n2. Варите 20 минут, затем добавьте нарезанные овощи.\n3. Через 10 минут всыпьте промытый рис.\n4. Варите до мягкости риса и полной готовности курицы (74 °C внутри), посолите.", {
            {"Курица", 400, "г"},
            {"Рис", 80, "г"},
            {"Картофель", 300, "г"},
            {"Морковь", 100, "г"},
            {"Лук", 80, "г"},
            {"Вода", 1600, "мл"},
            {"Соль", 5, "г"},
        }},
        {"Борщ с говядиной", "Обеды", 100, 4, "Средне", 330,24,13,29, "Насыщенный свекольный суп с говядиной и капустой.", "1. Нарежьте мясо, залейте водой и варите около часа, снимая пену.\n2. Натрите свёклу и морковь, нарежьте лук.\n3. Обжарьте овощи, добавьте пасту и лимонный сок, тушите 10 минут.\n4. В бульон добавьте картофель и капусту, варите 15 минут.\n5. Добавьте заправку, посолите и варите ещё 10 минут до мягкости мяса и овощей.", {
            {"Говядина", 400, "г"},
            {"Свёкла", 300, "г"},
            {"Капуста", 250, "г"},
            {"Картофель", 300, "г"},
            {"Морковь", 100, "г"},
            {"Лук", 100, "г"},
            {"Томатная паста", 40, "г"},
            {"Растительное масло", 20, "мл"},
            {"Лимон", 30, "г"},
            {"Вода", 1600, "мл"},
            {"Соль", 6, "г"},
        }},
        {"Чечевичный суп", "Обеды", 40, 3, "Легко", 310,17,8,43, "Густой суп из красной чечевицы с томатами.", "1. Промойте чечевицу.\n2. Обжарьте нарезанные лук и морковь 5 минут.\n3. Добавьте помидоры, паприку, чечевицу и воду.\n4. Варите 25 минут до мягкости, посолите и при желании измельчите блендером.", {
            {"Чечевица", 210, "г"},
            {"Помидоры", 250, "г"},
            {"Морковь", 100, "г"},
            {"Лук", 100, "г"},
            {"Растительное масло", 15, "мл"},
            {"Вода", 1000, "мл"},
            {"Соль", 4, "г"},
            {"Паприка", 1, "ч. л."},
        }},
        {"Плов с курицей", "Обеды", 55, 4, "Средне", 480,32,14,55, "Рис с курицей, морковью и ароматным чесноком.", "1. Промойте рис до прозрачной воды.\n2. Обжарьте кусочки курицы, добавьте лук и морковь, готовьте 8 минут.\n3. Добавьте специи, рис и горячую воду, не перемешивая слои.\n4. Тушите под крышкой 20–25 минут до готовности риса и курицы (74 °C внутри).\n5. Оставьте под крышкой 5 минут и перемешайте.", {
            {"Курица", 500, "г"},
            {"Рис", 280, "г"},
            {"Морковь", 250, "г"},
            {"Лук", 150, "г"},
            {"Чеснок", 20, "г"},
            {"Растительное масло", 40, "мл"},
            {"Вода", 550, "мл"},
            {"Соль", 6, "г"},
            {"Паприка", 2, "ч. л."},
        }},
        {"Лосось с картофелем", "Ужины", 40, 2, "Легко", 570,36,29,41, "Запечённый лосось с картофельными дольками и лимоном.", "1. Разогрейте духовку до 200 °C.\n2. Нарежьте картофель дольками, смешайте с маслом и солью, запекайте 20 минут.\n3. Приправьте рыбу, положите рядом с картофелем и добавьте лимон.\n4. Запекайте ещё 12–15 минут до готовности рыбы (63 °C внутри).", {
            {"Лосось", 320, "г"},
            {"Картофель", 450, "г"},
            {"Лимон", 60, "г"},
            {"Растительное масло", 15, "мл"},
            {"Соль", 3, "г"},
            {"Перец чёрный", 1, "г"},
        }},
        {"Курица терияки с рисом", "Ужины", 35, 2, "Средне", 530,42,12,63, "Куриное филе в сладко-солёном соусе с рисом и кунжутом.", "1. Промойте рис и отварите в воде.\n2. Нарежьте курицу кубиками и обжарьте в масле до 74 °C внутри.\n3. Смешайте соевый соус, мёд и чеснок, добавьте к курице.\n4. Прогрейте 3 минуты, подайте с рисом и кунжутом.", {
            {"Курица", 350, "г"},
            {"Рис", 140, "г"},
            {"Соевый соус", 40, "мл"},
            {"Мёд", 20, "г"},
            {"Чеснок", 10, "г"},
            {"Кунжут", 10, "г"},
            {"Растительное масло", 10, "мл"},
            {"Вода", 300, "мл"},
        }},
        {"Картофельная запеканка", "Ужины", 65, 4, "Средне", 490,29,24,39, "Слоёная запеканка с картофелем, фаршем и сыром.", "1. Очистите картофель и нарежьте тонкими кружками.\n2. Обжарьте лук и фарш до полной готовности (71 °C).\n3. Выложите картофель и фарш слоями в форму, влейте молоко, посолите.\n4. Накройте фольгой и запекайте 35 минут при 190 °C.\n5. Снимите фольгу, посыпьте сыром и запекайте ещё 10 минут до мягкости картофеля.", {
            {"Картофель", 700, "г"},
            {"Фарш говяжий", 400, "г"},
            {"Лук", 100, "г"},
            {"Сыр", 100, "г"},
            {"Молоко", 150, "мл"},
            {"Растительное масло", 10, "мл"},
            {"Соль", 5, "г"},
        }},
        {"Овощное рагу", "Ужины", 40, 3, "Легко", 240,6,9,34, "Тушёные сезонные овощи в томатном соусе.", "1. Нарежьте овощи кубиками.\n2. Обжарьте лук и морковь 5 минут.\n3. Добавьте картофель и перец, тушите под крышкой 10 минут.\n4. Добавьте кабачок и помидоры, посолите и тушите ещё 15 минут до мягкости.", {
            {"Кабачок", 350, "г"},
            {"Картофель", 350, "г"},
            {"Помидоры", 300, "г"},
            {"Морковь", 100, "г"},
            {"Лук", 100, "г"},
            {"Перец сладкий", 150, "г"},
            {"Растительное масло", 25, "мл"},
            {"Соль", 4, "г"},
        }},
        {"Паста с тунцом", "Ужины", 25, 2, "Легко", 480,32,12,60, "Макароны с тунцом в томатном соусе.", "1. Отварите макароны по инструкции.\n2. Обжарьте чеснок в масле 30 секунд.\n3. Добавьте нарезанные помидоры и тушите 8 минут.\n4. Добавьте тунец без жидкости и макароны, перемешайте и прогрейте 2 минуты.", {
            {"Макароны", 180, "г"},
            {"Тунец консервированный", 180, "г"},
            {"Помидоры", 300, "г"},
            {"Чеснок", 8, "г"},
            {"Растительное масло", 15, "мл"},
            {"Соль", 2, "г"},
        }},
        {"Салат с нутом", "Салаты", 15, 2, "Легко", 300,12,13,34, "Сытный свежий салат с нутом и лимонной заправкой.", "1. Слейте жидкость с нута и промойте его.\n2. Нарежьте огурец, помидоры и лук.\n3. Смешайте овощи с нутом.\n4. Заправьте маслом, лимонным соком и солью.", {
            {"Нут консервированный", 300, "г"},
            {"Огурец", 150, "г"},
            {"Помидоры", 200, "г"},
            {"Лук", 40, "г"},
            {"Лимон", 40, "г"},
            {"Растительное масло", 20, "мл"},
            {"Соль", 2, "г"},
        }},
        {"Греческий салат", "Салаты", 15, 2, "Легко", 310,10,25,12, "Свежие овощи с фетой, оливками и маслом.", "1. Нарежьте овощи крупными кусочками, лук полукольцами.\n2. Добавьте оливки и нарезанную фету.\n3. Смешайте масло с лимонным соком.\n4. Полейте салат заправкой непосредственно перед подачей.", {
            {"Помидоры", 250, "г"},
            {"Огурец", 200, "г"},
            {"Перец сладкий", 100, "г"},
            {"Лук", 40, "г"},
            {"Фета", 120, "г"},
            {"Оливки", 50, "г"},
            {"Растительное масло", 20, "мл"},
            {"Лимон", 30, "г"},
        }},
        {"Яблочная шарлотка", "Десерты", 55, 6, "Средне", 240,6,4,45, "Воздушный бисквит с яблочными дольками.", "1. Разогрейте духовку до 180 °C, смажьте форму.\n2. Взбейте яйца с сахаром до пышной светлой массы.\n3. Аккуратно вмешайте просеянную муку с разрыхлителем.\n4. Нарежьте яблоки, выложите в форму и залейте тестом.\n5. Выпекайте 35–40 минут до сухой шпажки.", {
            {"Яблоко", 500, "г"},
            {"Яйца", 4, "шт."},
            {"Мука", 160, "г"},
            {"Сахар", 130, "г"},
            {"Разрыхлитель", 5, "г"},
            {"Сливочное масло", 5, "г"},
        }},
        {"Шоколадный брауни", "Десерты", 45, 8, "Средне", 330,5,21,32, "Плотный шоколадный десерт с влажной серединой.", "1. Разогрейте духовку до 175 °C.\n2. Растопите шоколад с маслом и немного остудите.\n3. Смешайте яйца с сахаром, добавьте шоколадную массу.\n4. Вмешайте муку и какао, вылейте в форму с пергаментом.\n5. Выпекайте 25–30 минут до схватывания центра, остудите перед нарезкой.", {
            {"Шоколад тёмный", 180, "г"},
            {"Сливочное масло", 140, "г"},
            {"Яйца", 3, "шт."},
            {"Сахар", 150, "г"},
            {"Мука", 90, "г"},
            {"Какао", 20, "г"},
        }},
        {"Творожная запеканка", "Десерты", 50, 4, "Легко", 290,25,10,25, "Мягкая творожная запеканка с манной крупой.", "1. Залейте манку молоком на 10 минут.\n2. Смешайте творог, яйца, сахар и набухшую манку.\n3. Смажьте форму маслом и распределите массу.\n4. Выпекайте при 180 °C 35–40 минут до схватывания центра, немного остудите.", {
            {"Творог", 500, "г"},
            {"Яйца", 2, "шт."},
            {"Манная крупа", 60, "г"},
            {"Молоко", 100, "мл"},
            {"Сахар", 50, "г"},
            {"Сливочное масло", 10, "г"},
        }},
        {"Йогуртовый десерт с ягодами", "Десерты", 10, 2, "Легко", 220,10,6,32, "Слоёный десерт из натурального йогурта, ягод и мёда.", "1. Промойте свежие ягоды и обсушите.\n2. Подсушите хлопья на сухой сковороде 3 минуты и остудите.\n3. Выложите йогурт, ягоды и хлопья слоями в стаканы.\n4. Полейте мёдом и подавайте сразу.", {
            {"Йогурт", 300, "г"},
            {"Ягоды", 200, "г"},
            {"Мёд", 20, "г"},
            {"Овсяные хлопья", 30, "г"},
        }},
    };
    for (const auto &dish : dishes) {
        const int existing = idFor("SELECT id FROM recipes WHERE title = ?", dish.title);
        if (existing < 0) return false;
        if (existing > 0) continue; // Never overwrite an existing recipe.
        if (!run("INSERT OR IGNORE INTO categories(name) VALUES (?)", {dish.category})) return false;
        const int categoryId = idFor("SELECT id FROM categories WHERE name = ?", dish.category);
        if (categoryId <= 0) return false;
        QSqlQuery insert(db);
        if (!insert.prepare("INSERT INTO recipes(title,description,category_id,cooking_time,difficulty,servings,instructions,image_path,calories,proteins,fats,carbohydrates) VALUES (?,?,?,?,?,?,?,?,?,?,?,?)")) return false;
        const QVariantList values{dish.title,dish.description,categoryId,dish.minutes,dish.difficulty,dish.servings,dish.instructions,QStringLiteral(""),dish.kcal,dish.protein,dish.fat,dish.carbs};
        for (const auto &value : values) insert.addBindValue(value);
        if (!insert.exec()) { qCritical() << insert.lastError(); return false; }
        const int recipeId = insert.lastInsertId().toInt();
        insert.finish();
        if (recipeId <= 0) return false;
        for (const auto &item : dish.items) {
            const int ingredientId = idFor("SELECT id FROM ingredients WHERE name = ?", item.name);
            if (ingredientId <= 0 || !run("INSERT INTO recipe_ingredients(recipe_id,ingredient_id,amount,unit) VALUES (?,?,?,?)", {recipeId,ingredientId,item.amount,item.unit})) return false;
        }
    }
    return true;
}

// Однократная инициализация с поддержкой существующих баз.
bool SeedData::initialize(RecipeRepository &repository)
{
    QSqlDatabase db = QSqlDatabase::database();
    if (!db.isOpen() || !db.transaction()) {
        qCritical() << "Cannot start seed transaction:" << db.lastError().text();
        return false;
    }

    const auto fail = [&db]() {
        if (!db.rollback()) {
            qCritical() << "Seed rollback failed:" << db.lastError().text();
        }
        return false;
    };

    bool initialized = false;
    bool existingData = false;
    {
        QSqlQuery query(db);
        if (!query.exec(R"(
            SELECT value FROM app_settings
            WHERE key = 'seed_data_initialized'
        )")) {
            qCritical() << query.lastError().text();
            return fail();
        }
        initialized = query.next() && query.value(0).toString() == "1";
        query.finish();

        if (!initialized) {
            if (!query.exec(R"(
                SELECT EXISTS(SELECT 1 FROM recipes)
                    OR EXISTS(SELECT 1 FROM ingredients)
                    OR EXISTS(SELECT 1 FROM categories)
                    OR EXISTS(SELECT 1 FROM sqlite_sequence
                              WHERE name = 'recipes' AND seq > 0)
            )") || !query.next()) {
                qCritical() << "Cannot inspect existing data:" << query.lastError().text();
                return fail();
            }
            existingData = query.value(0).toBool();
        }
    }

    if (!initialized) {
        if (!existingData && !populateDemoData(repository)) {
            return fail();
        }

        QSqlQuery marker(db);
        if (!marker.exec(R"(
            INSERT INTO app_settings (key, value)
            VALUES ('seed_data_initialized', '1')
            ON CONFLICT(key) DO UPDATE SET value = excluded.value
        )")) {
            qCritical() << "Cannot save seed marker:" << marker.lastError().text();
            return fail();
        }
    }

    {
        QSqlQuery marker(db);
        if (!marker.exec("SELECT value FROM app_settings WHERE key = 'seed_recipes_v2'")) return fail();
        const bool v2 = marker.next() && marker.value(0).toString() == "1";
        marker.finish();
        if (!v2) {
            if (!populateRecipesV2(db)) return fail();
            if (!marker.exec("INSERT INTO app_settings(key,value) VALUES ('seed_recipes_v2','1') ON CONFLICT(key) DO UPDATE SET value=excluded.value")) return fail();
        }
    }
    if (!db.commit()) {
        qCritical() << "Seed commit failed:" << db.lastError().text();
        return fail();
    }

    qDebug() << (initialized ? "Seed already initialized" :
                 existingData ? "Existing database preserved" : "Demo data committed");
    return true;
}
