#pragma once

#include "../repositories/RecipeRepository.h"

class SeedData
{
public:
    static bool initialize(RecipeRepository &repository);
};
