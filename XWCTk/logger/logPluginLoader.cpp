/** \file logPluginLoader.cpp
  * \brief Plugin loader, and the functions the core's generated log functions call for plugin types
  * \ingroup logger
  */

#include "logPluginLoader.hpp"
#include "logPluginHooks.hpp"
#include "generated/logCodes.hpp"
#include "generated/logCodeValid.hpp"

// The installed plugin folder: XWCToolkit's CMake setting XWCTK_PLUGIN_PATH (XWCTk/CMakeLists.txt).
#ifndef XWCTK_PLUGIN_PATH
#error "XWCTK_PLUGIN_PATH (the installed plugin folder) must be defined, as XWCToolkit's CMake build does"
#endif

#include <dlfcn.h>
#include <sys/auxv.h>
#include <dirent.h>
#include <sys/stat.h>

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <unistd.h>

namespace MagAOX
{
namespace logger
{

namespace
{
/// True in a setuid or setgid program (as XWCToolkit apps are installed).
bool secureMode()
{
    return getauxval( AT_SECURE ) != 0;
}

/// Whether a plugin file or folder may be used, and the path to use it by (`usePath`).
/// In a setuid or setgid program, symbolic links are resolved first, and the file or folder and every folder
/// above it, up to /, must be owned by root and writable only by root: otherwise a local user could replace
/// the plugin, before or after this check, and have the program run their code with root's rights.
bool trustedPath( const std::string &path, std::string &usePath )
{
    usePath = path;
    if( !secureMode() )
    {
        return true;
    }

    char resolved[PATH_MAX];
    bool ok = ( realpath( path.c_str(), resolved ) != nullptr );
    if( ok )
    {
        usePath = resolved;
        std::string p = usePath;
        while( ok )
        {
            struct stat st;
            ok = ( lstat( p.c_str(), &st ) == 0 && st.st_uid == 0 && !( st.st_mode & ( S_IWGRP | S_IWOTH ) ) );
            if( p == "/" )
            {
                break;
            }
            size_t slash = p.find_last_of( '/' );
            p            = ( slash == 0 ) ? "/" : p.substr( 0, slash );
        }
    }

    if( !ok )
    {
        std::cerr << "XWCToolkit log plugins: " << path
                  << " not used: in a setuid program a plugin and every folder above it must be owned by root and"
                     " writable only by root\n";
    }
    return ok;
}
} // namespace

LogPluginLoader::LoadedPlugin::~LoadedPlugin()
{
    if( plugin && dl_handle )
    {
        void *sym = dlsym( dl_handle, "destroy_schema_plugin" );
        if( sym )
        {
            reinterpret_cast<DestroySchemaPluginFunc>( sym )( plugin );
        }
    }
    plugin = nullptr;

    if( dl_handle )
    {
        dlclose( dl_handle );
        dl_handle = nullptr;
    }
}

LogPluginLoader::LogPluginLoader()
{
    // secure_getenv: ignored in setuid programs, which only load from the folder set at build time
    const char *env_path = secure_getenv( "XWCTK_PLUGIN_PATH" );
    if( env_path && env_path[0] != '\0' )
    {
        addSearchPath( env_path );
    }

    addSearchPath( XWCTK_PLUGIN_PATH );
}

LogPluginLoader::~LogPluginLoader()
{
    unloadAll();
}

void LogPluginLoader::addSearchPath( const std::string &path )
{
    if( std::find( m_searchPaths.begin(), m_searchPaths.end(), path ) == m_searchPaths.end() )
    {
        m_searchPaths.push_back( path );
    }
}

int LogPluginLoader::loadPlugins()
{
    int loaded_count = 0;
    for( const auto &search_path : m_searchPaths )
    {
        for( const auto &file_path : discoverPluginFiles( search_path ) )
        {
            if( loadPlugin( file_path ) == 0 )
            {
                ++loaded_count;
            }
        }
    }
    return loaded_count;
}

int LogPluginLoader::loadPlugin( const std::string &path )
{
    for( const auto &p : m_plugins )
    {
        if( p->path == path )
        {
            return 0; // already loaded
        }
    }

    std::string loadPath;
    if( !trustedPath( path, loadPath ) )
    {
        return -1;
    }

    // RTLD_NODELETE: member accessors handed out by a plugin (logMetaDetail) stay valid until the program ends
    void *handle = dlopen( loadPath.c_str(), RTLD_NOW | RTLD_LOCAL | RTLD_NODELETE );
    if( !handle )
    {
        std::cerr << "XWCToolkit log plugins: cannot load " << path << ": " << dlerror() << "\n";
        return -1;
    }

    dlerror();
    void       *create_sym  = dlsym( handle, "create_schema_plugin" );
    const char *dlsym_error = dlerror();
    if( dlsym_error || !create_sym )
    {
        std::cerr << "XWCToolkit log plugins: " << path << " has no create_schema_plugin(): "
                  << ( dlsym_error ? dlsym_error : "symbol not found" ) << "\n";
        dlclose( handle );
        return -1;
    }

    auto loaded       = std::make_unique<LoadedPlugin>();
    loaded->dl_handle = handle;
    loaded->path      = path;
    try
    {
        loaded->plugin = reinterpret_cast<CreateSchemaPluginFunc>( create_sym )();
    }
    catch( const std::exception &e )
    {
        std::cerr << "XWCToolkit log plugins: " << path << ": create_schema_plugin() threw: " << e.what() << "\n";
        return -1;
    }

    if( !loaded->plugin )
    {
        std::cerr << "XWCToolkit log plugins: " << path << ": create_schema_plugin() returned nullptr\n";
        return -1; // ~LoadedPlugin closes the library
    }

    if( loaded->plugin->version != XWCTK_PLUGIN_VERSION )
    {
        std::cerr << "XWCToolkit log plugins: " << path << " was built for plugin interface version "
                  << loaded->plugin->version << ", this XWCToolkit uses version " << XWCTK_PLUGIN_VERSION
                  << ". Rebuild the app package against this XWCToolkit.\n";
        return -1; // ~LoadedPlugin destroys the plugin and closes the library
    }

    registerPluginTypes( loaded.get() );
    m_plugins.push_back( std::move( loaded ) );
    return 0;
}

const LogSchemaTypeHandler *LogPluginLoader::getTypeHandler( flatlogs::eventCodeT code ) const
{
    auto it = m_byCode.find( code );
    return it == m_byCode.end() ? nullptr : it->second;
}

const LogSchemaTypeHandler *LogPluginLoader::getTypeHandler( const std::string &name ) const
{
    auto it = m_byName.find( name );
    return it == m_byName.end() ? nullptr : it->second;
}

bool LogPluginLoader::hasType( flatlogs::eventCodeT code ) const
{
    return m_byCode.count( code ) > 0;
}

std::vector<flatlogs::eventCodeT> LogPluginLoader::getRegisteredCodes() const
{
    std::vector<flatlogs::eventCodeT> codes;
    codes.reserve( m_byCode.size() );
    for( const auto &entry : m_byCode )
    {
        codes.push_back( entry.first );
    }
    return codes;
}

void LogPluginLoader::unloadAll()
{
    m_byCode.clear();
    m_byName.clear();
    m_plugins.clear();
}

std::vector<std::string> LogPluginLoader::discoverPluginFiles( const std::string &path ) const
{
    std::vector<std::string> files;

    if( access( path.c_str(), F_OK ) != 0 )
    {
        return files; // a missing plugin folder just means no plugins are installed
    }
    std::string folder;
    if( !trustedPath( path, folder ) )
    {
        return files;
    }

    DIR *dir = opendir( folder.c_str() );
    if( !dir )
    {
        std::cerr << "XWCToolkit log plugins: cannot open " << path << ": " << strerror( errno ) << "\n";
        return files;
    }

    struct dirent *entry;
    while( ( entry = readdir( dir ) ) != nullptr )
    {
        std::string filename( entry->d_name );
        if( filename == "." || filename == ".." )
        {
            continue;
        }

        std::string full_path = path + "/" + filename;
        struct stat st;
        if( stat( full_path.c_str(), &st ) != 0 )
        {
            continue;
        }

        if( S_ISREG( st.st_mode ) && filename.size() > 3 && filename.substr( filename.size() - 3 ) == ".so" )
        {
            files.push_back( full_path );
        }
        else if( S_ISDIR( st.st_mode ) ) // one subfolder per app package
        {
            auto sub = discoverPluginFiles( full_path );
            files.insert( files.end(), sub.begin(), sub.end() );
        }
    }
    closedir( dir );

    std::sort( files.begin(), files.end() ); // same load order on every machine
    return files;
}

int LogPluginLoader::registerPluginTypes( LoadedPlugin *loaded )
{
    LogSchemaPlugin *plugin     = loaded->plugin;
    int              registered = 0;

    for( uint32_t i = 0; i < plugin->numTypes(); ++i )
    {
        const LogSchemaTypeHandler *handler = plugin->getType( i );
        if( !handler )
        {
            continue;
        }

        flatlogs::eventCodeT code = handler->logCode();
        std::string          name = handler->typeName();
        std::string          clash;

        if( logCodeValidCore( code ) )
        {
            clash = "its event code " + std::to_string( code ) + " is the core type " + eventCodeName( code );
        }
        else if( eventCodeCore( name ) != eventCodes::UNKNOWN )
        {
            clash = "its name is a core type";
        }
        else if( m_byCode.count( code ) )
        {
            clash = "its event code " + std::to_string( code ) + " is already used by " + m_byCode[code]->typeName();
        }
        else if( m_byName.count( name ) )
        {
            clash = "its name is already used by another plugin";
        }

        if( !clash.empty() )
        {
            std::cerr << "XWCToolkit log plugins: " << loaded->path << ": type " << name << " skipped: " << clash
                      << "\n";
            continue;
        }

        m_byCode[code] = handler;
        m_byName[name] = handler;
        ++registered;
    }

    return registered;
}

LogPluginLoader &getPluginLoader()
{
    static LogPluginLoader loader;
    static const bool      loaded = []() {
        loader.loadPlugins();
        return true;
    }();
    (void)loaded;
    return loader;
}

// ---------------------------------------------------------------------------------------------------------------
// Called from the default case of the core's generated log functions (logPluginHooks.hpp)

namespace
{
const LogSchemaTypeHandler *handlerFor( flatlogs::bufferPtrT &buffer )
{
    return getPluginLoader().getTypeHandler( flatlogs::logHeader::eventCode( buffer ) );
}
} // namespace

std::ostream &pluginStdFormat( std::ostream &ios, flatlogs::bufferPtrT &buffer )
{
    if( auto h = handlerFor( buffer ) )
    {
        return h->stdFormat( ios, buffer );
    }
    return ios << "Unknown log type: " << flatlogs::logHeader::eventCode( buffer ) << "\n";
}

std::ostream &pluginShortStdFormat( std::ostream &ios, const std::string &appName, flatlogs::bufferPtrT &buffer )
{
    if( auto h = handlerFor( buffer ) )
    {
        return h->shortStdFormat( ios, appName, buffer );
    }
    return ios << "Unknown log type: " << flatlogs::logHeader::eventCode( buffer ) << "\n";
}

std::ostream &pluginMinStdFormat( std::ostream &ios, flatlogs::bufferPtrT &buffer )
{
    if( auto h = handlerFor( buffer ) )
    {
        return h->minStdFormat( ios, buffer );
    }
    return ios << "Unknown log type: " << flatlogs::logHeader::eventCode( buffer ) << "\n";
}

bool pluginTypeSchema( flatlogs::eventCodeT ec, std::string &name, const uint8_t *&schema, unsigned int &schemaLen )
{
    auto h = getPluginLoader().getTypeHandler( ec );
    if( !h )
    {
        return false;
    }
    name      = h->typeName();
    schema    = h->binarySchema();
    schemaLen = h->binarySchemaLength();
    return true;
}

bool logPluginVerify( flatlogs::eventCodeT ec, flatlogs::bufferPtrT &buffer, flatlogs::msgLenT len )
{
    if( auto h = getPluginLoader().getTypeHandler( ec ) )
    {
        return h->verify( buffer, len );
    }
    std::cerr << "Unknown log type: " << ec << "\n";
    return false;
}

bool logPluginCodeValid( flatlogs::eventCodeT ec )
{
    return getPluginLoader().hasType( ec );
}

std::string logPluginEventCodeName( flatlogs::eventCodeT ec )
{
    auto h = getPluginLoader().getTypeHandler( ec );
    return h ? std::string( h->typeName() ) : std::string();
}

flatlogs::eventCodeT logPluginEventCode( const std::string &name )
{
    auto h = getPluginLoader().getTypeHandler( name );
    return h ? h->logCode() : eventCodes::UNKNOWN;
}

logMetaDetail logPluginMemberAccessor( flatlogs::eventCodeT ec, const std::string &memberName )
{
    if( auto h = getPluginLoader().getTypeHandler( ec ) )
    {
        return h->memberAccessor( memberName );
    }
    std::cerr << "Missing logMemberAccessor case entry for " << ec << ": " << memberName << '\n';
    return logMetaDetail();
}

} // namespace logger
} // namespace MagAOX
