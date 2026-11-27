/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2019 - 2026                                             *
 *                                                                         *
 *   Free Heroes2 Engine: http://sourceforge.net/projects/fheroes2         *
 *   Copyright (C) 2009 by Andrey Afletdinov <fheroes2@gmail.com>          *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/

#include "game_io.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <ostream>
#include <utility>

#include "campaign_savedata.h"
#include "campaign_scenariodata.h"
#include "dialog.h"
#include "game.h"
#include "game_language.h"
#include "game_over.h"
#include "logging.h"
#include "maps_fileinfo.h"
#include "save_format_version.h"
#include "serialize.h"
#include "settings.h"
#include "system.h"
#include "translations.h"
#include "ui_dialog.h"
#include "ui_font.h"
#include "ui_language.h"
#include "world.h"
#if !defined( FHEROES2_PLATFORM_RV32 )
#include "zzlib.h"
#else
#include "filesystem.h"
#endif

namespace
{
    const std::string autoSaveName{ "AUTOSAVE" };

#if defined( FHEROES2_PLATFORM_RV32 )
    const std::string quickSaveName{ "QUICKSAV" };
#else
    const std::string quickSaveName{ "QUICKSAVE" };
#endif

    const uint16_t saveFileMagicNumber{ 0xFF03 };

    uint16_t versionOfCurrentSaveFile = CURRENT_FORMAT_VERSION;

    std::string lastSaveName;

    struct HeaderSAV final
    {
        enum
        {
            REQUIRES_POL_RESOURCES = 0x4000
        };

        HeaderSAV() = default;

        HeaderSAV( const Maps::FileInfo & fi, const int32_t type, const uint32_t worldDay, const uint32_t worldWeek, const uint32_t worldMonth )
            : info( fi )
            , gameType( type )
        {
#if defined( FHEROES2_PLATFORM_RV32 )
            info.timestamp = 0;
#else
            info.timestamp = static_cast<uint32_t>( std::time( nullptr ) );
#endif
            info.worldDay = worldDay;
            info.worldWeek = worldWeek;
            info.worldMonth = worldMonth;

            if ( fi.version != GameVersion::SUCCESSION_WARS ) {
                requirements |= REQUIRES_POL_RESOURCES;
            }
        }

        uint16_t requirements{ 0 };
        Maps::FileInfo info;
        int32_t gameType{ 0 };
    };

    OStreamBase & operator<<( OStreamBase & stream, const HeaderSAV & hdr )
    {
        return stream << hdr.requirements << hdr.info << hdr.gameType;
    }

    IStreamBase & operator>>( IStreamBase & stream, HeaderSAV & hdr )
    {
        return stream >> hdr.requirements >> hdr.info >> hdr.gameType;
    }
}

bool Game::AutoSave()
{
    return Game::Save( System::concatPath( GetSaveDir(), autoSaveName + GetSaveFileExtension() ), true );
}

bool Game::QuickSave()
{
    return Game::Save( System::concatPath( GetSaveDir(), quickSaveName + GetSaveFileExtension() ), false );
}

bool Game::Save( const std::string & filePath, const bool autoSave /* = false */ )
{
    DEBUG_LOG( DBG_GAME, DBG_INFO, filePath )

    // Always use the latest version of the file save format
    SetVersionOfCurrentSaveFile( CURRENT_FORMAT_VERSION );
    const uint16_t saveFileVersion = CURRENT_FORMAT_VERSION;

    // Header
    const Settings & conf = Settings::Get();

    RWStreamBuf dataStream;
    dataStream.setBigendian( true );

    dataStream << World::Get() << conf << GameOver::Result::Get();
    if ( dataStream.fail() ) {
        return false;
    }

    if ( conf.isCampaignGameType() ) {
        dataStream << Campaign::CampaignSaveData::Get();
    }

    // End-of-data marker
    dataStream << saveFileMagicNumber;
    if ( dataStream.fail() ) {
        return false;
    }

#if defined( FHEROES2_PLATFORM_RV32 )
    // Keep the previous save intact while the world is being serialized and
    // the new file is being written. The final FAT directory-entry swap is
    // much shorter than the complete save operation.
    const std::string outputPath = System::concatPath( GetSaveDir(), "RV32TMP.sav" );
#else
    const std::string & outputPath = filePath;
#endif

    StreamFile fileStream;
    fileStream.setBigendian( true );

    if ( !fileStream.open( outputPath, "wb" ) ) {
        DEBUG_LOG( DBG_GAME, DBG_WARN, "Error opening the file " << outputPath )
        return false;
    }

    fileStream << saveFileMagicNumber << std::to_string( saveFileVersion ) << saveFileVersion
               << HeaderSAV( conf.getCurrentMapInfo(), conf.GameType(), world.GetDay(), world.GetWeek(), world.GetMonth() );
    if ( fileStream.fail() ) {
        return false;
    }
#if defined( FHEROES2_PLATFORM_RV32 )
    fileStream.put32( static_cast<uint32_t>( dataStream.size() ) );
    fileStream.putRaw( dataStream.data(), dataStream.size() );
    if ( fileStream.fail() ) {
        return false;
    }
    if ( !fileStream.close() ) {
        return false;
    }
    if ( rv32_filesystem_replace( outputPath.c_str(), filePath.c_str() ) != 0 ) {
        DEBUG_LOG( DBG_GAME, DBG_WARN, "Error replacing the file " << filePath )
        return false;
    }
#else
    if ( !Compression::zipStreamBuf( dataStream, fileStream ) ) {
        return false;
    }
#endif

    if ( !autoSave ) {
        Game::SetLastSaveName( filePath );
    }

    return true;
}

fheroes2::GameMode Game::Load( const std::string & filePath )
{
    DEBUG_LOG( DBG_GAME, DBG_INFO, filePath )

    const auto showGenericErrorMessage = []() {
#if defined( FHEROES2_RV32_WORLD_LOAD_TEST )
        std::puts( "RV32 save load error: corrupted data" );
#else
        fheroes2::showStandardTextMessage( _( "Error" ), _( "The save file is corrupted." ), Dialog::OK );
#endif
    };

    StreamFile fileStream;
    fileStream.setBigendian( true );

    if ( !fileStream.open( filePath, "rb" ) ) {
        DEBUG_LOG( DBG_GAME, DBG_WARN, "Error opening the file " << filePath )

#if defined( FHEROES2_RV32_WORLD_LOAD_TEST )
        std::puts( "RV32 save load error: open" );
#elif defined( FHEROES2_PLATFORM_RV32 )
        fheroes2::showStandardTextMessage( _( "Load Game" ), _( "No save files to load." ), Dialog::OK );
#else
        showGenericErrorMessage();
#endif

        return fheroes2::GameMode::CANCEL;
    }

    uint16_t magicNumber = 0;
    fileStream >> magicNumber;

    if ( magicNumber != saveFileMagicNumber ) {
        DEBUG_LOG( DBG_GAME, DBG_WARN, "Invalid file identifier in the file " << filePath )

        showGenericErrorMessage();

        return fheroes2::GameMode::CANCEL;
    }

    std::string saveFileVersionStr;
    uint16_t saveFileVersion = 0;

    fileStream >> saveFileVersionStr >> saveFileVersion;
    if ( fileStream.fail() ) {
        showGenericErrorMessage();
        return fheroes2::GameMode::CANCEL;
    }

    DEBUG_LOG( DBG_GAME, DBG_TRACE, "Version of the file " << filePath << ": " << saveFileVersion )

    if ( saveFileVersion > CURRENT_FORMAT_VERSION || saveFileVersion < LAST_SUPPORTED_FORMAT_VERSION ) {
        std::string errorMessage( _( "Unsupported save format: " ) );
        errorMessage += std::to_string( saveFileVersion );
        errorMessage += ".\n";
        errorMessage += _( "Current game version: " );
        errorMessage += std::to_string( CURRENT_FORMAT_VERSION );
        errorMessage += ".\n";
        errorMessage += _( "Last supported version: " );
        errorMessage += std::to_string( LAST_SUPPORTED_FORMAT_VERSION );
        errorMessage += ".\n";

#if defined( FHEROES2_RV32_WORLD_LOAD_TEST )
        std::printf( "RV32 save load error: unsupported version=%u\n", static_cast<unsigned>( saveFileVersion ) );
#else
        fheroes2::showStandardTextMessage( _( "Error" ), errorMessage, Dialog::OK );
#endif

        return fheroes2::GameMode::CANCEL;
    }

    SetVersionOfCurrentSaveFile( saveFileVersion );

    HeaderSAV header;
    fileStream >> header;

    Settings & conf = Settings::Get();
    // The main menu has not selected Standard/Campaign/Hot Seat yet. In that
    // state the save header is the authority; the fully serialized Settings
    // object below will restore the same value once the payload is read.
    if ( conf.GameType() == 0 && header.gameType != 0 ) {
        conf.SetGameType( header.gameType );
    }
    if ( ( conf.GameType() & header.gameType ) == 0 ) {
#if defined( FHEROES2_RV32_WORLD_LOAD_TEST )
        std::printf( "RV32 save load error: game type current=%d saved=%d\n", conf.GameType(), header.gameType );
#else
        fheroes2::showStandardTextMessage( _( "Error" ), _( "This file contains a save with an invalid game type." ), Dialog::OK );
#endif

        return fheroes2::GameMode::CANCEL;
    }

    RWStreamBuf dataStream;
    dataStream.setBigendian( true );

#if defined( FHEROES2_PLATFORM_RV32 )
    const uint32_t rawSize = fileStream.get32();
    const size_t payloadStart = fileStream.tell();
    const size_t fileSize = fileStream.size();
    if ( fileStream.fail() || rawSize < 2 || payloadStart > fileSize || rawSize != fileSize - payloadStart ) {
        showGenericErrorMessage();
        return fheroes2::GameMode::CANCEL;
    }
    const std::vector<uint8_t> rawData = fileStream.getRaw( rawSize );
    if ( fileStream.fail() || rawData.size() != rawSize || rawData[rawSize - 2] != ( saveFileMagicNumber >> 8 ) || rawData.back() != ( saveFileMagicNumber & 0xFF ) ) {
        showGenericErrorMessage();
        return fheroes2::GameMode::CANCEL;
    }
    dataStream.putRaw( rawData.data(), rawData.size() );
#else
    if ( !Compression::unzipStream( fileStream, dataStream ) ) {
        showGenericErrorMessage();
        return fheroes2::GameMode::CANCEL;
    }
#endif

    if ( ( header.requirements & HeaderSAV::REQUIRES_POL_RESOURCES ) && !conf.isPriceOfLoyaltySupported() ) {
        fheroes2::showStandardTextMessage( _( "Error" ),
                                           _( "This save file requires \"The Price of Loyalty\" game assets, but they have not been provided to the engine." ),
                                           Dialog::OK );

        return fheroes2::GameMode::CANCEL;
    }

    dataStream >> World::Get() >> conf >> GameOver::Result::Get();
    if ( dataStream.fail() ) {
        showGenericErrorMessage();
        return fheroes2::GameMode::CANCEL;
    }

    fheroes2::GameMode returnValue = fheroes2::GameMode::START_GAME;

    if ( conf.isCampaignGameType() ) {
        Campaign::CampaignSaveData & saveData = Campaign::CampaignSaveData::Get();
        dataStream >> saveData;

        if ( !saveData.isStarting() && saveData.getCurrentScenarioInfoId() == saveData.getLastCompletedScenarioInfoID() ) {
            // This is the end of the current scenario. We should show next scenario selection.
            returnValue = fheroes2::GameMode::COMPLETE_CAMPAIGN_SCENARIO_FROM_LOAD_FILE;
        }
    }

    uint16_t endOfDataMarker = 0;
    dataStream >> endOfDataMarker;
    if ( dataStream.fail() || endOfDataMarker != saveFileMagicNumber ) {
        showGenericErrorMessage();
        return fheroes2::GameMode::CANCEL;
    }

    // Settings should contain the full path to the current map file, if this map is available
    conf.getCurrentMapInfo().filename = Settings::GetLastFile( "maps", System::GetFileName( conf.getCurrentMapInfo().filename ) );

    if ( !conf.loadedFileLanguage().empty() && conf.loadedFileLanguage() != "en" && conf.loadedFileLanguage() != conf.getGameLanguage() ) {
        std::string warningMessage( _( "This saved game is localized to '" ) );
        warningMessage.append( fheroes2::getLanguageName( fheroes2::getLanguageFromAbbreviation( conf.loadedFileLanguage() ) ) );
        warningMessage.append( _( "' language, but the current language of the game is '" ) );
        warningMessage.append( fheroes2::getLanguageName( fheroes2::getLanguageFromAbbreviation( conf.getGameLanguage() ) ) );
        warningMessage += "'.";

        fheroes2::showStandardTextMessage( _( "Warning" ), warningMessage, Dialog::OK );
    }

    Game::SetLastSaveName( filePath );
    conf.SetGameType( conf.GameType() | Game::TYPE_LOADFILE );

    static_assert( LAST_SUPPORTED_FORMAT_VERSION < FORMAT_VERSION_1109_RELEASE, "Remove the logic below." );
    if ( Game::GetVersionOfCurrentSaveFile() < FORMAT_VERSION_1109_RELEASE && header.info.version != GameVersion::RESURRECTION
         && fheroes2::getCurrentLanguage() == fheroes2::SupportedLanguage::French && fheroes2::getResourceLanguage() == fheroes2::SupportedLanguage::French ) {
        // Text strings should not contain special ASCII characters. These characters can appear by 2 reasons:
        // - hacked maps
        // - using a French version of the original Editor
        // Therefore, we try to fix them here.

        fheroes2::fixFrenchCharactersForMP2Map( header.info.name );
        fheroes2::fixFrenchCharactersForMP2Map( header.info.description );

        world.fixFrenchCharactersInStrings();
    }

    return returnValue;
}

bool Game::LoadSAV2FileInfo( std::string filePath, Maps::FileInfo & fileInfo )
{
    DEBUG_LOG( DBG_GAME, DBG_INFO, filePath )

    StreamFile fs;
    fs.setBigendian( true );

    if ( !fs.open( filePath, "rb" ) ) {
        DEBUG_LOG( DBG_GAME, DBG_WARN, "Error opening the file " << filePath )
        return false;
    }

    uint16_t magicNumber = 0;
    fs >> magicNumber;

    if ( magicNumber != saveFileMagicNumber ) {
        DEBUG_LOG( DBG_GAME, DBG_WARN, "Invalid file identifier in the file " << filePath )
        return false;
    }

    std::string saveFileVersionStr;
    uint16_t saveFileVersion = 0;

    fs >> saveFileVersionStr >> saveFileVersion;

    DEBUG_LOG( DBG_GAME, DBG_TRACE, "Version of the file " << filePath << ": " << saveFileVersion )

    if ( saveFileVersion > CURRENT_FORMAT_VERSION || saveFileVersion < LAST_SUPPORTED_FORMAT_VERSION ) {
        return false;
    }

    SetVersionOfCurrentSaveFile( saveFileVersion );

    HeaderSAV header;
    fs >> header;

    if ( fs.fail() ) {
        return false;
    }

    if ( ( Settings::Get().GameType() & header.gameType ) == 0 ) {
        return false;
    }

    fileInfo = std::move( header.info );
    fileInfo.filename = std::move( filePath );

    return true;
}

void Game::SetVersionOfCurrentSaveFile( const uint16_t version )
{
    versionOfCurrentSaveFile = version;
}

uint16_t Game::GetVersionOfCurrentSaveFile()
{
    return versionOfCurrentSaveFile;
}

const std::string & Game::GetLastSaveName()
{
    return lastSaveName;
}

void Game::SetLastSaveName( const std::string & name )
{
    lastSaveName = name;
}

std::string Game::GetSaveDir()
{
    return System::concatPath( System::concatPath( System::GetDataDirectory( "fheroes2" ), "files" ), "save" );
}

std::string Game::GetSaveFileBaseName()
{
    std::string baseName = Settings::Get().getCurrentMapInfo().name;

    // Replace all non-ASCII characters by exclamation marks
    std::replace_if( baseName.begin(), baseName.end(), []( const unsigned char c ) { return ( c > 127 ); }, '!' );
    // Remove all non-printable characters
    baseName.erase( std::remove_if( baseName.begin(), baseName.end(), []( const unsigned char c ) { return !std::isprint( c ); } ), baseName.end() );
    // Replace all remaining non-alphanumeric characters (excluding exclamation marks) by underscores
    std::replace_if( baseName.begin(), baseName.end(), []( const unsigned char c ) { return ( c != '!' && !std::isalnum( c ) ); }, '_' );
    // If in the end there are no characters left, set the base name to "newgame"
    if ( baseName.empty() ) {
        baseName = "newgame";
    }

    return baseName;
}

std::string Game::GetSaveFileExtension()
{
    return GetSaveFileExtension( Settings::Get().GameType() );
}

std::string Game::GetSaveFileExtension( const int gameType )
{
    if ( gameType & Game::TYPE_STANDARD )
        return ".sav";
#if defined( FHEROES2_PLATFORM_RV32 )
    else if ( gameType & Game::TYPE_CAMPAIGN )
        return ".svc";
    else if ( gameType & Game::TYPE_HOTSEAT )
        return ".svh";
#else
    else if ( gameType & Game::TYPE_CAMPAIGN )
        return ".savc";
    else if ( gameType & Game::TYPE_HOTSEAT )
        return ".savh";
#endif

    return ".savm";
}

bool Game::SaveCompletedCampaignScenario()
{
#if defined( FHEROES2_PLATFORM_RV32 )
    return Save( System::concatPath( GetSaveDir(), "COMPLETE" + GetSaveFileExtension() ) );
#else
    return Save( System::concatPath( GetSaveDir(), GetSaveFileBaseName() ) + "_Complete" + GetSaveFileExtension() );
#endif
}
