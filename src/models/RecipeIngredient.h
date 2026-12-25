
#pragma once

#include <QString>

struct RecipeIngredient
{
    int ingredientId = -1;

    QString name;
    double amount = 0.0;
    QString unit;
};
