#ifndef PROJECT_GENERATOR_H
#define PROJECT_GENERATOR_H

#include <string>
#include <iostream>
#include <filesystem>
#include <sstream>
#include <fstream>
#include <unordered_map>
#include <vector>

namespace ProjectGenerator {

    /*PARAMS*/
    inline  constexpr std::string_view PROJECT_NAME = "--projectName";
    inline  constexpr std::string_view PROJECT_PATH = "--projectPath";
    inline  constexpr std::string_view PROJECT_USE_SDL = "--useSDL";
    inline  constexpr std::string_view PROJECT_USE_SDL_VAL = "yes";
    inline  constexpr std::string_view PROJECT_USE_RAYLIB = "--useRAYLIB";
    inline  constexpr std::string_view PROJECT_USE_RAYLIB_VAL = "yes";
    inline  constexpr std::string_view PROJECT_RAYLIB_VERSION = "--versionRAYLIB";
    inline  constexpr std::string_view RAYLIB_DEFAULT_VERSION = "6.2";
    inline  constexpr std::string_view PROJECT_USE_JSON = "--useJSON";
    inline  constexpr std::string_view PROJECT_USE_JSON_VAL = "yes";
    inline  constexpr std::string_view PROJECT_USE_HTTP = "--useHTTP";
    inline  constexpr std::string_view PROJECT_USE_HTTP_VAL = "yes";
    inline  constexpr std::string_view PROJECT_USE_ZIP = "--useZIP";
    inline  constexpr std::string_view PROJECT_USE_ZIP_VAL = "yes";
    inline  constexpr std::string_view PROJECT_USE_I18N = "--useI18N";
    inline  constexpr std::string_view PROJECT_USE_I18N_VAL = "yes";
    inline  constexpr std::string_view PROJECT_USE_GAMEPAD = "--useGAMEPAD";
    inline  constexpr std::string_view PROJECT_USE_GAMEPAD_VAL = "yes";
    inline  constexpr std::string_view PROJECT_TYPE = "--projectType";
    inline  constexpr std::string_view PROJECT_TYPE_LIB_VAL = "lib";
    inline  constexpr std::string_view PROJECT_TYPE_APP_VAL = "app";
    inline  constexpr std::string_view PROJECT_OVERWRITE = "--overwrite";
    inline  constexpr std::string_view PROJECT_OVERWRITE_VAL = "yes";
    inline  constexpr std::string_view HELP = "--help";
    inline  constexpr std::string_view HELP_SHORT = "-h";

    namespace CmakeParamsKeys {
        constexpr std::string_view FETCH_CONTENT = "#{{FETCH_CONTENT}}";
        constexpr std::string_view SDL_FETCH = "#{{SDL_FETCH}}";
        constexpr std::string_view SDL_TARGET_LINK = "#{{SDL_TARGET_LINK}}";
        constexpr std::string_view SDL_COPY_DLL = "#{{SDL_COPY_DLL}}";
        constexpr std::string_view RAYLIB_FETCH = "#{{RAYLIB_FETCH}}";
        constexpr std::string_view RAYLIB_TARGET_LINK = "#{{RAYLIB_TARGET_LINK}}";
        constexpr std::string_view JSON_FETCH = "#{{JSON_FETCH}}";
        constexpr std::string_view JSON_TARGET_LINK = "#{{JSON_TARGET_LINK}}";
        constexpr std::string_view HTTP_FETCH = "#{{HTTP_FETCH}}";
        constexpr std::string_view HTTP_TARGET_LINK = "#{{HTTP_TARGET_LINK}}";
        constexpr std::string_view ZIP_FETCH = "#{{ZIP_FETCH}}";
        constexpr std::string_view ZIP_TARGET_LINK = "#{{ZIP_TARGET_LINK}}";
        constexpr std::string_view LIBRARY_TARGET = "#{{LIBRARY_TARGET}}";
        constexpr std::string_view LIBRARY_LINK = "#{{LIBRARY_LINK}}";
        constexpr std::string_view I18N_TARGET = "#{{I18N_TARGET}}";
        constexpr std::string_view I18N_TARGET_LINK = "#{{I18N_TARGET_LINK}}";
        constexpr std::string_view GAMEPAD_TARGET = "#{{GAMEPAD_TARGET}}";
        constexpr std::string_view GAMEPAD_TARGET_LINK = "#{{GAMEPAD_TARGET_LINK}}";
        constexpr std::string_view CONSOLE_OPTIONS = "#{{CONSOLE_OPTIONS}}";
        constexpr std::string_view RAYLIB_PLATFORM = "#{{RAYLIB_PLATFORM}}";
        constexpr std::string_view ASSETS_COPY = "#{{ASSETS_COPY}}";
    }

    // Znaczniki w szablonie RAYLIB/main.cpp i sekcje w plikach *.snippet.txt ("//@@INIT" itd.)
    namespace MainSnippetKeys {
        inline constexpr std::string_view SECTIONS[] = { "INCLUDES", "INIT", "UPDATE", "DRAW", "SHUTDOWN" };
        inline constexpr std::string_view MARKER_PREFIX = "//{{";
        inline constexpr std::string_view MARKER_SUFFIX = "}}";
        inline constexpr std::string_view SECTION_PREFIX = "//@@";
    }

    namespace CommonTemplateFiles {
        inline  constexpr std::string_view CONSOLE_OPTIONS = "console-options.template.txt";
        inline  constexpr std::string_view ASSETS_COPY = "assets-copy.template.txt";
        inline  constexpr std::string_view LAUNCH_JSON = "launch.json";
        inline  constexpr std::string_view TASKS_JSON = "tasks.json";
    }

    namespace CmakeParamsCommonValue {
        inline  constexpr std::string_view FETCH_CONTENT = "include(FetchContent)";
    }

    namespace SDLTemplateFiles {
        inline  constexpr std::string_view SDL_FETCH = "SDL/sdl-fetch.template.txt";
        inline  constexpr std::string_view SDL_TARGET_LINK = "SDL/sdl-link.template.txt";
        inline  constexpr std::string_view SDL_COPY_DLL = "SDL/sdl-copy-dll.template.txt";
        inline  constexpr std::string_view SDL_MAIN = "SDL/main.cpp";
    }

    namespace RAYLIBTemplateFiles {
        inline  constexpr std::string_view RAYLIB_FETCH = "RAYLIB/raylib-fetch.template.txt";
        inline  constexpr std::string_view RAYLIB_TARGET_LINK = "RAYLIB/raylib-link.template.txt";
        inline  constexpr std::string_view RAYLIB_MAIN = "RAYLIB/main.cpp";
        inline  constexpr std::string_view RAYLIB_MAIN_DEFAULT_SNIPPET = "RAYLIB/main-default.snippet.txt";
        inline  constexpr std::string_view RAYLIB_CONSOLE_OPTIONS = "RAYLIB/console-options.template.txt";
        inline  constexpr std::string_view RAYLIB_PLATFORM = "RAYLIB/raylib-platform.template.txt";
        inline  constexpr std::string_view RAYLIB_LAUNCH_JSON = "RAYLIB/launch.json";
        inline  constexpr std::string_view RAYLIB_TASKS_JSON = "RAYLIB/tasks.json";
        inline  constexpr std::string_view RAYLIB_EMSDK_BAT = "RAYLIB/emsdk.bat";
    }

    namespace JSONTemplateFiles {
        inline  constexpr std::string_view JSON_FETCH = "JSON/json-fetch.template.txt";
        inline  constexpr std::string_view JSON_TARGET_LINK = "JSON/json-link.template.txt";
    }

    namespace HTTPTemplateFiles {
        inline  constexpr std::string_view HTTP_FETCH = "HTTP/http-fetch.template.txt";
        inline  constexpr std::string_view HTTP_TARGET_LINK = "HTTP/http-link.template.txt";
    }

    namespace ZIPTemplateFiles {
        inline  constexpr std::string_view ZIP_FETCH = "ZIP/zip-fetch.template.txt";
        inline  constexpr std::string_view ZIP_TARGET_LINK = "ZIP/zip-link.template.txt";
    }

    namespace I18NTemplateFiles {
        inline  constexpr std::string_view I18N_TARGET = "I18N/i18n-target.template.txt";
        inline  constexpr std::string_view I18N_TARGET_LINK = "I18N/i18n-link.template.txt";
        inline  constexpr std::string_view I18N_LIB_DIR = "I18N/Translations";
        inline  constexpr std::string_view I18N_LANG_DIR = "I18N/lang";
        inline  constexpr std::string_view I18N_FONTS_DIR = "I18N/fonts";
        inline  constexpr std::string_view I18N_MAIN_SNIPPET = "I18N/main.snippet.txt";
    }

    namespace GAMEPADTemplateFiles {
        inline  constexpr std::string_view GAMEPAD_TARGET = "GAMEPAD/gamepad-target.template.txt";
        inline  constexpr std::string_view GAMEPAD_TARGET_LINK = "GAMEPAD/gamepad-link.template.txt";
        inline  constexpr std::string_view GAMEPAD_LIB_DIR = "GAMEPAD/RayLibGamePadLib";
        inline  constexpr std::string_view GAMEPAD_MAIN_SNIPPET = "GAMEPAD/main.snippet.txt";
    }

    // Katalogi w wygenerowanym projekcie
    namespace ProjectDirs {
        inline  constexpr std::string_view LIBS = "libs";
        inline  constexpr std::string_view I18N_LIB = "libs/Translations";
        inline  constexpr std::string_view GAMEPAD_LIB = "libs/RayLibGamePadLib";
        inline  constexpr std::string_view LANG = "assets/lang";
        inline  constexpr std::string_view FONTS = "assets/fonts";
        inline  constexpr std::string_view SCRIPTS = "scripts";
    }

    namespace LIBTemplateFiles {
        inline  constexpr std::string_view LIBRARY_TARGET = "LIB/lib-target.template.txt";
        inline  constexpr std::string_view LIBRARY_LINK = "LIB/lib-link.template.txt";
        inline  constexpr std::string_view LIBRARY_HEADER = "LIB/library.hpp";
        inline  constexpr std::string_view LIBRARY_SOURCE = "LIB/library.cpp";
        inline  constexpr std::string_view LIBRARY_MAIN = "LIB/main.cpp";
    }

    namespace CmakeParams {
        constexpr std::string_view PROJECT_NAME = "{{PROJECT_NAME}}";
        constexpr std::string_view CMAKE_VERSION = "{{CMAKE_VERSION}}";
        constexpr std::string_view LINK_TARGET = "{{LINK_TARGET}}";
        constexpr std::string_view LINK_SCOPE = "{{LINK_SCOPE}}";
        constexpr std::string_view RAYLIB_VERSION = "{{RAYLIB_VERSION}}";
    }

    enum class ProjectType {
        App,
        Library
    };

    struct ProjectParams
    {
        std::string name = "MyNewProject";
        std::filesystem::path path = "";
        std::string cmakeVersion = "3.26";
        bool useSdl = false;
        bool useRayLib = false;
        std::string rayLibVersion = std::string(RAYLIB_DEFAULT_VERSION);
        bool useJson = false;
        bool useHttp = false;
        bool useZip = false;
        bool useI18n = false;
        bool useGamepad = false;
        ProjectType type = ProjectType::App;
        bool overwrite = false;
    };
    
    ProjectParams getParamsFromArgs(int argc, char* argv[]);
    bool isHelpRequested(int argc, char* argv[]);
    void printHelp();
    void clearPath(const std::filesystem::path projectPath);
    void generateProject(const std::filesystem::path appPath, const ProjectParams& projectParams);
    void copyProjectFiles(const std::filesystem::path fullProjectPath, const std::filesystem::path appPath, const ProjectParams& projectParams);
    void createProjectDirs(const std::filesystem::path fullProjectPath);
    void updateCmakeListsFile(std::filesystem::path cmakeListsFileDest, const std::filesystem::path templatesDir, const ProjectParams& projectParams);
    void updateVSLaunchJSONFile(std::filesystem::path launchJsonPath, const ProjectParams& projectParams);
    void updateMainFile(std::filesystem::path mainFilePath, const ProjectParams& projectParams);
    void copyI18nFiles(const std::filesystem::path fullProjectPath, const std::filesystem::path templatesDir, const ProjectParams& projectParams);
    void copyGamepadFiles(const std::filesystem::path fullProjectPath, const std::filesystem::path templatesDir);
    void createRayLibMainFile(std::filesystem::path mainFileDest, const std::filesystem::path templatesDir, const ProjectParams& projectParams);
    std::unordered_map<std::string, std::string> parseSnippetSections(const std::string& content);
    void replaceMarkerLine(std::string& content, const std::string& marker, const std::string& value);
    void copyDirectory(const std::filesystem::path from, const std::filesystem::path to);
    void copyLibraryFiles(const std::filesystem::path fullProjectPath, const std::filesystem::path templatesDir, const ProjectParams& projectParams);
    std::string getTemplateContent(const std::string& filePath, std::unordered_map<std::string, std::string>& params);
    void replaceAll(std::string& str, const std::string& from, const std::string& to);
    void replaceInFile(const std::string& filePath, std::unordered_map<std::string, std::string>& params);
    std::string getFileContent(const std::string& filePath);
}

#endif