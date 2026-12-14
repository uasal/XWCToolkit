/** \file logPluginLoader.hpp
  * \brief Finds and loads the log-type plugins of app packages
  * \ingroup logger
  *
  * Plugins (see plugin.hpp) are shared libraries (.so) in a plugin folder or its subfolders. Folders searched,
  * in order:
  *  1. the folder in the environment variable XWCTK_PLUGIN_PATH, if set;
  *  2. the folder set when XWCToolkit was built (the CMake setting XWCTK_PLUGIN_PATH, by default /opt/MagAOX/plugins).
  *
  * In a setuid or setgid program (XWCToolkit apps are installed setuid) the environment variable is ignored, and a
  * plugin is used only if it and every folder above it are owned by root and writable only by root.
  *
  * A plugin is refused, with a message on stderr, if it was built for another XWCTK_PLUGIN_VERSION. A type is
  * refused if its event code or name is already used by a core type or by a plugin loaded earlier. Plugins are
  * loaded in sorted path order, so clashes are resolved the same way on every machine.
  */

#ifndef XWCTK_LOGGER_PLUGINLOADER_HPP
#define XWCTK_LOGGER_PLUGINLOADER_HPP

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "plugin.hpp"

namespace MagAOX
{
namespace logger
{

/// Loads plugins and keeps the registry of the types they provide.
/** \ingroup logger
  */
class LogPluginLoader
{
  public:
    /// A loaded plugin.
    struct LoadedPlugin
    {
        void            *dl_handle{ nullptr }; ///< dlopen handle
        LogSchemaPlugin *plugin{ nullptr };    ///< plugin instance
        std::string      path;                 ///< path of the .so file

        LoadedPlugin() = default;
        ~LoadedPlugin();

        LoadedPlugin( const LoadedPlugin & )            = delete;
        LoadedPlugin &operator=( const LoadedPlugin & ) = delete;
    };

  private:
    std::map<flatlogs::eventCodeT, const LogSchemaTypeHandler *> m_byCode; ///< registered types by event code
    std::map<std::string, const LogSchemaTypeHandler *>          m_byName; ///< registered types by name
    std::vector<std::unique_ptr<LoadedPlugin>>                   m_plugins;
    std::vector<std::string>                                     m_searchPaths;

  public:
    /// Sets up the default search folders. Loads nothing.
    LogPluginLoader();

    ~LogPluginLoader();

    LogPluginLoader( const LogPluginLoader & )            = delete;
    LogPluginLoader &operator=( const LogPluginLoader & ) = delete;

    /// Add a folder to search (ignored if already listed).
    void addSearchPath( const std::string &path );

    /// The folders that loadPlugins() searches, in order.
    const std::vector<std::string> &searchPaths() const
    {
        return m_searchPaths;
    }

    /// Load every plugin found in the search folders. Returns the number of plugins loaded.
    int loadPlugins();

    /// Load one plugin. Returns 0 on success, -1 if it could not be loaded or was refused.
    int loadPlugin( const std::string &path );

    /// The handler for an event code, or nullptr.
    const LogSchemaTypeHandler *getTypeHandler( flatlogs::eventCodeT code ) const;

    /// The handler for a type name, or nullptr.
    const LogSchemaTypeHandler *getTypeHandler( const std::string &name ) const;

    bool hasType( flatlogs::eventCodeT code ) const;

    size_t numPlugins() const
    {
        return m_plugins.size();
    }

    size_t numTypes() const
    {
        return m_byCode.size();
    }

    std::vector<flatlogs::eventCodeT> getRegisteredCodes() const;

    void unloadAll();

  private:
    std::vector<std::string> discoverPluginFiles( const std::string &path ) const;

    int registerPluginTypes( LoadedPlugin *loaded );
};

/// The loader used by the core's log functions (logPluginHooks.hpp).
/** Created, and its plugins loaded, on first use. Thread-safe.
  */
LogPluginLoader &getPluginLoader();

} // namespace logger
} // namespace MagAOX

#endif // XWCTK_LOGGER_PLUGINLOADER_HPP
