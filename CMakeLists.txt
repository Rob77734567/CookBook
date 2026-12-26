
cmake_minimum_required(VERSION 3.21)

project(CookBook
    VERSION 1.0
    LANGUAGES CXX
)

# ==========================================
# Настройки C++
# ==========================================

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ==========================================
# Поиск Qt
# ==========================================

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Quick
    Gui
    QuickDialogs2
    Sql
)

qt_standard_project_setup(REQUIRES 6.5)

# ==========================================
# Исполняемый файл
# ==========================================

qt_add_executable(CookBookApp
    src/main.cpp

    # Database
    src/database/DatabaseManager.h
    src/database/DatabaseManager.cpp
    src/database/SeedData.h
    src/database/SeedData.cpp

    # Data models
    src/models/Recipe.h
    src/models/RecipeIngredient.h

    # Repositories
    src/repositories/RecipeRepository.h
    src/repositories/RecipeRepository.cpp
    src/repositories/FavoriteRepository.h
    src/repositories/FavoriteRepository.cpp
    src/repositories/AllergenRepository.h
    src/repositories/AllergenRepository.cpp
    src/repositories/IngredientRepository.h
    src/repositories/IngredientRepository.cpp

    # Services
    src/services/ImageManager.h
    src/services/ImageManager.cpp

    # QML models
    src/models_qml/RecipeListModel.h
    src/models_qml/RecipeListModel.cpp
)

# ==========================================
# QML module
# ==========================================

set_source_files_properties(qml/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE
)

qt_add_qml_module(CookBookApp
    URI CookBook
    VERSION 1.0

    QML_FILES
        qml/Theme.qml
        qml/components/AppButton.qml
        qml/components/RecipeCard.qml
        qml/Main.qml
        qml/pages/RecipePage.qml
        qml/pages/FavoritesPage.qml
        qml/pages/MyProductsPage.qml
        qml/pages/AllergensPage.qml
        qml/pages/RecipeEditorPage.qml
        qml/components/IngredientDialog.qml
)

# ==========================================
# Подключение библиотек
# ==========================================

target_link_libraries(CookBookApp
    PRIVATE
        Qt6::Quick
        Qt6::Gui
        Qt6::QuickDialogs2
        Qt6::Sql
)

# ==========================================
# Настройки Windows
# ==========================================

if(WIN32)
    set_target_properties(CookBook PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()
