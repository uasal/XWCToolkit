/** \file telem.cpp
 * \brief The MagAO-X logger telemetry library
 *
 * \ingroup logger_types_files
 *
 */
#include <flatlogs/flatlogs.hpp>
#include "../generated/logTypes.hpp"

namespace MagAOX
{
namespace logger
{

timespec telem_outlet::lastRecord         = { 0, 0 };
timespec telem_fgtimings::lastRecord      = { 0, 0 };
timespec telem_observer::lastRecord       = { 0, 0 };
timespec telem_pokeloop::lastRecord       = { 0, 0 };
timespec telem_stage::lastRecord          = { 0, 0 };
timespec telem_stdcam::lastRecord         = { 0, 0 };

} // namespace logger
} // namespace MagAOX
