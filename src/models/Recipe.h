
#pragma once

#include <QString>

struct Recipe
{
    int id = -1;

    QString title;
    QString description;

    int categoryId = -1;

    int cookingTime = 0;
    QString difficulty;

    int servings = 1;

    QString instructions;
    QString imagePath;

    double calories = 0.0;
    double proteins = 0.0;
    double fats = 0.0;
    double carbohydrates = 0.0;
};
