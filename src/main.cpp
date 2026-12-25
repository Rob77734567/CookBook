#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QCoreApplication>
#include <QDebug>

#include "database/DatabaseManager.h"
#include "database/SeedData.h"

#include "repositories/RecipeRepository.h"
#include "repositories/FavoriteRepository.h"
#include "repositories/AllergenRepository.h"
#include "repositories/IngredientRepository.h"

#include "models_qml/RecipeListModel.h"
#include "services/ImageManager.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    // Настройки приложения
    app.setOrganizationName("CookBook");
    app.setApplicationName("CookBook");

    // 1. Инициализация базы данных
    DatabaseManager database;

    if (!database.initializeDatabase()) {
        qCritical() << "Database initialization failed";
        return -1;
    }

    // 2. Создание репозитория рецептов
    RecipeRepository repository(database.database());

    // 3. Создание репозитория избранного
    FavoriteRepository favoriteRepository(database.database());

    // 4. Создание репозитория аллергенов
    AllergenRepository allergenRepository(database.database());

    // 5. Создание репозитория ингредиентов
    IngredientRepository ingredientRepository(database.database());

    // 6. Добавление начальных данных
    if (!SeedData::initialize(repository)) {
        qCritical() << "Seed data initialization failed";
        return -1;
    }

    // 7. Создание общей модели для QML
    RecipeListModel recipeModel(
        &repository,
        &favoriteRepository,
        &allergenRepository,
        &ingredientRepository
    );

    // 8. Сервис управления изображениями
    ImageManager imageManager;

    // 9. Создание QML-движка
    QQmlApplicationEngine engine;

    // Передача модели в QML
    engine.rootContext()->setContextProperty(
        "recipeModel",
        &recipeModel
    );

    // Передача сервиса изображений в QML
    engine.rootContext()->setContextProperty(
        "imageManager",
        &imageManager
    );

    // Обработка ошибки загрузки интерфейса
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() {
            QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection
    );

    // Загрузка главного интерфейса
    engine.loadFromModule("CookBook", "Main");

    return app.exec();
}
