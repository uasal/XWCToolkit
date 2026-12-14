/** \file logType_Accessor_test.hpp
 * \brief Tests for the log type accessors class
 * \ingroup logger_files
 */

#include "../../../tests/testXWC.hpp"

#include "../generated/logTypes.hpp"

namespace libXWCTest
{

/** \defgroup logger_unit_test libXWC::logger Unit Tests
 * \ingroup unit_test
 */

/// Namespace for XWC::logger tests
/** \ingroup logger_unit_test
 *
 */
namespace loggerTest
{

/** \defgroup logTypes_unit_test log types Unit Tests
 * \ingroup logger_unit_test
 */

/// Namespace for XWC::logger::logType_Accessor tests
/** \ingroup logTypes_unit_test
 *
 */
namespace logTypeAccessorTest
{

/// Call to accessor with invalid member
/**
 * \ingroup logTypes_unit_test
 */
TEST_CASE( "Call to accessor with invalid member", "[libMagAOX::logger::logTypes_Accessor]" )
{

    SECTION( "config_log" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::config_log::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }

    SECTION( "git_state" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::git_state::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }

    SECTION( "indidriver_start" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::indidriver_start::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }

    SECTION( "indidriver_stop" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::indidriver_stop::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }






    SECTION( "outlet_channel_state" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::outlet_channel_state::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }

    SECTION( "outlet_state" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::outlet_state::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }





    SECTION( "software_log" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::software_log::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }

    SECTION( "state_change" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::state_change::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }

    SECTION( "string_log" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::string_log::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }











    SECTION( "telem_fgtimings" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::telem_fgtimings::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }



    SECTION( "telem_observer" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::telem_observer::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }




    SECTION( "telem_pokeloop" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::telem_pokeloop::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }








    SECTION( "telem_stage" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::telem_stage::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }

    SECTION( "telem_stdcam" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::telem_stdcam::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }










    SECTION( "text_log" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::text_log::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }


    SECTION( "user_log" )
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::user_log::getAccessor( "" );

        REQUIRE( lmd.keyword == "" );
        REQUIRE( lmd.comment == "" );
        REQUIRE( lmd.format == "" );
        REQUIRE( lmd.valType == -1 );
        REQUIRE( lmd.metaType == -1 );
        REQUIRE( lmd.accessor == nullptr );
        REQUIRE( lmd.hierarch == true );
    }
    /*
    SECTION("")
    {
        MagAOX::logger::logMetaDetail lmd = MagAOX::logger::::getAccessor("");

        REQUIRE(lmd.keyword == "");
        REQUIRE(lmd.comment == "");
        REQUIRE(lmd.format == "");
        REQUIRE(lmd.valType == -1);
        REQUIRE(lmd.metaType == -1);
        REQUIRE(lmd.accessor == nullptr);
        REQUIRE(lmd.hierarch == true);
    }
    */
}

} // namespace logTypeAccessorTest
} // namespace loggerTest
} // namespace libXWCTest
