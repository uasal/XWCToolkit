/** \file flatlogcodes.cpp
  * \brief Program to parse a log type to code file.
  * \author Jared R. Males (jaredmales@gmail.com)
  *
  * \ingroup flatlogcodes
  *
  * History:
  * - 2018-08-18 created by JRM
  */

#include <iostream>
#include <fstream>
#include <sstream>
#include <map>
#include <set>
#include <cstring>
#include <algorithm>
#include <limits>

#include <sys/stat.h>

#include "../include/flatlogs/logDefs.hpp"
using namespace flatlogs;

struct typeSchemaPair {
   public:
      std::string type;
      std::string schema;
};

///Read in an event code file line by line, parsing for log type and code.
/** Looks for entries of the form:
  * \verbatim log_type 12349876 \endverbatim
  * Each log type must be on its own line.  The log type name and its code
  * are deliminated by whitespace.  On any line, all input after a \# char are ignored (allowing comments).
  *
  * In addition to parsing errors, duplicate log codes result in an error.  Errors are reported with
  * the line number of the input file.
  *
  * \returns 0 on success
  * \returns -1 on error
  *
  */
int readCodeFile( std::map<eventCodeT, typeSchemaPair> & codeMap, ///< [out] The map of codes to log types
                  std::set<std::string> & schemaSet, ///< [out] The set of schemas to process
                  const std::string & fileName ///< [in] the file to parse
                )
{
   typedef std::map<eventCodeT, typeSchemaPair> codeMapT;
   typedef std::set<std::string> schemaSetT;

   std::fstream fin;

   errno = 0;
   fin.open(fileName);

   if(!fin.good())
   {
      std::cerr << "error opening " << fileName << " (" << __FILE__ << " " << __LINE__ << ")";
      if(errno)
      {
         std::cerr << ": " << strerror(errno) << "\n";
      }
      else
      {
         std::cerr << "\n";
      }

      return -1;
   }

   int lineNo = 0;
   while(1)
   {
      if(!fin.good()) break;

      std::string line;

      ++lineNo;
      try
      {
         getline(fin, line);
      }
      catch(std::exception & e)
      {
         std::cerr << fileName << " line " << lineNo << ": Exception: " << e.what() << "\n(" << __FILE__ << " " << __LINE__ << ")\n";
         return -1;
      }
      catch(...)
      {
         std::cerr << fileName << " line " << lineNo << ": unknown exception. (" << __FILE__ << " " << __LINE__ << ")\n";
         return -1;
      }

      // Trim leading whitespace:
      line.erase(line.begin(), std::find_if(line.begin(), line.end(), [](unsigned char ch) {
         return !std::isspace(ch);
      }));

      // Trim trailing whitespace:
      line.erase(std::find_if(line.rbegin(), line.rend(), [](unsigned char ch) {
         return !std::isspace(ch);
      }).base(), line.end());

      size_t com = line.find('#', 0);

      if(com != std::string::npos) line.erase(com);

      if(line.size() == 0) continue;

      std::stringstream sstr(line, std::ios_base::in);

      std::string logType, logCodeStr, schema;
      eventCodeT logCode;

      sstr >> logType;
      sstr >> logCodeStr;
      sstr >> schema;

      if(logCodeStr.size() == 0)
      {
         std::cerr << fileName << " line " << lineNo << ": no log code found. (" << __FILE__ << " " << __LINE__ << ")\n";
         return -1;
      }

      if(!isdigit(logCodeStr[0]))
      {
         std::cerr << fileName << " line " << lineNo << ": log code must be numeric. (" << __FILE__ << " " << __LINE__ << ")\n";
         return -1;
      }

      if(schema.size() == 0)
      {
         std::cerr << fileName << " line " << lineNo << ": no schema found. (" << __FILE__ << " " << __LINE__ << ")\n";
         return -1;
      }

      std::stringstream sstr2(logCodeStr, std::ios_base::in);
      sstr2 >> logCode;

      std::pair<codeMapT::iterator, bool> res;
      typeSchemaPair logTypeSchemaPair = {logType, schema};
      try
      {
         res = codeMap.insert( codeMapT::value_type(logCode, logTypeSchemaPair) );
      }
      catch(std::exception & e)
      {
         std::cerr << fileName << " line " << lineNo << ": Exception on map insertion: " << e.what() << "\n(" << __FILE__ << " " << __LINE__ << ")\n";
         return -1;
      }
      catch(...)
      {
         std::cerr << fileName << " line " << lineNo << ": unknown exception on map insertion. (" << __FILE__ << " " << __LINE__ << ")\n";
         return -1;
      }

      if(res.second == false)
      {
         std::cerr << fileName << " line " << lineNo << ": Duplicate log code. (" << __FILE__ << " " << __LINE__ << ")\n";
         std::cerr << "Original:    " << res.first->first << " {" << res.first->second.type << ", " << res.first->second.schema << "}\n";
         std::cerr << "New attempt: " << logType << " " << logCode << "\n\n";
         return -1;
      }

      std::pair<schemaSetT::iterator, bool> res2;
      try
      {
         res2 = schemaSet.insert(schema);
      }
      catch(std::exception & e)
      {
         std::cerr << fileName << " line " << lineNo << ": Exception on set insertion: " << e.what() <<  "\n(" << __FILE__ << " " << __LINE__ << ")\n";
         return -1;
      }
      catch(...)
      {
         std::cerr << fileName << " line " << lineNo << ": unknown exception on set insertion. (" << __FILE__ << " " << __LINE__ << ")\n";
         return -1;
      }

   }

   return 0;
}

std::string stoup( const std::string & in)
{
    std::string up;
    up.resize(in.size());
    for(size_t i=0;i<in.size();++i)
    {
        up[i] = toupper(in[i]);
    }

    return up;
}


/// Write the logCodes.hpp header
int emitLogCodes( const std::string & fileName,
                  std::map<uint16_t, typeSchemaPair> & logCodes,
                  const std::string & guardPrefix = ""  ///< [in] Optional prefix for header guards and function names
                )
{
   typedef std::map<uint16_t, typeSchemaPair> mapT;

   std::ofstream fout;
   fout.open(fileName);

   // Build header guard with optional prefix
   std::string guardName = guardPrefix.empty() ? "logger_logCodes_hpp" : guardPrefix + "_logger_logCodes_hpp";

   fout << "#ifndef " << guardName << "\n";
   fout << "#define " << guardName << "\n";
   fout << "#include <flatlogs/flatlogs.hpp>\n";
   // XWCToolkit: in the core's generated functions, codes that are not core types are handed to plugins
   if(guardPrefix.empty()) fout << "#include \"../logPluginHooks.hpp\"\n";
   fout << "namespace MagAOX\n";
   fout << "{\n";
   fout << "namespace logger\n";
   fout << "{\n";
   fout << "namespace eventCodes\n";
   fout << "{\n";
      mapT::iterator it = logCodes.begin();
      for(; it!=logCodes.end(); ++it)
      {
         fout << "   constexpr static flatlogs::eventCodeT " << stoup(it->second.type) << " = " << it->first <<";\n";
      }
      // UNKNOWN is a sentinel for "lookup failed" - only define in core library (no guard prefix), otherwise would get redefine error
      if(guardPrefix.empty())
      {
         fout << "   constexpr static flatlogs::eventCodeT UNKNOWN = " << std::numeric_limits<flatlogs::eventCodeT>::max() << ";\n";
      }
   fout << "}\n";
   fout << '\n';

   // Function name with optional prefix for disambiguation
   std::string funcPrefix = guardPrefix.empty() ? "" : guardPrefix + "_";

   fout << "inline\n";
   // XWCToolkit: the core's lookup is eventCodeCore (core types only); eventCode also asks the plugins
   fout << "flatlogs::eventCodeT " << funcPrefix << (guardPrefix.empty() ? "eventCodeCore" : "eventCode") << "( const std::string & cn /**< [in] the code name to convert */)\n";
   fout << "{\n";
   it = logCodes.begin();
   fout << "    if(cn == \"" << it->second.type << "\" )\n";
   fout << "    {\n";
   fout << "        return eventCodes::" << stoup(it->second.type) << ";\n";
   fout << "    }\n";
   ++it;
   while(it != logCodes.end())
   {
   fout << "    else if(cn == \"" << it->second.type << "\" )\n";
   fout << "    {\n";
   fout << "        return eventCodes::" << stoup(it->second.type) << ";\n";
   fout << "    }\n";
   ++it;
   }
   fout << "    else\n";
   fout << "    {\n";
   // For external packages (i.e. when guard prefix provided), use numeric value since UNKNOWN is defined in XWCTk core
   if(!guardPrefix.empty())
   {
      fout << "        return " << std::numeric_limits<flatlogs::eventCodeT>::max() << "; // UNKNOWN\n";
   }
   else
   {
      fout << "        return eventCodes::UNKNOWN;\n";
   }
   fout << "    }\n";
   fout << "} // flatlogs::eventCodeT " << funcPrefix << "eventCode(const std::string &)\n";
   if(guardPrefix.empty())
   {
      fout << '\n';
      fout << "inline\n";
      fout << "flatlogs::eventCodeT eventCode( const std::string & cn /**< [in] the code name to convert */)\n";
      fout << "{\n";
      fout << "    flatlogs::eventCodeT ec = eventCodeCore(cn);\n";
      fout << "    if(ec != eventCodes::UNKNOWN) return ec;\n";
      fout << "    return logPluginEventCode(cn);\n";
      fout << "}\n";
   }

   fout << '\n';
   fout << "inline\n";
   fout << "std::string " << funcPrefix << "eventCodeName( flatlogs::eventCodeT ec/**< [in] the code to convert to its name */)\n";
   fout << "{\n";
   it = logCodes.begin();
   fout << "    if(ec == eventCodes::" << stoup(it->second.type) << " )\n";
   fout << "    {\n";
   fout << "        return \"" << it->second.type << "\";\n";
   fout << "    }\n";
   ++it;
   while(it != logCodes.end())
   {
   fout << "    else if(ec == eventCodes::" << stoup(it->second.type) << " )\n";
   fout << "    {\n";
   fout << "        return \"" << it->second.type << "\";\n";
   fout << "    }\n";
   ++it;
   }
   fout << "    else\n";
   fout << "    {\n";
   if(guardPrefix.empty())
   {
      fout << "        std::string pluginName = logPluginEventCodeName(ec);\n";
      fout << "        if(!pluginName.empty()) return pluginName;\n";
   }
   fout << "        return \"unknown event code\";\n";
   fout << "    }\n";
   fout << "} // std::string " << funcPrefix << "eventCodeName(flatlogs::eventCodeT)\n";
   fout << '\n';

   fout << "}\n";
   fout << "}\n";
   fout << "#endif\n";

   fout.close();
   return 0;
}

/// Write the logMemberAccessor.hpp header
int emitLogMemberAccessor( const std::string & fileName,
                  std::map<uint16_t, typeSchemaPair> & logCodes,
                  const std::string & guardPrefix = ""  ///< [in] Optional prefix for header guards
                )
{
   typedef std::map<uint16_t, typeSchemaPair> mapT;

   std::ofstream fout;
   fout.open(fileName);

   std::string guardName = guardPrefix.empty() ? "logger_logMemberAccessor_hpp" : guardPrefix + "_logger_logMemberAccessor_hpp";
   std::string funcPrefix = guardPrefix.empty() ? "" : guardPrefix + "_";

   fout << "#ifndef " << guardName << "\n";
   fout << "#define " << guardName << "\n";
   fout << "#include <flatlogs/flatlogs.hpp>\n";
   fout << "#include \"logTypes.hpp\"\n";
   // XWCToolkit: in the core's generated functions, codes that are not core types are handed to plugins
   if(guardPrefix.empty()) fout << "#include \"../logPluginHooks.hpp\"\n";
   fout << "namespace MagAOX\n";
   fout << "{\n";
   fout << "namespace logger\n";
   fout << "{\n\n";
   fout << "inline\n";
   fout << "logMetaDetail " << funcPrefix << "logMemberAccessor( flatlogs::eventCodeT ec,\n";
   fout << "                                 const std::string & memberName\n";
   fout << "                               )\n";
   fout << "{\n";
   fout << "    switch(ec)\n";
   fout << "    {\n";
   for(auto it = logCodes.begin(); it!=logCodes.end(); ++it)
   {
   fout << "        case eventCodes::" << stoup(it->second.type) << ":\n";
   fout << "            return " << it->second.type << "::getAccessor( memberName );\n";
   }
   fout << "        default:\n";
   if(guardPrefix.empty())
   {
      fout << "            return logPluginMemberAccessor( ec, memberName );\n";
   }
   else
   {
   fout << "            std::cerr << \"Missing logMemberAccessor case entry for \" << ec << \": \" << memberName << '\\n';\n";
   fout << "            return logMetaDetail();\n";
   }
   fout << "    }\n";
   fout << "}\n";
   fout << "}\n";
   fout << "}\n";
   fout << "#endif\n";

   fout.close();
   return 0;
}

///Write the logStdFormat.hpp header.
int emitStdFormatHeader( const std::string & fileName,
                         std::map<uint16_t, typeSchemaPair> & logCodes,
                         const std::string & guardPrefix = ""  ///< [in] Optional prefix for header guards
                       )
{
   typedef std::map<uint16_t, typeSchemaPair> mapT;

   mapT::iterator it = logCodes.begin();

   std::ofstream fout;
   fout.open(fileName);

   std::string guardName = guardPrefix.empty() ? "logger_logStdFormat_hpp" : guardPrefix + "_logger_logStdFormat_hpp";
   std::string funcPrefix = guardPrefix.empty() ? "" : guardPrefix + "_";

   fout << "#ifndef " << guardName << "\n";
   fout << "#define " << guardName << "\n";

   fout << "#include <flatlogs/flatlogs.hpp>\n";

   fout << "#include \"logTypes.hpp\"\n";
   // XWCToolkit: in the core's generated functions, codes that are not core types are handed to plugins
   if(guardPrefix.empty()) fout << "#include \"../logPluginHooks.hpp\"\n";

   ///\todo Need to allow specification of the namespaces
   fout << "namespace MagAOX\n";
   fout << "{\n";
   fout << "namespace logger\n";
   fout << "{\n";

   fout << "template<class iosT>\n";
   fout << "iosT & " << funcPrefix << "logStdFormat( iosT & ios,\n";
   fout << "                     flatlogs::bufferPtrT & buffer )\n";
   fout << "{\n";
   fout << "   flatlogs::eventCodeT ec;\n";
   fout << "   ec = flatlogs::logHeader::eventCode(buffer);\n";

   fout << "   switch(ec)\n";
   fout << "   {\n";
   for(; it!=logCodes.end(); ++it)
   {
      fout << "      case " << it->first << ":\n";
      fout << "         return flatlogs::stdFormat<" << it->second.type << ">(ios, buffer);\n";
   }
      fout << "      default:\n";
      if(guardPrefix.empty())
      {
         fout << "         return logPluginStdFormat( ios, buffer );\n";
      }
      else
      {
      fout << "         ios << \"Unknown log type: \" << ec << \"\\n\";\n";
      fout << "         return ios;\n";
      }
   fout << "   }\n";
   fout << "}\n";


   it = logCodes.begin();

   fout << "template<class iosT>\n";
   fout << "iosT & " << funcPrefix << "logShortStdFormat( iosT & ios,\n";
   fout << "                          const std::string & appName,\n";
   fout << "                          flatlogs::bufferPtrT & buffer )\n";
   fout << "{\n";
   fout << "   flatlogs::eventCodeT ec;\n";
   fout << "   ec = flatlogs::logHeader::eventCode(buffer);\n";

   fout << "   switch(ec)\n";
   fout << "   {\n";
   for(; it!=logCodes.end(); ++it)
   {
      fout << "      case " << it->first << ":\n";
      fout << "         return flatlogs::stdShortFormat<" << it->second.type << ">(ios, appName, buffer);\n";
   }
      fout << "      default:\n";
      if(guardPrefix.empty())
      {
         fout << "         return logPluginShortStdFormat( ios, appName, buffer );\n";
      }
      else
      {
      fout << "         ios << \"Unknown log type: \" << ec << \"\\n\";\n";
      fout << "         return ios;\n";
      }
   fout << "   }\n";
   fout << "}\n";



   it = logCodes.begin();

   fout << "template<class iosT>\n";
   fout << "iosT & " << funcPrefix << "logMinStdFormat( iosT & ios,\n";
   fout << "                        flatlogs::bufferPtrT & buffer )\n";
   fout << "{\n";
   fout << "   flatlogs::eventCodeT ec;\n";
   fout << "   ec = flatlogs::logHeader::eventCode(buffer);\n";

   fout << "   switch(ec)\n";
   fout << "   {\n";
   for(; it!=logCodes.end(); ++it)
   {
      fout << "      case " << it->first << ":\n";
      fout << "         return flatlogs::minFormat<" << it->second.type << ">(ios, buffer);\n";
   }
      fout << "      default:\n";
      if(guardPrefix.empty())
      {
         fout << "         return logPluginMinStdFormat( ios, buffer );\n";
      }
      else
      {
      fout << "         ios << \"Unknown log type: \" << ec << \"\\n\";\n";
      fout << "         return ios;\n";
      }
   fout << "   }\n";
   fout << "}\n";

   it = logCodes.begin();

   fout << "template<class iosT>\n";
   fout << "iosT & " << funcPrefix << "logJsonFormat( iosT & ios,\n";
   fout << "                        flatlogs::bufferPtrT & buffer )\n";
   fout << "{\n";

   fout << "#include \"binarySchemata.inc\"\n";

   fout << "   flatlogs::eventCodeT ec;\n";
   fout << "   ec = flatlogs::logHeader::eventCode(buffer);\n";

   fout << "   switch(ec)\n";
   fout << "   {\n";
   for(; it!=logCodes.end(); ++it)
   {
      fout << "      case " << it->first << ":\n";
      if (it->second.schema == "empty_log") {
         // special case for empty_log which has no corresponding flatbuffers schema
         fout << "         return flatlogs::jsonFormat<" << it->second.type << ">(ios, buffer, \"" << it->second.type << "\", nullptr, 0);\n";
      } else {
         fout << "         return flatlogs::jsonFormat<" << it->second.type << ">(ios, buffer, \"" << it->second.type << "\", reinterpret_cast<const uint8_t *>(" << it->second.schema << "_bfbs), " << it->second.schema << "_bfbs_len);\n";
      }
   }
      fout << "      default:\n";
      if(guardPrefix.empty())
      {
         fout << "         return logPluginJsonFormat<flatbuffer_log>( ios, buffer );\n";
      }
      else
      {
      fout << "         ios << \"Unknown log type: \" << ec << \"\\n\";\n";
      fout << "         return ios;\n";
      }
   fout << "   }\n";
   fout << "}\n";

   fout << "}\n"; //namespace logger
   fout << "}\n"; //namespace MagAOX

   fout << "#endif\n"; //logger_logStdFormat_hpp

   fout.close();

   return 0;
}

///Write the logVerify.hpp header.
int emitVerifyHeader( const std::string & fileName,
                      std::map<uint16_t, typeSchemaPair> & logCodes,
                      const std::string & guardPrefix = ""  ///< [in] Optional prefix for header guards
                    )
{
   typedef std::map<uint16_t, typeSchemaPair> mapT;

   mapT::iterator it = logCodes.begin();

   std::ofstream fout;
   fout.open(fileName);

   std::string guardName = guardPrefix.empty() ? "logger_logVerify_hpp" : guardPrefix + "_logger_logVerify_hpp";
   std::string funcPrefix = guardPrefix.empty() ? "" : guardPrefix + "_";

   fout << "#ifndef " << guardName << "\n";
   fout << "#define " << guardName << "\n";

   fout << "#include <flatlogs/flatlogs.hpp>\n";

   fout << "#include \"logTypes.hpp\"\n";
   // XWCToolkit: in the core's generated functions, codes that are not core types are handed to plugins
   if(guardPrefix.empty()) fout << "#include \"../logPluginHooks.hpp\"\n";

   ///\todo Need to allow specification of the namespaces
   fout << "namespace MagAOX\n";
   fout << "{\n";
   fout << "namespace logger\n";
   fout << "{\n";
   fout << "inline bool " << funcPrefix << "logVerify( flatlogs::eventCodeT ec,\n";
   fout << "                       flatlogs::bufferPtrT & buffer,\n";
   fout << "                       flatlogs::msgLenT len )\n";
   fout << "{\n";
   fout << "   switch(ec)\n";
   fout << "   {\n";
   for(; it!=logCodes.end(); ++it)
   {
      fout << "      case " << it->first << ":\n";
      fout << "         return " << it->second.type << "::verify(buffer, len);\n";
   }
      fout << "      default:\n";
      if(guardPrefix.empty())
      {
         fout << "         return logPluginVerify( ec, buffer, len );\n";
      }
      else
      {
      fout << "         std::cerr << \"Unknown log type: \" << ec << \"\\n\";\n";
      fout << "         return false;\n";
      }
   fout << "   }\n";
   fout << "}\n";


   fout << "}\n"; //namespace logger
   fout << "}\n"; //namespace MagAOX

   fout << "#endif\n"; //logger_logVerify_hpp

   fout.close();

   return 0;
}

///Write the logCodeValid.hpp header.
int emitCodeValidHeader( const std::string & fileName,
                         std::map<uint16_t, typeSchemaPair> & logCodes,
                         const std::string & guardPrefix = ""  ///< [in] Optional prefix for header guards
                       )
{
   typedef std::map<uint16_t, typeSchemaPair> mapT;

   mapT::iterator it = logCodes.begin();

   std::ofstream fout;
   fout.open(fileName);

   std::string guardName = guardPrefix.empty() ? "logger_logCodeValid_hpp" : guardPrefix + "_logger_logCodeValid_hpp";
   std::string funcPrefix = guardPrefix.empty() ? "" : guardPrefix + "_";

   fout << "#ifndef " << guardName << "\n";
   fout << "#define " << guardName << "\n";

   fout << "#include <flatlogs/flatlogs.hpp>\n";

   fout << "#include \"logTypes.hpp\"\n";
   // XWCToolkit: in the core's generated functions, codes that are not core types are handed to plugins
   if(guardPrefix.empty()) fout << "#include \"../logPluginHooks.hpp\"\n";

   ///\todo Need to allow specification of the namespaces
   fout << "namespace MagAOX\n";
   fout << "{\n";
   fout << "namespace logger\n";
   fout << "{\n";
   // XWCToolkit: the core's switch is logCodeValidCore (core types only); logCodeValid also asks the plugins
   fout << "inline bool " << funcPrefix << (guardPrefix.empty() ? "logCodeValidCore" : "logCodeValid") << "( flatlogs::eventCodeT ec)\n";
   fout << "{\n";
   fout << "   switch(ec)\n";
   fout << "   {\n";
   for(; it!=logCodes.end(); ++it)
   {
      fout << "      case " << it->first << ":\n";
      fout << "         return true;\n";
   }
      fout << "      default:\n";
      fout << "         return false;\n";
   fout << "   }\n";
   fout << "}\n";
   if(guardPrefix.empty())
   {
      fout << "inline bool logCodeValid( flatlogs::eventCodeT ec)\n";
      fout << "{\n";
      fout << "   if(logCodeValidCore(ec)) return true;\n";
      fout << "   return logPluginCodeValid(ec);\n";
      fout << "}\n";
   }


   fout << "}\n"; //namespace logger
   fout << "}\n"; //namespace MagAOX

   fout << "#endif\n"; //logger_logCodeValid_hpp

   fout.close();

   return 0;
}

/// Write the logTypes.hpp header
int emitLogTypes( const std::string & fileName,
                  std::map<uint16_t, typeSchemaPair> & logCodes,
                  const std::string & guardPrefix = ""  ///< [in] Optional prefix for header guards
                )
{
   typedef std::map<uint16_t, typeSchemaPair> mapT;

   mapT::iterator it = logCodes.begin();

   std::ofstream fout;
   fout.open(fileName);

   std::string guardName = guardPrefix.empty() ? "logger_logTypes_hpp" : guardPrefix + "_logger_logTypes_hpp";

   fout << "#ifndef " << guardName << "\n";
   fout << "#define " << guardName << "\n";
   fout << "#include \"logCodes.hpp\"\n";
   for(; it!=logCodes.end(); ++it)
   {
      fout << "#include \"../types/" << it->second.type << ".hpp\"\n";
   }
   fout << "#endif\n";
   fout.close();

   return 0;
}

/// XWCToolkit: write logPluginTypes.hpp, which adds every type of an app package to its plugin (see plugin.hpp).
/** Only written for an app package (when a prefix is given). The package's binarySchemata.inc must be in the
  * same folder, and XWCTk/logger/plugin.hpp must be included before this header.
  */
int emitPluginTypes( const std::string & fileName,
                     std::map<uint16_t, typeSchemaPair> & logCodes,
                     const std::string & guardPrefix
                   )
{
   std::ofstream fout;
   fout.open(fileName);

   std::string guardName = guardPrefix + "_logger_logPluginTypes_hpp";
   std::string schemaNamespace = guardPrefix + "_logPluginSchemata";

   fout << "#ifndef " << guardName << "\n";
   fout << "#define " << guardName << "\n";
   fout << "#include \"logTypes.hpp\"\n";
   fout << "namespace " << schemaNamespace << "\n";
   fout << "{\n";
   fout << "#include \"binarySchemata.inc\"\n";
   fout << "}\n";
   fout << "namespace MagAOX\n";
   fout << "{\n";
   fout << "namespace logger\n";
   fout << "{\n";
   fout << "inline void " << guardPrefix << "_addPluginTypes( LogSchemaPluginList & plugin )\n";
   fout << "{\n";
   for(auto it = logCodes.begin(); it != logCodes.end(); ++it)
   {
      if(it->second.schema == "empty_log")
      {
         fout << "   plugin.add<" << it->second.type << ">(\"" << it->second.type << "\");\n";
      }
      else
      {
         fout << "   plugin.add<" << it->second.type << ">(\"" << it->second.type << "\", reinterpret_cast<const uint8_t *>("
              << schemaNamespace << "::" << it->second.schema << "_bfbs), "
              << schemaNamespace << "::" << it->second.schema << "_bfbs_len);\n";
      }
   }
   fout << "}\n";
   fout << "}\n";
   fout << "}\n";
   fout << "#endif\n";

   fout.close();
   return 0;
}

///Write binarySchemataDeclarations.inc
int emitBinarySchemataDeclarations( const std::string & fileName,
                                    std::set<std::string> & schemas
                                  )
{
   typedef std::map<uint16_t, typeSchemaPair> mapT;
   std::ofstream fout;
   fout.open(fileName);

   std::set<std::string>::iterator it = schemas.begin();
   while(it != schemas.end()) {
      fout << "extern unsigned char " << *it << "_bfbs[];\n";
      fout << "extern unsigned int " << *it << "_bfbs_len;\n";
      ++it;
   }
   return 0;
}

void printUsage(const char* progName)
{
   std::cerr << "Usage: " << progName << " [output_dir] [guard_prefix]\n";
   std::cerr << "  output_dir:   Optional directory for generated files (default: current dir)\n";
   std::cerr << "  guard_prefix: Optional prefix for header guards to avoid conflicts\n";
   std::cerr << "                (e.g., 'escapps' produces escapps_logger_logCodes_hpp)\n";
   std::cerr << "\nExample:\n";
   std::cerr << "  " << progName << " build/logger escapps\n";
}

///\todo needs to make generated directory
int main(int argc, char* argv[])
{
   typedef std::map<uint16_t, typeSchemaPair> mapT;
   typedef std::set<std::string> setT;

   // Default directories (relative to working directory)
   std::string generatedDir = "generated";
   std::string schemaDir = "types/schemas";
   std::string schemaGeneratedDir = "types/generated";
   std::string guardPrefix = "";  // Optional prefix for header guards

   // Optional: output directory prefix from command line
   if(argc > 1)
   {
      std::string outDir = argv[1];
      generatedDir = outDir + "/generated";
      schemaGeneratedDir = outDir + "/types/generated";
   }

   // Optional: guard prefix for header guards (to avoid conflicts between packages)
   if(argc > 2)
   {
      guardPrefix = argv[2];
   }

   mkdir(generatedDir.c_str(), S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);
   mkdir(schemaGeneratedDir.c_str(), S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);

   std::string inputFile = "logCodes.dat";
   std::string stdFormatHeader = generatedDir + "/logStdFormat.hpp";
   std::string verifyHeader = generatedDir + "/logVerify.hpp";
   std::string logCodesHeader = generatedDir + "/logCodes.hpp";
   std::string logMemberAccessorHeader = generatedDir + "/logMemberAccessor.hpp";
   std::string logTypesHeader = generatedDir + "/logTypes.hpp";
   std::string logCodeValidHeader = generatedDir + "/logCodeValid.hpp";
   std::string binarySchemataDeclarations = generatedDir + "/binarySchemataDeclarations.inc";
   mapT logCodes;
   setT schemas;

   if( readCodeFile(logCodes, schemas, inputFile) < 0 )
   {
      std::cerr << "flatlogcodes: error reading code file " << inputFile << ". Aborting. (" << __FILE__ << " " << __LINE__ << ")\n";
      return -1;
   }

   if( logCodes.size() == 0)
   {
      std::cerr << "flatlogcodes: no log codes read from file " << inputFile << ". Aborting. (" << __FILE__ << " " << __LINE__ << ")\n";
      return -1;
   }

   if( schemas.size() == 0)
   {
      std::cerr << "flatlogcodes: no schemas read from file " << inputFile << ". Aborting. (" << __FILE__ << " " << __LINE__ << ")\n";
      return -1;
   }

   emitStdFormatHeader(stdFormatHeader, logCodes, guardPrefix);
   emitVerifyHeader(verifyHeader, logCodes, guardPrefix);
   emitLogCodes(logCodesHeader, logCodes, guardPrefix);
   emitLogMemberAccessor(logMemberAccessorHeader, logCodes, guardPrefix);
   emitLogTypes(logTypesHeader, logCodes, guardPrefix);
   emitCodeValidHeader(logCodeValidHeader, logCodes, guardPrefix);
   if(!guardPrefix.empty()) emitPluginTypes(generatedDir + "/logPluginTypes.hpp", logCodes, guardPrefix);
   emitBinarySchemataDeclarations( binarySchemataDeclarations, schemas );

   std::string flatc = "flatc -o " + schemaGeneratedDir + " --cpp --reflect-types --reflect-names";

   setT::iterator it = schemas.begin();
   while(it != schemas.end())
   {
      if(*it == "empty_log")
      {
         ++it;
         continue;
      }
      flatc += " " + schemaDir + "/";
      flatc += *it;
      flatc += ".fbs";

      ++it;
   }

   std::cerr << "flatc command: " << flatc << "\n";
   int rv = system(flatc.c_str());

   if(rv < 0) std::cerr << "Error running flatc to generate headers.\n";

   flatc = "flatc -o " + schemaGeneratedDir + " --binary --schema";

   it = schemas.begin();
   while(it != schemas.end())
   {
      if(*it == "empty_log")
      {
         ++it;
         continue;
      }
      flatc += " " + schemaDir + "/";
      flatc += *it;
      flatc += ".fbs";

      ++it;
   }

   std::cerr << "flatc command: " << flatc << "\n";
   rv = system(flatc.c_str());

   if(rv < 0) std::cerr << "Error running flatc to generate binary schemata.\n";

   return 0;
}

