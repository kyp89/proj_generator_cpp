#include "projectGenerator.hpp"

#include <stdexcept>

namespace ProjectGenerator {
    void clearPath(const std::filesystem::path projectPath) {
        try {
            if(std::filesystem::exists(projectPath)) {
                std::filesystem::remove_all(projectPath);
                std::cout << "Folder/file was removed: " << projectPath.string() << std::endl;
            }
        } catch (const std::filesystem::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void generateProject(const std::filesystem::path appPath, const ProjectParams& projectParams) {
        std::cout << "generateProject: " << projectParams.path.string() << ", Project Name: " << projectParams.name << std::endl;

        try {
            const std::filesystem::path fullProjectPath = projectParams.path / projectParams.name;
            if(std::filesystem::exists(fullProjectPath)) {
                if(!projectParams.overwrite) {
                    std::cout << "Folders already exist: " << fullProjectPath.string()
                              << " (use " << PROJECT_OVERWRITE << " " << PROJECT_OVERWRITE_VAL << " to replace)" << std::endl;
                    return;
                }
                clearPath(fullProjectPath);
            }
            createProjectDirs(fullProjectPath);
            copyProjectFiles(fullProjectPath, appPath, projectParams);
        } catch (const std::filesystem::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void createProjectDirs(const std::filesystem::path fullProjectPath) {
        std::filesystem::create_directories(fullProjectPath);
        std::filesystem::path srcPath = fullProjectPath / "src";
        std::filesystem::create_directories(srcPath);
        std::filesystem::path includePath = fullProjectPath  / "include";
        std::filesystem::create_directories(includePath);
        std::filesystem::path vscodePath = fullProjectPath / ".vscode";
        std::filesystem::create_directories(vscodePath);
        std::filesystem::path testsPath = fullProjectPath / "tests";
        std::filesystem::create_directories(testsPath);
    }

    void copyProjectFiles(const std::filesystem::path fullProjectPath, const std::filesystem::path appPath, const ProjectParams& projectParams) {
        try {
            std::filesystem::path templatesDir = appPath / "templates";

            std::filesystem::path cmakeListsFileSrc = templatesDir / "CMakeLists.txt";
            std::filesystem::path cmakeListsFileDest = fullProjectPath / "CMakeLists.txt";
            std::filesystem::copy_file(
                cmakeListsFileSrc,
                cmakeListsFileDest,
                std::filesystem::copy_options::overwrite_existing
            );
            updateCmakeListsFile(cmakeListsFileDest, templatesDir, projectParams);

            std::filesystem::path gitIgnoreFileSrc = templatesDir / ".gitignore";
            std::filesystem::path gitIgnoreFileDest = fullProjectPath / ".gitignore";
            std::filesystem::copy_file(
                gitIgnoreFileSrc,
                gitIgnoreFileDest,
                std::filesystem::copy_options::overwrite_existing
            );

            std::filesystem::path launchJsonFileSrc = projectParams.useRayLib
                ? templatesDir / RAYLIBTemplateFiles::RAYLIB_LAUNCH_JSON
                : templatesDir / CommonTemplateFiles::LAUNCH_JSON;
            std::filesystem::path launchJsonFileDest = fullProjectPath / ".vscode" /"launch.json";
            std::filesystem::copy_file(
                launchJsonFileSrc,
                launchJsonFileDest,
                std::filesystem::copy_options::overwrite_existing
            );

            updateVSLaunchJSONFile(launchJsonFileDest, projectParams);

            std::filesystem::path tasksJsonFileSrc = projectParams.useRayLib
                ? templatesDir / RAYLIBTemplateFiles::RAYLIB_TASKS_JSON
                : templatesDir / CommonTemplateFiles::TASKS_JSON;
            std::filesystem::path tasksJsonFileDest = fullProjectPath / ".vscode" /"tasks.json";
            std::filesystem::copy_file(
                tasksJsonFileSrc,
                tasksJsonFileDest,
                std::filesystem::copy_options::overwrite_existing
            );
            updateVSLaunchJSONFile(tasksJsonFileDest, projectParams);

            if(projectParams.useSdl) {
                std::filesystem::path mainFileSrc = templatesDir / SDLTemplateFiles::SDL_MAIN;
                std::filesystem::path mainFileDest = fullProjectPath / "tests" /"main.cpp";
                std::filesystem::copy_file(
                    mainFileSrc,
                    mainFileDest,
                    std::filesystem::copy_options::overwrite_existing
                );
            } else if(projectParams.useRayLib) {
                std::filesystem::path mainFileDest = fullProjectPath / "tests" /"main.cpp";
                createRayLibMainFile(mainFileDest, templatesDir, projectParams);
            } else {
                std::filesystem::path mainFileSrc = projectParams.type == ProjectType::Library
                    ? templatesDir / LIBTemplateFiles::LIBRARY_MAIN
                    : templatesDir / "main.cpp";
                std::filesystem::path mainFileDest = fullProjectPath / "tests" /"main.cpp";
                std::filesystem::copy_file(
                    mainFileSrc,
                    mainFileDest,
                    std::filesystem::copy_options::overwrite_existing
                );
                updateMainFile(mainFileDest, projectParams);
            }

            if(projectParams.type == ProjectType::Library) {
                copyLibraryFiles(fullProjectPath, templatesDir, projectParams);
            }
            if(projectParams.useRayLib) {
                // Uruchamia emcmake / emrun w środowisku emsdk - zadania Web w tasks.json (Windows)
                std::filesystem::create_directories(fullProjectPath / ProjectDirs::SCRIPTS);
                std::filesystem::copy_file(
                    templatesDir / RAYLIBTemplateFiles::RAYLIB_EMSDK_BAT,
                    fullProjectPath / ProjectDirs::SCRIPTS / "emsdk.bat",
                    std::filesystem::copy_options::overwrite_existing
                );
            }
            if(projectParams.useI18n) {
                copyI18nFiles(fullProjectPath, templatesDir, projectParams);
            }
            if(projectParams.useGamepad) {
                copyGamepadFiles(fullProjectPath, templatesDir);
            }
        } catch (const std::filesystem::filesystem_error& e) {
            std::cerr << "Error: " << e.what() << "\n";
        }
    }

    void copyLibraryFiles(const std::filesystem::path fullProjectPath, const std::filesystem::path templatesDir, const ProjectParams& projectParams) {
        std::filesystem::path headerFileSrc = templatesDir / LIBTemplateFiles::LIBRARY_HEADER;
        std::filesystem::path headerFileDest = fullProjectPath / "include" / (projectParams.name + ".hpp");
        std::filesystem::copy_file(
            headerFileSrc,
            headerFileDest,
            std::filesystem::copy_options::overwrite_existing
        );
        updateMainFile(headerFileDest, projectParams);

        std::filesystem::path sourceFileSrc = templatesDir / LIBTemplateFiles::LIBRARY_SOURCE;
        std::filesystem::path sourceFileDest = fullProjectPath / "src" / (projectParams.name + ".cpp");
        std::filesystem::copy_file(
            sourceFileSrc,
            sourceFileDest,
            std::filesystem::copy_options::overwrite_existing
        );
        updateMainFile(sourceFileDest, projectParams);
    }

    // Własna pętla zamiast std::filesystem::copy(..., recursive): w libstdc++ (MinGW) rekurencyjne
    // copy tworzy podkatalogi przez create_directory(to, from), które na Windows nie jest
    // zaimplementowane i rzuca wyjątek.
    void copyDirectory(const std::filesystem::path from, const std::filesystem::path to) {
        if(!std::filesystem::is_directory(from)) {
            throw std::runtime_error("Template directory not found: " + from.string());
        }
        std::filesystem::create_directories(to);
        for(const auto& entry : std::filesystem::recursive_directory_iterator(from)) {
            const std::filesystem::path target = to / std::filesystem::relative(entry.path(), from);
            if(entry.is_directory()) {
                std::filesystem::create_directories(target);
            } else if(entry.is_regular_file()) {
                std::filesystem::create_directories(target.parent_path());
                std::filesystem::copy_file(
                    entry.path(),
                    target,
                    std::filesystem::copy_options::overwrite_existing
                );
            }
        }
    }

    void copyI18nFiles(const std::filesystem::path fullProjectPath, const std::filesystem::path templatesDir, const ProjectParams& projectParams) {
        copyDirectory(templatesDir / I18NTemplateFiles::I18N_LIB_DIR, fullProjectPath / ProjectDirs::I18N_LIB);
        copyDirectory(templatesDir / I18NTemplateFiles::I18N_LANG_DIR, fullProjectPath / ProjectDirs::LANG);
        // Czcionka z polskimi (i innymi łacińskimi) znakami - potrzebna tylko do rysowania w raylib
        if(projectParams.useRayLib) {
            copyDirectory(templatesDir / I18NTemplateFiles::I18N_FONTS_DIR, fullProjectPath / ProjectDirs::FONTS);
        }
    }

    void copyGamepadFiles(const std::filesystem::path fullProjectPath, const std::filesystem::path templatesDir) {
        copyDirectory(templatesDir / GAMEPADTemplateFiles::GAMEPAD_LIB_DIR, fullProjectPath / ProjectDirs::GAMEPAD_LIB);
    }

    // Plik *.snippet.txt dzieli się na sekcje: linia "//@@INIT" zaczyna sekcję INIT itd.
    std::unordered_map<std::string, std::string> parseSnippetSections(const std::string& content) {
        std::unordered_map<std::string, std::string> sections;
        const std::string prefix(MainSnippetKeys::SECTION_PREFIX);
        std::string current;
        std::istringstream stream(content);
        std::string line;
        while(std::getline(stream, line)) {
            if(!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if(line.rfind(prefix, 0) == 0) {
                current = line.substr(prefix.size());
                continue;
            }
            if(!current.empty()) {
                sections[current] += line + "\n";
            }
        }
        return sections;
    }

    // Podmienia znacznik stojący w osobnej linii. Pusta wartość usuwa całą linię.
    void replaceMarkerLine(std::string& content, const std::string& marker, const std::string& value) {
        std::size_t pos = content.find(marker);
        if(pos == std::string::npos) {
            return;
        }
        if(value.empty()) {
            std::size_t lineEnd = content.find('\n', pos);
            content.erase(pos, lineEnd == std::string::npos ? std::string::npos : lineEnd - pos + 1);
            return;
        }
        std::string trimmed = value;
        while(!trimmed.empty() && (trimmed.back() == '\n' || trimmed.back() == '\r')) {
            trimmed.pop_back();
        }
        content.replace(pos, marker.size(), trimmed);
    }

    void createRayLibMainFile(std::filesystem::path mainFileDest, const std::filesystem::path templatesDir, const ProjectParams& projectParams) {
        std::string content = getFileContent((templatesDir / RAYLIBTemplateFiles::RAYLIB_MAIN).string());
        const bool useCrLf = content.find("\r\n") != std::string::npos;
        replaceAll(content, "\r\n", "\n");

        std::vector<std::filesystem::path> snippetFiles;
        if(projectParams.useI18n) {
            snippetFiles.push_back(templatesDir / I18NTemplateFiles::I18N_MAIN_SNIPPET);
        } else {
            snippetFiles.push_back(templatesDir / RAYLIBTemplateFiles::RAYLIB_MAIN_DEFAULT_SNIPPET);
        }
        if(projectParams.useGamepad) {
            snippetFiles.push_back(templatesDir / GAMEPADTemplateFiles::GAMEPAD_MAIN_SNIPPET);
        }

        std::vector<std::unordered_map<std::string, std::string>> snippets;
        for(const auto& file : snippetFiles) {
            snippets.push_back(parseSnippetSections(getFileContent(file.string())));
        }

        for(const std::string_view section : MainSnippetKeys::SECTIONS) {
            std::string value;
            for(const auto& snippet : snippets) {
                auto it = snippet.find(std::string(section));
                if(it == snippet.end()) {
                    continue;
                }
                if(!value.empty()) {
                    value += "\n";
                }
                value += it->second;
            }
            const std::string marker = std::string(MainSnippetKeys::MARKER_PREFIX) + std::string(section) + std::string(MainSnippetKeys::MARKER_SUFFIX);
            replaceMarkerLine(content, marker, value);
        }

        replaceAll(content, std::string(CmakeParams::PROJECT_NAME), projectParams.name);
        if(useCrLf) {
            replaceAll(content, "\n", "\r\n");
        }

        std::ofstream output(mainFileDest, std::ios::binary);
        output << content;
    }

    ProjectParams getParamsFromArgs(int argc, char* argv[]) {
        ProjectParams projectParams;
        for(int i = 0; i + 1 < argc; i++) {
            if(argv[i] == ProjectGenerator::PROJECT_NAME) {
                projectParams.name = argv[i+1];
            }
            if(argv[i] == ProjectGenerator::PROJECT_PATH) {
                projectParams.path = argv[i+1];
            }
            if(argv[i] == ProjectGenerator::PROJECT_USE_SDL) {
                projectParams.useSdl = argv[i+1] == ProjectGenerator::PROJECT_USE_SDL_VAL;
            }
            if(argv[i] == ProjectGenerator::PROJECT_USE_RAYLIB) {
                projectParams.useRayLib = argv[i+1] == ProjectGenerator::PROJECT_USE_RAYLIB_VAL;
            }
            if(argv[i] == ProjectGenerator::PROJECT_RAYLIB_VERSION) {
                projectParams.rayLibVersion = argv[i+1];
            }
            if(argv[i] == ProjectGenerator::PROJECT_USE_JSON) {
                projectParams.useJson = argv[i+1] == ProjectGenerator::PROJECT_USE_JSON_VAL;
            }
            if(argv[i] == ProjectGenerator::PROJECT_USE_HTTP) {
                projectParams.useHttp = argv[i+1] == ProjectGenerator::PROJECT_USE_HTTP_VAL;
            }
            if(argv[i] == ProjectGenerator::PROJECT_USE_ZIP) {
                projectParams.useZip = argv[i+1] == ProjectGenerator::PROJECT_USE_ZIP_VAL;
            }
            if(argv[i] == ProjectGenerator::PROJECT_USE_I18N) {
                projectParams.useI18n = argv[i+1] == ProjectGenerator::PROJECT_USE_I18N_VAL;
            }
            if(argv[i] == ProjectGenerator::PROJECT_USE_GAMEPAD) {
                projectParams.useGamepad = argv[i+1] == ProjectGenerator::PROJECT_USE_GAMEPAD_VAL;
            }
            if(argv[i] == ProjectGenerator::PROJECT_TYPE) {
                projectParams.type = argv[i+1] == ProjectGenerator::PROJECT_TYPE_LIB_VAL
                    ? ProjectType::Library
                    : ProjectType::App;
            }
            if(argv[i] == ProjectGenerator::PROJECT_OVERWRITE) {
                projectParams.overwrite = argv[i+1] == ProjectGenerator::PROJECT_OVERWRITE_VAL;
            }
        }
        // Zależności między opcjami
        if(projectParams.useI18n && !projectParams.useJson) {
            projectParams.useJson = true;
            std::cout << "Info: " << PROJECT_USE_I18N << " requires JSON - enabling " << PROJECT_USE_JSON << std::endl;
        }
        if(projectParams.useGamepad && !projectParams.useRayLib) {
            projectParams.useRayLib = true;
            std::cout << "Info: " << PROJECT_USE_GAMEPAD << " requires raylib - enabling " << PROJECT_USE_RAYLIB << std::endl;
        }
        return projectParams;
    }

    bool isHelpRequested(int argc, char* argv[]) {
        for(int i = 1; i < argc; i++) {
            if(argv[i] == ProjectGenerator::HELP || argv[i] == ProjectGenerator::HELP_SHORT) {
                return true;
            }
        }
        return false;
    }

    void printHelp() {
        std::cout << R"(Usage: ProjGenCpp [options]

Options:
  --projectName <name>      Project name (default: MyNewProject)
  --projectPath <path>      Directory where the project is created (default: current directory)
  --projectType <app|lib>   app - executable, lib - library + test executable (default: app)
  --useSDL yes              Add SDL3
  --useRAYLIB yes           Add raylib
  --versionRAYLIB <tag>     raylib version / git tag (default: 6.2)
  --useJSON yes             Add nlohmann/json (JSON)
  --useHTTP yes             Add cpr (HTTP/HTTPS requests)
  --useZIP yes              Add kuba--/zip (ZIP compression/extraction)
  --useI18N yes             Add translations library (assets/lang/<code>.json, enables JSON)
  --useGAMEPAD yes          Add RayLibGamePadLib - keyboard/mouse/gamepad (Xbox, PS) actions (enables raylib)
  --overwrite yes           Remove and regenerate the project if it already exists
  --help, -h                Show this help

Examples:
  ProjGenCpp --projectName MyLib --projectType lib --useJSON yes --useHTTP yes
  ProjGenCpp --projectName MyGame --useRAYLIB yes --useI18N yes --useGAMEPAD yes
)";
    }

    void updateCmakeListsFile(std::filesystem::path cmakeListsFileDest, const std::filesystem::path templatesDir, const ProjectParams& projectParams) {
        std::unordered_map<std::string, std::string> params = {
            {
                std::string(CmakeParams::PROJECT_NAME),
                std::string(projectParams.name)
            },
            {
                std::string(CmakeParams::CMAKE_VERSION),
                projectParams.cmakeVersion
            }
        };
        //Add fetch_Content
        if(projectParams.useSdl || projectParams.useRayLib || projectParams.useJson || projectParams.useHttp || projectParams.useZip) {
            params[std::string(CmakeParamsKeys::FETCH_CONTENT)] = std::string(CmakeParamsCommonValue::FETCH_CONTENT);
        } else {
            params[std::string(CmakeParamsKeys::FETCH_CONTENT)] = "";
        }
        //Biblioteka: zależności linkowane PUBLIC do biblioteki, exe dostaje je przechodnio
        const bool isLibrary = projectParams.type == ProjectType::Library;
        std::unordered_map<std::string, std::string> linkParams = {
            {
                std::string(CmakeParams::LINK_TARGET),
                isLibrary ? "${PROJECT_NAME}Lib" : "${PROJECT_NAME}"
            },
            {
                std::string(CmakeParams::LINK_SCOPE),
                isLibrary ? "PUBLIC" : "PRIVATE"
            }
        };
        if(isLibrary) {
            params[std::string(CmakeParamsKeys::LIBRARY_TARGET)] = getFileContent((templatesDir / LIBTemplateFiles::LIBRARY_TARGET).string());
            params[std::string(CmakeParamsKeys::LIBRARY_LINK)] = getFileContent((templatesDir / LIBTemplateFiles::LIBRARY_LINK).string());
        } else {
            params[std::string(CmakeParamsKeys::LIBRARY_TARGET)] = "";
            params[std::string(CmakeParamsKeys::LIBRARY_LINK)] = "";
        }
        if(projectParams.useSdl) {
            params[std::string(CmakeParamsKeys::SDL_FETCH)] = getFileContent((templatesDir / SDLTemplateFiles::SDL_FETCH).string());
            params[std::string(CmakeParamsKeys::SDL_TARGET_LINK)] = getTemplateContent((templatesDir / SDLTemplateFiles::SDL_TARGET_LINK).string(), linkParams);
            params[std::string(CmakeParamsKeys::SDL_COPY_DLL)] = getFileContent((templatesDir / SDLTemplateFiles::SDL_COPY_DLL).string());
        } else if(projectParams.useSdl == false) {
            params[std::string(CmakeParamsKeys::SDL_FETCH)] = "";
            params[std::string(CmakeParamsKeys::SDL_TARGET_LINK)] = "";
            params[std::string(CmakeParamsKeys::SDL_COPY_DLL)] = "";
        }
        if(projectParams.useRayLib) {
            std::unordered_map<std::string, std::string> rayLibFetchParams = {
                {
                    std::string(CmakeParams::RAYLIB_VERSION),
                    projectParams.rayLibVersion
                }
            };
            params[std::string(CmakeParamsKeys::RAYLIB_FETCH)] = getTemplateContent((templatesDir / RAYLIBTemplateFiles::RAYLIB_FETCH).string(), rayLibFetchParams);
            params[std::string(CmakeParamsKeys::RAYLIB_TARGET_LINK)] = getTemplateContent((templatesDir / RAYLIBTemplateFiles::RAYLIB_TARGET_LINK).string(), linkParams);
        } else if(projectParams.useRayLib == false) {
            params[std::string(CmakeParamsKeys::RAYLIB_FETCH)] = "";
            params[std::string(CmakeParamsKeys::RAYLIB_TARGET_LINK)] = "";
        }
        if(projectParams.useJson) {
            params[std::string(CmakeParamsKeys::JSON_FETCH)] = getFileContent((templatesDir / JSONTemplateFiles::JSON_FETCH).string());
            params[std::string(CmakeParamsKeys::JSON_TARGET_LINK)] = getTemplateContent((templatesDir / JSONTemplateFiles::JSON_TARGET_LINK).string(), linkParams);
        } else {
            params[std::string(CmakeParamsKeys::JSON_FETCH)] = "";
            params[std::string(CmakeParamsKeys::JSON_TARGET_LINK)] = "";
        }
        if(projectParams.useHttp) {
            params[std::string(CmakeParamsKeys::HTTP_FETCH)] = getFileContent((templatesDir / HTTPTemplateFiles::HTTP_FETCH).string());
            params[std::string(CmakeParamsKeys::HTTP_TARGET_LINK)] = getTemplateContent((templatesDir / HTTPTemplateFiles::HTTP_TARGET_LINK).string(), linkParams);
        } else {
            params[std::string(CmakeParamsKeys::HTTP_FETCH)] = "";
            params[std::string(CmakeParamsKeys::HTTP_TARGET_LINK)] = "";
        }
        if(projectParams.useZip) {
            params[std::string(CmakeParamsKeys::ZIP_FETCH)] = getFileContent((templatesDir / ZIPTemplateFiles::ZIP_FETCH).string());
            params[std::string(CmakeParamsKeys::ZIP_TARGET_LINK)] = getTemplateContent((templatesDir / ZIPTemplateFiles::ZIP_TARGET_LINK).string(), linkParams);
        } else {
            params[std::string(CmakeParamsKeys::ZIP_FETCH)] = "";
            params[std::string(CmakeParamsKeys::ZIP_TARGET_LINK)] = "";
        }
        if(projectParams.useI18n) {
            params[std::string(CmakeParamsKeys::I18N_TARGET)] = getFileContent((templatesDir / I18NTemplateFiles::I18N_TARGET).string());
            params[std::string(CmakeParamsKeys::I18N_TARGET_LINK)] = getTemplateContent((templatesDir / I18NTemplateFiles::I18N_TARGET_LINK).string(), linkParams);
        } else {
            params[std::string(CmakeParamsKeys::I18N_TARGET)] = "";
            params[std::string(CmakeParamsKeys::I18N_TARGET_LINK)] = "";
        }
        if(projectParams.useGamepad) {
            params[std::string(CmakeParamsKeys::GAMEPAD_TARGET)] = getFileContent((templatesDir / GAMEPADTemplateFiles::GAMEPAD_TARGET).string());
            params[std::string(CmakeParamsKeys::GAMEPAD_TARGET_LINK)] = getTemplateContent((templatesDir / GAMEPADTemplateFiles::GAMEPAD_TARGET_LINK).string(), linkParams);
        } else {
            params[std::string(CmakeParamsKeys::GAMEPAD_TARGET)] = "";
            params[std::string(CmakeParamsKeys::GAMEPAD_TARGET_LINK)] = "";
        }
        if(projectParams.useRayLib) {
            params[std::string(CmakeParamsKeys::CONSOLE_OPTIONS)] = getFileContent((templatesDir / RAYLIBTemplateFiles::RAYLIB_CONSOLE_OPTIONS).string());
            params[std::string(CmakeParamsKeys::RAYLIB_PLATFORM)] = getFileContent((templatesDir / RAYLIBTemplateFiles::RAYLIB_PLATFORM).string());
        } else {
            params[std::string(CmakeParamsKeys::CONSOLE_OPTIONS)] = getFileContent((templatesDir / CommonTemplateFiles::CONSOLE_OPTIONS).string());
            params[std::string(CmakeParamsKeys::RAYLIB_PLATFORM)] = "";
        }
        if(projectParams.useRayLib || projectParams.useI18n) {
            params[std::string(CmakeParamsKeys::ASSETS_COPY)] = getFileContent((templatesDir / CommonTemplateFiles::ASSETS_COPY).string());
        } else {
            params[std::string(CmakeParamsKeys::ASSETS_COPY)] = "";
        }
        replaceInFile(cmakeListsFileDest.string(), params);
    }

    void updateVSLaunchJSONFile(std::filesystem::path launchJsonPath, const ProjectParams& projectParams) {
        std::unordered_map<std::string, std::string> params = {
            {
                std::string(CmakeParams::PROJECT_NAME),
                std::string(projectParams.name)
            }
        };
        replaceInFile(launchJsonPath.string(), params);
    }

    void updateMainFile(std::filesystem::path mainFilePath, const ProjectParams& projectParams) {
        std::unordered_map<std::string, std::string> params = {
            {
                std::string(CmakeParams::PROJECT_NAME),
                std::string(projectParams.name)
            }
        };
        replaceInFile(mainFilePath.string(), params);
    }

    void replaceAll(std::string& str, const std::string& from, const std::string& to) {
            if (from.empty()) {
                return;
            }

            std::size_t startPos = 0;

            while ((startPos = str.find(from, startPos)) != std::string::npos) {
                str.replace(startPos, from.length(), to);
                startPos += to.length();
            }
    }

    void replaceInFile(const std::string& filePath, std::unordered_map<std::string, std::string>& params)
        {
            // Odczyt pliku
            // std::ifstream input(filePath);
            // std::stringstream buffer;
            // buffer << input.rdbuf();
            // std::string content = buffer.str();
            // input.close();
            std::string content = getFileContent(filePath);

            // Podmiana
            for(auto [key, value]: params) {
                replaceAll(content, key, value);
            }
            
            // Zapis pliku
            std::ofstream output(filePath);
            output << content;
    }

    std::string getFileContent(const std::string& filePath) {
        std::ifstream input(filePath);
        std::stringstream buffer;
        buffer << input.rdbuf();
        std::string content = buffer.str();
        input.close();
        return content;
    }

    std::string getTemplateContent(const std::string& filePath, std::unordered_map<std::string, std::string>& params) {
        std::string content = getFileContent(filePath);
        for(const auto& [key, value]: params) {
            replaceAll(content, key, value);
        }
        return content;
    }
    
}