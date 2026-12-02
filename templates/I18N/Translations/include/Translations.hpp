#pragma once

// Translations - proste tłumaczenia z plików JSON.
//
// Każdy język to osobny plik w katalogu z tłumaczeniami (domyślnie assets/lang):
//   assets/lang/en.json, assets/lang/pl.json, ...
//
// Pliki mogą być zagnieżdżone - klucze łączy się kropką:
//   { "menu": { "start": "Start gry" }, "hud": { "score": "Wynik: {points}" } }
//
//   i18n::Translator& lang = i18n::get();
//   lang.setDirectory("assets/lang");
//   lang.setLanguage("pl");                          // brakujące klucze -> język zapasowy ("en")
//   lang.tr("menu.start");                           // "Start gry"
//   lang.tr("hud.score", {{"points", "10"}});        // "Wynik: 10"
//   i18n::tr("menu.start");                          // skrót do i18n::get().tr(...)
//
// Brakujący klucz (również w języku zapasowym) zwraca sam klucz i raz wypisuje ostrzeżenie.

#include <filesystem>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace i18n {

using Args = std::unordered_map<std::string, std::string>;

class Translator {
public:
    // Katalog z plikami <kod>.json. Zmiana katalogu przeładowuje wczytane języki.
    void setDirectory(const std::filesystem::path& dir);
    const std::filesystem::path& getDirectory() const { return dir_; }

    // Wczytuje <katalog>/<kod>.json. Przy błędzie zwraca false i nie zmienia bieżącego języka.
    bool setLanguage(const std::string& code);
    const std::string& getLanguage() const { return language_; }

    // Język, z którego brane są klucze brakujące w bieżącym (domyślnie "en"; "" = brak).
    void setFallbackLanguage(const std::string& code);
    const std::string& getFallbackLanguage() const { return fallback_; }

    // Kody języków dostępnych w katalogu (nazwy plików *.json bez rozszerzenia), posortowane.
    std::vector<std::string> getAvailableLanguages() const;

    // Czy klucz istnieje w bieżącym albo zapasowym języku.
    bool has(const std::string& key) const;

    std::string tr(const std::string& key) const;
    // Podmienia {nazwa} na wartości z args, np. "Wynik: {points}".
    std::string tr(const std::string& key, const Args& args) const;

    // Ponownie wczytuje bieżący i zapasowy język z dysku.
    void reload();

    // Wszystkie znaki (codepointy Unicode) użyte we WSZYSTKICH plikach językowych w katalogu
    // + podstawowe ASCII. Do LoadFontEx w raylib, żeby czcionka miała np. polskie znaki:
    //   std::vector<int> cp = lang.collectCodepoints();
    //   Font font = LoadFontEx("assets/fonts/x.ttf", 32, cp.data(), (int)cp.size());
    std::vector<int> collectCodepoints() const;

private:
    using Table = std::unordered_map<std::string, std::string>;

    bool loadTable(const std::string& code, Table& out) const;
    const std::string* find(const std::string& key) const;

    std::filesystem::path dir_ = "assets/lang";
    std::string language_;
    std::string fallback_ = "en";
    Table current_;
    Table fallbackTable_;
    mutable std::unordered_set<std::string> warned_;
};

// Globalna instancja - wygodna w grze, ale można też tworzyć własne obiekty Translator.
Translator& get();

inline std::string tr(const std::string& key) { return get().tr(key); }
inline std::string tr(const std::string& key, const Args& args) { return get().tr(key, args); }

}  // namespace i18n
