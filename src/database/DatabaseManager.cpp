
#include "DatabaseManager.h"

#include <QDebug>
#include <QDir>
#include <QStandardPaths>
#include <QSqlQuery>
#include <QSqlError>
#include <QStringList>

// =====================================================
// Конструктор
// =====================================================

DatabaseManager::DatabaseManager()
{
}

// =====================================================
// Подключение к базе данных
// =====================================================

bool DatabaseManager::connect()
{
    const QString directory =
        QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation
        );

    if (!QDir().mkpath(directory)) {
        qCritical() << "Cannot create database directory";
        return false;
    }

    const QString databasePath =
        directory + "/cookbook.db";

    m_database = QSqlDatabase::addDatabase("QSQLITE");
    m_database.setDatabaseName(databasePath);

    if (!m_database.open()) {
        qCritical() << "Database connection error:"
                    << m_database.lastError().text();
        return false;
    }

    qDebug() << "Database connected:" << databasePath;

    QSqlQuery foreignKeys(m_database);

    if (!foreignKeys.exec("PRAGMA foreign_keys = ON")) {
        qCritical() << "Cannot enable foreign keys:"
                    << foreignKeys.lastError().text();
        return false;
    }

    return true;
}

// =====================================================
// Создание таблиц
// =====================================================

bool DatabaseManager::createTables()
{
    const QStringList queries = {

        // =============================================
        // Служебные настройки приложения
        // =============================================

        R"(
            CREATE TABLE IF NOT EXISTS app_settings (
                key TEXT PRIMARY KEY NOT NULL,
                value TEXT NOT NULL
            )
        )",


        // =============================================
        // Категории рецептов
        // =============================================

        R"(
            CREATE TABLE IF NOT EXISTS categories (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL UNIQUE
            )
        )",

        // =============================================
        // Рецепты
        // =============================================

        R"(
            CREATE TABLE IF NOT EXISTS recipes (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                title TEXT NOT NULL,
                description TEXT,
                category_id INTEGER,
                cooking_time INTEGER NOT NULL DEFAULT 0,
                difficulty TEXT,
                servings INTEGER NOT NULL DEFAULT 1,
                instructions TEXT,
                image_path TEXT,
                calories REAL DEFAULT 0,
                proteins REAL DEFAULT 0,
                fats REAL DEFAULT 0,
                carbohydrates REAL DEFAULT 0,

                FOREIGN KEY (category_id)
                    REFERENCES categories(id)
            )
        )",

        // =============================================
        // Ингредиенты
        // =============================================

        R"(
            CREATE TABLE IF NOT EXISTS ingredients (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL UNIQUE,
                category TEXT
            )
        )",

        // =============================================
        // Ингредиенты рецептов
        // =============================================

        R"(
            CREATE TABLE IF NOT EXISTS recipe_ingredients (
                recipe_id INTEGER NOT NULL,
                ingredient_id INTEGER NOT NULL,
                amount REAL NOT NULL,
                unit TEXT NOT NULL,

                PRIMARY KEY (recipe_id, ingredient_id),

                FOREIGN KEY (recipe_id)
                    REFERENCES recipes(id) ON DELETE CASCADE,

                FOREIGN KEY (ingredient_id)
                    REFERENCES ingredients(id)
            )
        )",

        // =============================================
        // Справочник аллергенов
        // =============================================

        R"(
            CREATE TABLE IF NOT EXISTS allergens (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                name TEXT NOT NULL UNIQUE
            )
        )",

        // =============================================
        // Связь ингредиентов с аллергенами
        // =============================================

        R"(
            CREATE TABLE IF NOT EXISTS ingredient_allergens (
                ingredient_id INTEGER NOT NULL,
                allergen_id INTEGER NOT NULL,

                PRIMARY KEY (ingredient_id, allergen_id),

                FOREIGN KEY (ingredient_id)
                    REFERENCES ingredients(id) ON DELETE CASCADE,

                FOREIGN KEY (allergen_id)
                    REFERENCES allergens(id) ON DELETE CASCADE
            )
        )",

        // =============================================
        // Избранное
        // =============================================

        R"(
            CREATE TABLE IF NOT EXISTS favorites (
                recipe_id INTEGER PRIMARY KEY,
                created_at TEXT DEFAULT CURRENT_TIMESTAMP,

                FOREIGN KEY (recipe_id)
                    REFERENCES recipes(id) ON DELETE CASCADE
            )
        )",

        // =============================================
        // Продукты пользователя
        // =============================================

        R"(
            CREATE TABLE IF NOT EXISTS user_ingredients (
                ingredient_id INTEGER PRIMARY KEY,

                FOREIGN KEY (ingredient_id)
                    REFERENCES ingredients(id) ON DELETE CASCADE
            )
        )",

        // =============================================
        // Аллергены пользователя
        // =============================================

        R"(
            CREATE TABLE IF NOT EXISTS user_allergens (
                allergen_id INTEGER PRIMARY KEY,

                FOREIGN KEY (allergen_id)
                    REFERENCES allergens(id) ON DELETE CASCADE
            )
        )"
    };

    // Выполнение SQL-запросов
    for (const QString &sql : queries) {
        QSqlQuery query(m_database);

        if (!query.exec(sql)) {
            qCritical() << "Table creation error:"
                        << query.lastError().text();

            return false;
        }
    }

    // =============================================
    // Заполнение справочника аллергенов
    // =============================================

    const QStringList defaultAllergens = {
        "Глютенсодержащие злаки",
        "Ракообразные",
        "Яйца",
        "Рыба",
        "Арахис",
        "Соя",
        "Молоко",
        "Орехи",
        "Сельдерей",
        "Горчица",
        "Кунжут",
        "Диоксид серы и сульфиты",
        "Люпин",
        "Моллюски"
    };

    QSqlQuery allergenQuery(m_database);

    allergenQuery.prepare(R"(
        INSERT OR IGNORE INTO allergens (name)
        VALUES (:name)
    )");

    for (const QString &allergen : defaultAllergens) {
        allergenQuery.bindValue(":name", allergen);

        if (!allergenQuery.exec()) {
            qCritical() << "Allergen initialization error:"
                        << allergenQuery.lastError().text();

            return false;
        }
    }

    // =============================================
    // Индексы для ускорения поиска
    // =============================================

    const QStringList indexQueries = {
        "CREATE INDEX IF NOT EXISTS idx_recipe_ingredients_recipe "
        "ON recipe_ingredients(recipe_id)",

        "CREATE INDEX IF NOT EXISTS idx_recipe_ingredients_ingredient "
        "ON recipe_ingredients(ingredient_id)",

        "CREATE INDEX IF NOT EXISTS idx_ingredient_allergens_ingredient "
        "ON ingredient_allergens(ingredient_id)",

        "CREATE INDEX IF NOT EXISTS idx_ingredient_allergens_allergen "
        "ON ingredient_allergens(allergen_id)",

        "CREATE INDEX IF NOT EXISTS idx_user_ingredients_ingredient "
        "ON user_ingredients(ingredient_id)"
    };

    for (const QString &sql : indexQueries) {
        QSqlQuery query(m_database);

        if (!query.exec(sql)) {
            qCritical() << "Index creation error:"
                        << query.lastError().text();

            return false;
        }
    }

    qDebug() << "Database tables created successfully";
    qDebug() << "Allergen directory initialized successfully";

    return true;
}

// =====================================================
// Инициализация базы данных
// =====================================================

bool DatabaseManager::initializeDatabase()
{
    if (!connect()) {
        return false;
    }

    if (!createTables()) {
        return false;
    }

    return true;
}

// =====================================================
// Получение подключения к базе данных
// =====================================================

QSqlDatabase DatabaseManager::database() const
{
    return m_database;
}
