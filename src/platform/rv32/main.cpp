/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2026                                                    *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <vector>

#include "agg.h"
#include "army.h"
#include "battle_arena.h"
#include "battle_army.h"
#include "campaign_data.h"
#include "campaign_savedata.h"
#include "castle.h"
#include "cursor.h"
#include "filesystem.h"
#include "game.h"
#include "game_assets.h"
#include "game_credits.h"
#include "game_delays.h"
#include "game_hotkeys.h"
#include "game_interface.h"
#include "heroes.h"
#include "icn.h"
#include "image.h"
#include "image_palette.h"
#include "kingdom.h"
#include "localevent.h"
#include "maps.h"
#include "maps_fileinfo.h"
#include "maps_tiles.h"
#include "maps_tiles_helper.h"
#include "monster.h"
#include "mp2.h"
#include "payment.h"
#include "players.h"
#include "rand.h"
#include "resource.h"
#include "route.h"
#include "screen.h"
#include "settings.h"
#include "system.h"
#include "ui_language.h"
#include "week.h"
#include "world.h"

namespace
{
    constexpr uintptr_t uartDataRegister = 0x10000000U;

    void writeToConsole( const char * text )
    {
        volatile uint32_t * const uart = reinterpret_cast<volatile uint32_t *>( uartDataRegister );
        while ( *text != '\0' ) {
            *uart = static_cast<uint8_t>( *text++ );
        }
    }

    void writeUnsignedToConsole( uint32_t value )
    {
        char digits[10];
        uint32_t count = 0;

        do {
            digits[count++] = static_cast<char>( '0' + value % 10U );
            value /= 10U;
        } while ( value != 0U );

        while ( count != 0U ) {
            volatile uint32_t * const uart = reinterpret_cast<volatile uint32_t *>( uartDataRegister );
            *uart = static_cast<uint8_t>( digits[--count] );
        }
    }

    int fail( const char * message )
    {
        writeToConsole( "fheroes2 RV32 bootstrap failed: " );
        writeToConsole( message );
        writeToConsole( "\n" );
        return 1;
    }

#if defined( FHEROES2_RV32_WORLD_LOAD_TEST )
    int runWorldLoadTest()
    {
        MapsFileInfoList maps = Maps::getAllMapFileInfos( 1 );
        if ( maps.empty() ) {
            return fail( "MP2 lookup" );
        }

        Settings & settings = Settings::Get();
        if ( !settings.Save( Settings::configFileName ) ) {
            return fail( "in-memory configuration save" );
        }
        const auto mapIterator = std::min_element( maps.begin(), maps.end(), []( const Maps::FileInfo & left, const Maps::FileInfo & right ) {
            const bool leftBase = left.version == GameVersion::SUCCESSION_WARS;
            const bool rightBase = right.version == GameVersion::SUCCESSION_WARS;
            if ( leftBase != rightBase ) {
                return leftBase;
            }
            return static_cast<uint32_t>( left.width ) * left.height < static_cast<uint32_t>( right.width ) * right.height;
        } );
        settings.setCurrentMapInfo( *mapIterator );
        settings.SetGameType( Game::TYPE_STANDARD );
        settings.GetPlayers().SetStartGame();

        const Maps::FileInfo & mapInfo = settings.getCurrentMapInfo();
        if ( !world.LoadMapMP2( mapInfo.filename, mapInfo.version == GameVersion::SUCCESSION_WARS ) ) {
            return fail( "MP2 world load" );
        }

        writeToConsole( "fheroes2 MP2 world load OK\n" );
        writeToConsole( "map=" );
        writeToConsole( mapInfo.name.c_str() );
        writeToConsole( " width=" );
        writeUnsignedToConsole( static_cast<uint32_t>( world.w() ) );
        writeToConsole( " height=" );
        writeUnsignedToConsole( static_cast<uint32_t>( world.h() ) );
        writeToConsole( " tiles=" );
        writeUnsignedToConsole( static_cast<uint32_t>( world.getSize() ) );
        writeToConsole( " castles=" );
        writeUnsignedToConsole( static_cast<uint32_t>( world.getCastleCount() ) );
        writeToConsole( " players=" );
        writeUnsignedToConsole( static_cast<uint32_t>( settings.GetPlayers().size() ) );
        writeToConsole( "\n" );
        Game::StartGame();

        const VecHeroes & heroes = world.GetKingdom( settings.CurrentColor() ).GetHeroes();
        if ( heroes.empty() || heroes.front() == nullptr ) {
            return fail( "hero movement setup" );
        }

        Heroes & hero = *heroes.front();
        if ( !hero.GetArmy().isValid() || hero.GetArmy().GetOccupiedSlotCount() == 0 ) {
            return fail( "hero army setup" );
        }

        writeToConsole( "fheroes2 hero army OK stacks=" );
        writeUnsignedToConsole( static_cast<uint32_t>( hero.GetArmy().GetOccupiedSlotCount() ) );
        writeToConsole( "\n" );

        const fheroes2::Sprite & inactiveMovementButton = Assets::getImage( ICN::ADVBTNS, 18 );
        if ( inactiveMovementButton.width() != 36 || inactiveMovementButton.height() != 36 ) {
            return fail( "inactive movement button asset" );
        }

        const fheroes2::Sprite & heroDialogExitButton = Assets::getImage( ICN::HSBTNS, 2 );
        if ( heroDialogExitButton.empty() ) {
            return fail( "hero dialog exit button asset" );
        }

        if ( Assets::getImage( ICN::BUTTON_VERTICAL_DISMISS, 0 ).empty() || Assets::getImage( ICN::BUTTON_VERTICAL_DISMISS, 1 ).empty()
             || Assets::getImage( ICN::DISMISS_HERO_DISABLED_BUTTON, 0 ).empty() ) {
            return fail( "hero dialog dismiss button asset" );
        }

        const int dialogButtonIcnIds[] = { ICN::UNIFORM_GOOD_OKAY_BUTTON, ICN::UNIFORM_GOOD_CANCEL_BUTTON, ICN::BUTTON_SMALL_YES_GOOD, ICN::BUTTON_SMALL_NO_GOOD };
        for ( const int icnId : dialogButtonIcnIds ) {
            const fheroes2::Sprite & releasedButton = Assets::getImage( icnId, 0 );
            const fheroes2::Sprite & pressedButton = Assets::getImage( icnId, 1 );
            if ( releasedButton.empty() || pressedButton.empty() ) {
                return fail( "dialog button asset" );
            }
        }

        const int fileDialogButtonIcnIds[] = { ICN::BUTTONS_FILE_DIALOG_GOOD, ICN::BUTTONS_FILE_DIALOG_EVIL };
        for ( const int icnId : fileDialogButtonIcnIds ) {
            if ( Assets::getImageCount( icnId ) != 12 ) {
                return fail( "file dialog button count" );
            }

            for ( uint32_t imageId = 0; imageId < 12; ++imageId ) {
                if ( Assets::getImage( icnId, imageId ).empty() ) {
                    return fail( "file dialog button asset" );
                }
            }
        }

        const int castleButtonIcnIds[] = { ICN::BUTTON_EXIT_TOWN, ICN::BUTTON_GUILDWELL_EXIT };
        for ( const int icnId : castleButtonIcnIds ) {
            if ( Assets::getImage( icnId, 0 ).empty() || Assets::getImage( icnId, 1 ).empty() ) {
                return fail( "castle button asset" );
            }
        }

        if ( Assets::getImage( ICN::KNIGHT_CASTLE_LEFT_FARM, 0 ).empty() || Assets::getImage( ICN::CASLWIND_EVIL, 0 ).empty()
             || Assets::getImage( ICN::BUTTON_VIRTUAL_KEYBOARD_GOOD, 0 ).empty() ) {
            return fail( "generated H2D and castle assets" );
        }

        const fheroes2::Sprite & monsterImage = Assets::getImage( ICN::MINI_MONSTER_IMAGE, 0 );
        const fheroes2::Sprite & monsterShadow = Assets::getImage( ICN::MINI_MONSTER_SHADOW, 0 );
        if ( monsterImage.empty() || monsterShadow.empty() ) {
            return fail( "adventure monster assets" );
        }

        const uint32_t animationIndex = Game::getAdventureMapAnimationIndex();
        Game::updateAdventureMapAnimationIndex();
        if ( Game::getAdventureMapAnimationIndex() == animationIndex ) {
            return fail( "adventure map animation" );
        }

        const int32_t sourceIndex = hero.GetIndex();
        int32_t destinationIndex = -1;

        for ( const int32_t tileIndex : Maps::getAroundIndexes( sourceIndex ) ) {
            if ( world.getTile( tileIndex ).getMainObjectType() != MP2::OBJ_NONE ) {
                continue;
            }

            hero.calculatePath( tileIndex );
            if ( hero.GetPath().GetDestinationIndex() == tileIndex && hero.GetPath().isValidForMovement() ) {
                destinationIndex = tileIndex;
                break;
            }
        }

        if ( destinationIndex < 0 ) {
            return fail( "hero movement path" );
        }

        hero.GetPath().Reset();
        Interface::AdventureMap & interface = Interface::AdventureMap::Get();
        interface.SetFocus( &hero, false );
        interface.updateCursor( destinationIndex );
        interface.mouseCursorAreaClickLeft( destinationIndex );

        if ( hero.GetPath().GetDestinationIndex() != destinationIndex || !hero.GetPath().isValidForMovement() || !hero.GetPath().isShow()
             || hero.Modes( Heroes::ENABLEMOVE ) ) {
            return fail( "hero path selection" );
        }

        interface.updateCursor( destinationIndex );
        interface.mouseCursorAreaClickLeft( destinationIndex );
        if ( !hero.Modes( Heroes::ENABLEMOVE ) ) {
            return fail( "hero movement start" );
        }

        const uint32_t movementPointsBefore = hero.GetMovePoints();
        hero.Move( true );
        hero.SetMove( false );

        if ( hero.GetIndex() != destinationIndex || world.getTile( sourceIndex ).getHero() != nullptr || world.getTile( destinationIndex ).getHero() != &hero
             || hero.GetMovePoints() >= movementPointsBefore ) {
            return fail( "hero movement result" );
        }

        writeToConsole( "fheroes2 hero movement OK from=" );
        writeUnsignedToConsole( static_cast<uint32_t>( sourceIndex ) );
        writeToConsole( " to=" );
        writeUnsignedToConsole( static_cast<uint32_t>( destinationIndex ) );
        writeToConsole( " movement_points=" );
        writeUnsignedToConsole( movementPointsBefore );
        writeToConsole( "->" );
        writeUnsignedToConsole( hero.GetMovePoints() );
        writeToConsole( "\n" );

        int32_t resourceIndex = -1;
        for ( int32_t tileIndex = 0; tileIndex < world.getSize(); ++tileIndex ) {
            if ( world.getTile( tileIndex ).getMainObjectType() == MP2::OBJ_RESOURCE ) {
                resourceIndex = tileIndex;
                break;
            }
        }

        if ( resourceIndex < 0 ) {
            return fail( "map resource lookup" );
        }

        const Funds fundsBefore = hero.GetKingdom().GetFunds();
        hero.Action( resourceIndex );
        const Funds & fundsAfter = hero.GetKingdom().GetFunds();
        if ( fundsAfter == fundsBefore || world.getTile( resourceIndex ).getMainObjectType() == MP2::OBJ_RESOURCE ) {
            return fail( "resource action" );
        }

        writeToConsole( "fheroes2 original resource action OK tile=" );
        writeUnsignedToConsole( static_cast<uint32_t>( resourceIndex ) );
        writeToConsole( "\n" );

        Kingdom & kingdom = hero.GetKingdom();
        const VecCastles & castles = kingdom.GetCastles();
        if ( castles.empty() || castles.front() == nullptr ) {
            return fail( "castle dialog setup" );
        }

        Castle * castle = nullptr;
        for ( Castle * candidate : castles ) {
            if ( candidate != nullptr && candidate->isCastle() && world.GetHero( *candidate ) == nullptr ) {
                castle = candidate;
                break;
            }
        }
        if ( castle == nullptr ) {
            return fail( "empty castle lookup" );
        }

        Game::OpenCastleDialog( *castle, false, true );
        writeToConsole( "fheroes2 original castle dialog OK\n" );

        // Render the original construction screen before exercising its game
        // rules. The test-only exit in Castle::_openConstructionDialog() keeps
        // this headless executable from waiting for host mouse input.
        castle->OpenDialog( true, false, false, true );

        kingdom.AddFundsResource( Funds( 10000, 10000, 10000, 10000, 10000, 10000, 100000 ) );
        const uint32_t buildingCandidates[] = { BUILD_TAVERN,      BUILD_MARKETPLACE, BUILD_WELL,        BUILD_STATUE,      BUILD_MAGEGUILD1,  DWELLING_MONSTER1,
                                                DWELLING_MONSTER2, DWELLING_MONSTER3, DWELLING_MONSTER4, DWELLING_MONSTER5, DWELLING_MONSTER6, BUILD_THIEVESGUILD };
        uint32_t buildingToBuy = BUILD_NOTHING;
        for ( const uint32_t candidate : buildingCandidates ) {
            if ( castle->AllowBuyBuilding( candidate ) ) {
                buildingToBuy = candidate;
                break;
            }
        }

        if ( buildingToBuy == BUILD_NOTHING ) {
            return fail( "castle construction candidate" );
        }

        const Funds fundsBeforeBuilding = kingdom.GetFunds();
        const Funds buildingCost = PaymentConditions::BuyBuilding( castle->GetRace(), buildingToBuy );
        if ( !castle->BuyBuilding( buildingToBuy ) || !castle->isBuild( buildingToBuy ) || !( kingdom.GetFunds() == fundsBeforeBuilding - buildingCost ) ) {
            return fail( "castle construction" );
        }

        writeToConsole( "fheroes2 castle construction OK building=" );
        writeUnsignedToConsole( buildingToBuy );
        writeToConsole( "\n" );

        Heroes * recruit = kingdom.GetRecruits().GetHero1();
        if ( recruit == nullptr ) {
            recruit = kingdom.GetRecruits().GetHero2();
        }
        if ( recruit == nullptr || !castle->AllowBuyHero() ) {
            return fail( "castle hero recruit setup" );
        }

        castle->DialogBuyHero( recruit );
        const size_t heroCountBeforeRecruit = kingdom.GetHeroes().size();
        const Funds fundsBeforeRecruit = kingdom.GetFunds();
        if ( castle->RecruitHero( recruit ) != recruit || kingdom.GetHeroes().size() != heroCountBeforeRecruit + 1 || world.GetHero( *castle ) != recruit
             || !( kingdom.GetFunds() == fundsBeforeRecruit - PaymentConditions::RecruitHero() ) || castle->AllowBuyHero() ) {
            return fail( "castle hero recruit" );
        }

        writeToConsole( "fheroes2 castle hero recruitment OK\n" );

        Game::OpenHeroesDialog( hero, false, true, false );
        writeToConsole( "fheroes2 original hero dialog OK\n" );

        int32_t monsterIndex = -1;
        for ( int32_t tileIndex = 0; tileIndex < world.getSize(); ++tileIndex ) {
            if ( world.getTile( tileIndex ).getMainObjectType() == MP2::OBJ_MONSTER ) {
                monsterIndex = tileIndex;
                break;
            }
        }

        if ( monsterIndex < 0 ) {
            return fail( "neutral monster lookup" );
        }

        // Exercise the complete adventure-object battle path without waiting
        // for interactive input in the headless integration test. The regular
        // RV32 guest keeps the human player and therefore opens the original
        // interactive battle UI.
        Maps::Tile & monsterTile = world.getTile( monsterIndex );
        Maps::setMonsterOnTile( monsterTile, Monster( Monster::PEASANT ), 1 );
        Maps::setMonsterOnTileJoinCondition( monsterTile, Monster::JOIN_CONDITION_SKIP );

        const uint32_t experienceBeforeBattle = hero.GetExperience();
        const uint32_t armyCountBeforeBattle = hero.GetArmy().getTotalCount();
        const PlayerColor heroColor = hero.GetColor();
        const int heroControl = Players::GetPlayerControl( heroColor );
        const bool battleAutoResolve = settings.BattleAutoResolve();

        Players::SetPlayerControl( heroColor, CONTROL_AI );
        settings.setBattleAutoResolve( true );
        hero.Action( monsterIndex );
        settings.setBattleAutoResolve( battleAutoResolve );
        Players::SetPlayerControl( heroColor, heroControl );

        if ( !hero.GetArmy().isValid() || hero.GetExperience() <= experienceBeforeBattle || hero.GetArmy().getTotalCount() > armyCountBeforeBattle
             || world.getTile( monsterIndex ).getMainObjectType() == MP2::OBJ_MONSTER ) {
            return fail( "neutral monster battle" );
        }

        writeToConsole( "fheroes2 original neutral battle OK tile=" );
        writeUnsignedToConsole( static_cast<uint32_t>( monsterIndex ) );
        writeToConsole( " experience=" );
        writeUnsignedToConsole( experienceBeforeBattle );
        writeToConsole( "->" );
        writeUnsignedToConsole( hero.GetExperience() );
        writeToConsole( " army=" );
        writeUnsignedToConsole( armyCountBeforeBattle );
        writeToConsole( "->" );
        writeUnsignedToConsole( hero.GetArmy().getTotalCount() );
        writeToConsole( "\n" );

        const uint32_t dayBefore = world.CountDay();
        const uint32_t movementBeforeNewDay = hero.GetMovePoints();
        if ( interface.processRV32EndTurn() != fheroes2::GameMode::CANCEL || world.CountDay() != dayBefore + 1U || hero.GetMovePoints() <= movementBeforeNewDay
             || settings.CurrentColor() != static_cast<PlayerColor>( Players::HumanColors() ) ) {
            return fail( "turn rollover" );
        }

        writeToConsole( "fheroes2 turn rollover OK day=" );
        writeUnsignedToConsole( world.CountDay() );
        writeToConsole( " movement_points=" );
        writeUnsignedToConsole( movementBeforeNewDay );
        writeToConsole( "->" );
        writeUnsignedToConsole( hero.GetMovePoints() );
        writeToConsole( "\n" );

        const auto runRenderedBattle = [heroColor]( const int32_t tileIndex, const Monster & attackerMonster, const uint32_t attackerCount,
                                                    const Monster & defenderMonster, const uint32_t defenderCount ) {
            Army attackingArmy;
            attackingArmy.SetColor( heroColor );
            if ( !attackingArmy.JoinTroop( attackerMonster, attackerCount, true ) ) {
                return false;
            }

            Army defendingArmy;
            defendingArmy.SetColor( PlayerColor::NONE );
            if ( !defendingArmy.JoinTroop( defenderMonster, defenderCount, true ) ) {
                return false;
            }

            Rand::PCG32 randomGenerator( 0x52563332U + static_cast<uint32_t>( tileIndex ) );
            Battle::Result result;
            {
                Battle::Arena arena( attackingArmy, defendingArmy, tileIndex, true, randomGenerator );
                while ( arena.BattleValid() ) {
                    arena.Turns();
                }

                result = arena.GetResult();
                arena.getAttackingForce().syncOriginalArmy();
                arena.getDefendingForce().syncOriginalArmy();
            }

            return result.isAttackerWin() && attackingArmy.isValid() && !defendingArmy.isValid();
        };

        Players::SetPlayerControl( heroColor, CONTROL_AI );

        if ( !runRenderedBattle( monsterIndex, Monster( Monster::ARCHER ), 10, Monster( Monster::PEASANT ), 1 ) ) {
            Players::SetPlayerControl( heroColor, heroControl );
            return fail( "rendered field battle" );
        }
        writeToConsole( "fheroes2 rendered field battle OK\n" );

        Castle * siegeCastle = nullptr;
        for ( int32_t tileIndex = 0; tileIndex < world.getSize(); ++tileIndex ) {
            Castle * const castle = world.getCastleEntrance( Maps::GetPoint( tileIndex ) );
            if ( castle != nullptr && castle->isCastle() && castle->GetColor() != heroColor && castle->GetColor() != PlayerColor::NONE ) {
                siegeCastle = castle;
                break;
            }
        }

        if ( siegeCastle == nullptr ) {
            Players::SetPlayerControl( heroColor, heroControl );
            return fail( "siege castle lookup" );
        }

        const PlayerColor defenderColor = siegeCastle->GetColor();
        const int defenderControl = Players::GetPlayerControl( defenderColor );
        Players::SetPlayerControl( defenderColor, CONTROL_AI );

        const Troops originalHeroArmy( hero.GetArmy().getTroops() );
        hero.GetArmy().Clean();
        const bool siegeArmyReady = hero.GetArmy().JoinTroop( Monster( Monster::TITAN ), 10, true );

        Army siegeDefenders;
        siegeDefenders.SetColor( defenderColor );
        const bool siegeDefendersReady = siegeDefenders.JoinTroop( Monster( Monster::PEASANT ), 1, true );

        Battle::Result siegeResult;
        fheroes2::Image siegeFrame;
        if ( siegeArmyReady && siegeDefendersReady ) {
            Rand::PCG32 randomGenerator( 0x53494547U + static_cast<uint32_t>( siegeCastle->GetIndex() ) );
            Battle::Arena arena( hero.GetArmy(), siegeDefenders, siegeCastle->GetIndex(), true, randomGenerator );
            while ( arena.BattleValid() ) {
                arena.Turns();
            }

            siegeResult = arena.GetResult();
            arena.getAttackingForce().syncOriginalArmy();
            arena.getDefendingForce().syncOriginalArmy();
            siegeFrame = fheroes2::Display::instance();
        }

        const bool siegeSucceeded = siegeArmyReady && siegeDefendersReady && siegeResult.isAttackerWin() && hero.GetArmy().isValid() && !siegeDefenders.isValid();
        hero.GetArmy().Assign( originalHeroArmy );
        Players::SetPlayerControl( defenderColor, defenderControl );
        Players::SetPlayerControl( heroColor, heroControl );

        if ( !siegeSucceeded ) {
            return fail( "rendered siege battle" );
        }

        fheroes2::Copy( siegeFrame, fheroes2::Display::instance() );
        fheroes2::Display::instance().render();

        writeToConsole( "fheroes2 rendered siege battle OK tile=" );
        writeUnsignedToConsole( static_cast<uint32_t>( siegeCastle->GetIndex() ) );
        writeToConsole( "\n" );

        const uint32_t savedDay = world.GetDay();
        constexpr const char * savePath = "/files/save/RV32SAVE.sav";
        if ( !System::IsFile( savePath ) && !Game::Save( savePath ) ) {
            return fail( "game save" );
        }
        // Loading from the main menu starts before a game type is selected.
        settings.SetGameType( 0 );
        if ( Game::Load( savePath ) != fheroes2::GameMode::START_GAME || world.GetDay() != savedDay ) {
            return fail( "game save reload" );
        }

        // Reproduce loading from the main menu: no pixel from the previous
        // screen may survive the first adventure-map frame.
        fheroes2::Display & display = fheroes2::Display::instance();
        constexpr uint8_t untouchedPixel = 0xFE;
        display.fill( untouchedPixel );
        for ( int32_t tileId = 0; tileId < world.getSize(); ++tileId ) {
            world.getTile( tileId ).setFogDirection( DIRECTION_ALL );
        }
        if ( Game::StartGame() != fheroes2::GameMode::CANCEL ) {
            return fail( "loaded game start" );
        }
        if ( std::all_of( display.image(), display.image() + display.width(), []( const uint8_t pixel ) { return pixel == untouchedPixel; } ) ) {
            return fail( "loaded game full redraw" );
        }

        const Heroes * const loadedHero = Interface::GetFocusHeroes();
        if ( loadedHero == nullptr || world.getTile( loadedHero->GetIndex() ).getFogDirection() == DIRECTION_ALL ) {
            return fail( "loaded game fog directions" );
        }

        writeToConsole( "fheroes2 RV32 save and reload OK\n" );

        const VecCastles & reloadedCastles = loadedHero->GetKingdom().GetCastles();
        const auto castleWithDwelling = std::find_if( reloadedCastles.begin(), reloadedCastles.end(),
                                                      []( const Castle * candidate ) { return candidate != nullptr && candidate->isBuild( DWELLING_MONSTER1 ); } );
        if ( castleWithDwelling == reloadedCastles.end() ) {
            return fail( "weekly creature growth setup" );
        }

        Castle & growthCastle = **castleWithDwelling;
        const uint32_t creaturesBeforeWeek = growthCastle.getMonstersInDwelling( DWELLING_MONSTER1 );
        while ( world.CountDay() < 8 ) {
            world.NewDay();
        }
        const uint32_t creaturesAfterWeek = growthCastle.getMonstersInDwelling( DWELLING_MONSTER1 );
        const bool isPlague = world.GetWeekType().GetType() == WeekName::PLAGUE;
        if ( world.GetWeek() != 2 || world.GetDay() != 1 || ( isPlague ? creaturesAfterWeek > creaturesBeforeWeek : creaturesAfterWeek <= creaturesBeforeWeek ) ) {
            return fail( "weekly creature growth" );
        }

        while ( world.CountDay() < 29 ) {
            world.NewDay();
        }
        if ( world.GetMonth() != 2 || world.GetWeek() != 1 || world.GetDay() != 1 ) {
            return fail( "monthly calendar rollover" );
        }
        writeToConsole( "fheroes2 weekly growth and monthly rollover OK\n" );

        if ( AGG::isPoLResourceFilePresent() ) {
            const auto expansionMap
                = std::find_if( maps.begin(), maps.end(), []( const Maps::FileInfo & info ) { return info.version == GameVersion::PRICE_OF_LOYALTY; } );
            if ( expansionMap == maps.end() ) {
                return fail( "Price of Loyalty scenario lookup" );
            }
            settings.setCurrentMapInfo( *expansionMap );
            settings.SetGameType( Game::TYPE_STANDARD );
            settings.GetPlayers().SetStartGame();
            if ( !world.LoadMapMP2( expansionMap->filename, false ) || Game::StartGame() != fheroes2::GameMode::CANCEL ) {
                return fail( "Price of Loyalty scenario load" );
            }
            writeToConsole( "fheroes2 Price of Loyalty scenario loaded and rendered\n" );
        }

        if ( Game::isSuccessionWarsCampaignPresent() ) {
            const auto & campaign = Campaign::CampaignData::getCampaignData( Campaign::ROLAND_CAMPAIGN );
            Maps::FileInfo openingMap = campaign.getAllScenarios().front().loadMap();
            if ( openingMap.filename.empty() ) {
                return fail( "campaign opening scenario lookup" );
            }
            settings.SetGameType( Game::TYPE_CAMPAIGN );
            settings.setCurrentMapInfo( openingMap );
            settings.GetPlayers().SetStartGame();
            auto & campaignSave = Campaign::CampaignSaveData::Get();
            campaignSave.reset();
            campaignSave.setCurrentScenarioInfo( { Campaign::ROLAND_CAMPAIGN, 0 } );
            if ( !world.LoadMapMP2( openingMap.filename, true ) ) {
                return fail( "campaign opening scenario load" );
            }
            world.NewDay();

            // Exercise the same completion path the game calls after victory.
            if ( Game::CompleteCampaignScenario( false ) != fheroes2::GameMode::SELECT_CAMPAIGN_SCENARIO ) {
                return fail( "campaign advances after victory" );
            }
            const auto nextScenario = campaignSave.getCurrentScenarioInfoId();
            if ( nextScenario.scenarioId != 1 || Game::Load( "/files/save/COMPLETE.svc" ) != fheroes2::GameMode::COMPLETE_CAMPAIGN_SCENARIO_FROM_LOAD_FILE
                 || Game::CompleteCampaignScenario( true ) != fheroes2::GameMode::SELECT_CAMPAIGN_SCENARIO
                 || campaignSave.getCurrentScenarioInfoId() != nextScenario ) {
                return fail( "campaign progress save and reload" );
            }
            writeToConsole( "fheroes2 campaign advanced and restored progress\n" );
        }

        return 0;
    }
#endif
}

int main()
{
    writeToConsole( "fheroes2 RV32 bootstrap\n" );

    if ( rv32_filesystem_mount() != 0 ) {
        return fail( "FAT32 mount" );
    }

    Settings & settings = Settings::Get();
    settings.SetProgramPath( "/fheroes2" );
    const bool configurationLoaded = System::IsFile( "/fheroes2.cfg" ) && settings.Read( "/fheroes2.cfg" );
    if ( configurationLoaded ) {
        writeToConsole( "fheroes2 RV32 configuration loaded\n" );
    }

    const ListFiles archives = Settings::FindFiles( "data", ".agg", false );
    if ( archives.empty() ) {
        return fail( "HEROES2.AGG lookup" );
    }

    AGG::AGGInitializer resources;
    const std::vector<uint8_t> palette = AGG::getDataFromAggFile( "KB.PAL", false );
    if ( palette.size() != 256U * 3U ) {
        return fail( "original palette load" );
    }

    fheroes2::Display & display = fheroes2::Display::instance();
    display.setResolution( { fheroes2::Display::DEFAULT_WIDTH, fheroes2::Display::DEFAULT_HEIGHT } );
    if ( display.empty() ) {
        return fail( "display initialization" );
    }

    fheroes2::setGamePalette( palette );
    display.changePalette( nullptr, true );
    Assets::updateLanguageDependentResources( fheroes2::SupportedLanguage::English, true );
    LocalEvent::initEventEngine();
    LocalEvent::Get().setGlobalMouseMotionEventHook( Cursor::updateCursorPosition );
    Game::HotKeysLoad( {} );

    // The desktop default (5) renders up to 32 intermediate adventure-map
    // frames for every tile, which is far too expensive for the first
    // interpreted RV32 target.  Start at speed 10, which keeps the original
    // movement and action logic but skips the cosmetic per-pixel walk
    // animation.  The player can lower it from System Options for comparison.
    if ( !configurationLoaded ) {
        settings.SetHeroesMoveSpeed( 10 );
        settings.SetAIMoveSpeed( 10 );
        settings.SetBattleSpeed( 10 );
        settings.setBattleAutoResolve( false );
    }
    if ( settings.isFirstGameRun() ) {
        settings.resetFirstGameRun();
        settings.Save( Settings::configFileName );
    }
    Game::initAnimateDelays();
    Game::SetUpdateSoundsOnFocusUpdate( true );

#if defined( FHEROES2_RV32_WORLD_LOAD_TEST )
    return runWorldLoadTest();
#endif

    writeToConsole( "fheroes2 RV32 original main menu ready\n" );

    fheroes2::GameMode result = fheroes2::GameMode::MAIN_MENU;
    while ( true ) {
        if ( result == fheroes2::GameMode::MAIN_MENU ) {
            result = Game::MainMenu( false );
        }
        else if ( result == fheroes2::GameMode::NEW_GAME ) {
            result = Game::NewGame( false );
        }
        else if ( result >= fheroes2::GameMode::SELECT_SCENARIO_ONE_HUMAN_PLAYER && result <= fheroes2::GameMode::SELECT_SCENARIO_SIX_HUMAN_PLAYERS ) {
            const auto playerCount = static_cast<uint8_t>( 1 + static_cast<int>( result ) - static_cast<int>( fheroes2::GameMode::SELECT_SCENARIO_ONE_HUMAN_PLAYER ) );
            result = Game::SelectScenario( playerCount );
        }
        else if ( result == fheroes2::GameMode::NEW_STANDARD ) {
            result = Game::NewStandard();
        }
        else if ( result == fheroes2::GameMode::NEW_SUCCESSION_WARS_CAMPAIGN ) {
            result = Game::NewSuccessionWarsCampaign();
        }
        else if ( result == fheroes2::GameMode::NEW_PRICE_OF_LOYALTY_CAMPAIGN ) {
            result = Game::NewPriceOfLoyaltyCampaign();
        }
        else if ( result == fheroes2::GameMode::SELECT_CAMPAIGN_SCENARIO ) {
            result = Game::SelectCampaignScenario( fheroes2::GameMode::MAIN_MENU, false );
        }
        else if ( result == fheroes2::GameMode::COMPLETE_CAMPAIGN_SCENARIO || result == fheroes2::GameMode::COMPLETE_CAMPAIGN_SCENARIO_FROM_LOAD_FILE ) {
            result = Game::CompleteCampaignScenario( result == fheroes2::GameMode::COMPLETE_CAMPAIGN_SCENARIO_FROM_LOAD_FILE );
        }
        else if ( result == fheroes2::GameMode::CREDITS ) {
            Game::ShowCredits( true );
            writeToConsole( "fheroes2 RV32 Credits closed\n" );
            result = fheroes2::GameMode::MAIN_MENU;
        }
        else if ( result == fheroes2::GameMode::HIGHSCORES_STANDARD || result == fheroes2::GameMode::HIGHSCORES_CAMPAIGN ) {
            result = Game::DisplayHighScores( result == fheroes2::GameMode::HIGHSCORES_CAMPAIGN );
            if ( result == fheroes2::GameMode::MAIN_MENU ) {
                writeToConsole( "fheroes2 RV32 High Scores closed\n" );
            }
        }
        else if ( result == fheroes2::GameMode::NEW_BATTLE_ONLY ) {
            result = Game::NewBattleOnly();
        }
        else if ( result == fheroes2::GameMode::START_BATTLE_ONLY_MODE ) {
            result = Game::StartBattleOnly();
        }
        else if ( result == fheroes2::GameMode::START_GAME ) {
            writeToConsole( "Selected MP2 world loaded\n" );
            if ( settings.isCampaignGameType() ) {
                std::printf( "RV32 campaign map %s\n", System::GetFileName( settings.getCurrentMapInfo().filename ).c_str() );
            }
            result = Game::StartGame();
        }
        else if ( result == fheroes2::GameMode::LOAD_GAME ) {
            result = Game::LoadGame();
        }
        else {
            break;
        }
    }

    writeToConsole( "Menu flow closed\n" );

    return 0;
}
