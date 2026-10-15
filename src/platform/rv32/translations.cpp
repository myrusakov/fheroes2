/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include "translations.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <vector>

#include "dialog_language_selection.h"
#include "ui_language.h"

namespace
{
    const char * stripContext( const char * text )
    {
        const char * const separator = std::strchr( text, '|' );
        return separator == nullptr ? text : separator + 1;
    }
}

fheroes2::LanguageSwitcher::LanguageSwitcher( const SupportedLanguage )
    : _currentLanguage()
{}

fheroes2::LanguageSwitcher::~LanguageSwitcher() = default;

std::pair<bool, bool> Translation::setLanguage( const std::string_view language )
{
    const bool isEnglish = language.empty() || language == "en" || language == "english";
    return { isEnglish, isEnglish };
}

bool Translation::setLanguage( const std::string & language, const std::string_view )
{
    return setLanguage( language ).second;
}

void Translation::reset() {}

const char * Translation::gettext( const char * text )
{
    return stripContext( text );
}

const char * Translation::gettext( const std::string & text )
{
    return stripContext( text.c_str() );
}

const char * Translation::ngettext( const char * singular, const char * plural, const size_t count )
{
    return stripContext( count == 1U ? singular : plural );
}

std::string Translation::StringLower( std::string text )
{
    std::transform( text.begin(), text.end(), text.begin(), []( const unsigned char character ) { return static_cast<char>( std::tolower( character ) ); } );
    return text;
}

const char * Translation::getNonTranslated( const char * text )
{
    return stripContext( text );
}

void StringReplaceWithLowercase( std::string & workString, const char * pattern, const std::string & replacement )
{
    const std::size_t position = workString.find( pattern );
    if ( position != std::string::npos ) {
        workString.replace( position, std::strlen( pattern ), Translation::StringLower( replacement ) );
    }
}

namespace fheroes2
{
    SupportedLanguage getResourceLanguage()
    {
        return SupportedLanguage::English;
    }

    SupportedLanguage getCurrentLanguage()
    {
        return SupportedLanguage::English;
    }

    std::vector<SupportedLanguage> getSupportedLanguages()
    {
        return { SupportedLanguage::English };
    }

    const char * getLanguageName( const SupportedLanguage )
    {
        return "English";
    }

    const char * getLanguageAbbreviation( const SupportedLanguage )
    {
        return "en";
    }

    SupportedLanguage getLanguageFromAbbreviation( const std::string & )
    {
        return SupportedLanguage::English;
    }

    SupportedLanguage selectLanguage( const std::vector<SupportedLanguage> &, const SupportedLanguage currentLanguage, const bool )
    {
        return currentLanguage;
    }

    void updateAlphabet( const std::string & ) {}

    void fixFrenchCharactersForMP2Map( std::string & )
    {
        // The first RV32 port uses the English resource set. The desktop
        // implementation only rewrites bytes from the original French assets.
    }
}
