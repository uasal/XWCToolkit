/** \file xwctk_test_telem.hpp
  * \brief Log type of XWCToolkit's test plugin, written like an app package's log type
  * \ingroup logger_types
  */

#ifndef logger_types_xwctk_test_telem_hpp
#define logger_types_xwctk_test_telem_hpp

#include "generated/xwctk_test_telem_generated.h"
#include <XWCTk/logger/types/flatbuffer_log.hpp>

namespace MagAOX
{
namespace logger
{

/// A telemetry-style type with a number and a string, for testing plugins.
struct xwctk_test_telem : public flatbuffer_log
{
    static constexpr flatlogs::eventCodeT eventCode    = eventCodes::XWCTK_TEST_TELEM;
    static constexpr flatlogs::logPrioT   defaultLevel = flatlogs::logPrio::LOG_TELEM;

    /// The message
    struct messageT : public fbMessage
    {
        messageT( const float &value, const std::string &label )
        {
            auto _label = builder.CreateString( label );
            auto fp     = CreateXwctk_test_telem_fb( builder, value, _label );
            builder.Finish( fp );
        }
    };

    static bool verify( flatlogs::bufferPtrT &logBuff, flatlogs::msgLenT len )
    {
        auto verifier = flatbuffers::Verifier( static_cast<uint8_t *>( flatlogs::logHeader::messageBuffer( logBuff ) ),
                                               static_cast<size_t>( len ) );
        return VerifyXwctk_test_telem_fbBuffer( verifier );
    }

    static std::string msgString( void *msgBuffer, flatlogs::msgLenT len )
    {
        static_cast<void>( len );
        auto        fbs = GetXwctk_test_telem_fb( msgBuffer );
        std::string msg = "[xwctk test] value: " + std::to_string( fbs->value() ) + " label: ";
        if( fbs->label() )
        {
            msg += fbs->label()->c_str();
        }
        return msg;
    }

    static float value( void *msgBuffer )
    {
        return GetXwctk_test_telem_fb( msgBuffer )->value();
    }

    static logMetaDetail getAccessor( const std::string &member )
    {
        if( member == "value" )
        {
            return logMetaDetail( { "TEST VALUE",
                                    logMeta::valTypes::Float,
                                    logMeta::metaTypes::State,
                                    reinterpret_cast<void *>( &value ) } );
        }
        return logMetaDetail();
    }
};

} // namespace logger
} // namespace MagAOX

#endif // logger_types_xwctk_test_telem_hpp
