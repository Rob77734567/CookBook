
#pragma once

#include <QSqlDatabase>
#include <QVariantList>

class AllergenRepository
{
public:

    explicit AllergenRepository(
        const QSqlDatabase &database
    );

    // ==========================================
    // Получение справочника аллергенов
    // ==========================================

    QVariantList getAllAllergens() const;

    // ==========================================
    // Получение ограничений пользователя
    // ==========================================

    QVariantList getUserAllergens() const;

    // ==========================================
    // Добавление аллергена в ограничения
    // ==========================================

    bool addUserAllergen(int allergenId);

    // ==========================================
    // Удаление аллергена из ограничений
    // ==========================================

    bool removeUserAllergen(int allergenId);

    // ==========================================
    // Проверка выбранного аллергена
    // ==========================================

    bool isUserAllergen(int allergenId) const;

    // ==========================================
    // Получение аллергенов ингредиента
    // ==========================================

    QVariantList getIngredientAllergens(
        int ingredientId
    ) const;

    // ==========================================
    // Получение аллергенов рецепта
    // ==========================================

    QVariantList getRecipeAllergens(
        int recipeId
    ) const;

private:

    QSqlDatabase m_database;
};
