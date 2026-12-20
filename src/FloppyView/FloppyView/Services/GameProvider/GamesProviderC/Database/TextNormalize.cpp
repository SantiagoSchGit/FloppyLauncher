#include "TextNormalize.hpp"

#include "Utf8.hpp"



namespace
{
    bool esEspacio(wchar_t caracter)
    {
        return caracter == L' ' || caracter == L'\t' ||
            caracter == L'\r' || caracter == L'\n';
    }
}

std::string normalizarNombre(const std::string& utf8)
{
    const std::wstring original = utf8ToWide(utf8);
    if (original.empty())
    {
        return {};
    }

    const int estimado = NormalizeString(
        NormalizationKD,
        original.c_str(),
        static_cast<int>(original.size()),
        nullptr,
        0);
    std::wstring descompuesto = original;
    if (estimado > 0)
    {
        descompuesto.assign(static_cast<std::size_t>(estimado), L'\0');
        const int escrito = NormalizeString(
            NormalizationKD,
            original.c_str(),
            static_cast<int>(original.size()),
            descompuesto.data(),
            estimado);
        if (escrito > 0)
        {
            descompuesto.resize(static_cast<std::size_t>(escrito));
        }
        else
        {
            descompuesto = original;
        }
    }

    std::wstring sinMarcas;
    sinMarcas.reserve(descompuesto.size());
    for (wchar_t caracter : descompuesto)
    {
        WORD tipo = 0;
        if (GetStringTypeW(CT_CTYPE3, &caracter, 1, &tipo) && (tipo & C3_NONSPACING))
        {
            continue;
        }

        sinMarcas.push_back(caracter);
    }

    if (sinMarcas.empty())
    {
        return {};
    }

    const int minusculas = LCMapStringEx(
        LOCALE_NAME_INVARIANT,
        LCMAP_LOWERCASE,
        sinMarcas.c_str(),
        static_cast<int>(sinMarcas.size()),
        nullptr,
        0,
        nullptr,
        nullptr,
        0);
    if (minusculas > 0)
    {
        std::wstring convertido(static_cast<std::size_t>(minusculas), L'\0');
        LCMapStringEx(
            LOCALE_NAME_INVARIANT,
            LCMAP_LOWERCASE,
            sinMarcas.c_str(),
            static_cast<int>(sinMarcas.size()),
            convertido.data(),
            minusculas,
            nullptr,
            nullptr,
            0);
        sinMarcas = std::move(convertido);
    }

    std::wstring compactado;
    compactado.reserve(sinMarcas.size());
    bool espacioPendiente = false;
    for (wchar_t caracter : sinMarcas)
    {
        if (esEspacio(caracter))
        {
            if (!compactado.empty())
            {
                espacioPendiente = true;
            }
            continue;
        }

        if (espacioPendiente)
        {
            compactado.push_back(L' ');
            espacioPendiente = false;
        }

        compactado.push_back(caracter);
    }

    return wideToUtf8(compactado);
}
