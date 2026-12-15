#pragma once

#include "../disquetes/disquete.hpp"
#include "ResultadoValidacion.hpp"

class FloppyValidator
{
public:
    ResultadoValidacion validar(
        const Disquete& disquete
    ) const;
};
