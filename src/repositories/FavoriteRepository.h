
#pragma once

#include <QSqlDatabase>

class FavoriteRepository
{
public:
    explicit FavoriteRepository(
        const QSqlDatabase &database
    );

    bool isFavorite(int recipeId) const;

    bool add(int recipeId);

    bool remove(int recipeId);

private:
    QSqlDatabase m_database;
};
