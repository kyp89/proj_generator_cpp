#include "Translations.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <set>

namespace i18n {

namespace {

// Spłaszcza JSON do mapy "a.b.c" -> tekst. Tablice dostają indeksy: "list.0", "list.1".
void flatten(const nlohmann::json& node, const std::string& prefix,
             std::unordered_map<std::string, std::string>& out) {
    if (node.is_object()) {
        for (auto it = node.begin(); it != node.end(); ++it) {
            flatten(it.value(), prefix.empty() ? it.key() : prefix + "." + it.key(), out);
        }
    } else if (node.is_array()) {
        for (size_t i = 0; i < node.size(); ++i) {
            flatten(node[i], prefix + "." + std::to_string(i), out);
        }
    } else if (node.is_string()) {
        out[prefix] = node.get<std::string>();
    } else if (!node.is_null()) {
        out[prefix] = node.dump();  // liczby i bool jako tekst
    }
}

// Dekoduje UTF-8 do codepointów. Błędne bajty są pomijane.
void appendCodepoints(const std::string& text, std::set<int>& out) {
    size_t i = 0;
    while (i < text.size()) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        int cp = 0;
        size_t len = 0;
        if (c < 0x80)              { cp = c;        len = 1; }
        else if ((c >> 5) == 0x6)  { cp = c & 0x1F; len = 2; }
        else if ((c >> 4) == 0xE)  { cp = c & 0x0F; len = 3; }
        else if ((c >> 3) == 0x1E) { cp = c & 0x07; len = 4; }
        else { ++i; continue; }

        if (i + len > text.size()) break;
        bool valid = true;
        for (size_t k = 1; k < len; ++k) {
            const unsigned char cc = static_cast<unsigned char>(text[i + k]);
            if ((cc >> 6) != 0x2) { valid = false; break; }
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (valid) {
            if (cp >= 32) out.insert(cp);
            i += len;
        } else {
            ++i;
        }
    }
}

void replaceAll(std::string& str, const std::string& from, const std::string& to) {
    if (from.empty()) return;
    size_t pos = 0;
    while ((pos = str.find(from, pos)) != std::string::npos) {
        str.replace(pos, from.length(), to);
        pos += to.length();
    }
}

}  // namespace

void Translator::setDirectory(const std::filesystem::path& dir) {
    dir_ = dir;
    reload();
}

bool Translator::setLanguage(const std::string& code) {
    Table table;
    if (!loadTable(code, table)) return false;
    current_ = std::move(table);
    language_ = code;
    warned_.clear();

    if (!fallback_.empty() && fallback_ != code && fallbackTable_.empty()) {
        loadTable(fallback_, fallbackTable_);
    }
    return true;
}

void Translator::setFallbackLanguage(const std::string& code) {
    fallback_ = code;
    fallbackTable_.clear();
    warned_.clear();
    if (!fallback_.empty() && fallback_ != language_) {
        loadTable(fallback_, fallbackTable_);
    }
}

std::vector<std::string> Translator::getAvailableLanguages() const {
    std::vector<std::string> result;
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(dir_, ec)) {
        if (entry.is_regular_file(ec) && entry.path().extension() == ".json") {
            result.push_back(entry.path().stem().string());
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

const std::string* Translator::find(const std::string& key) const {
    auto it = current_.find(key);
    if (it != current_.end()) return &it->second;
    if (fallback_ != language_) {
        it = fallbackTable_.find(key);
        if (it != fallbackTable_.end()) return &it->second;
    }
    return nullptr;
}

bool Translator::has(const std::string& key) const {
    return find(key) != nullptr;
}

std::string Translator::tr(const std::string& key) const {
    if (const std::string* value = find(key)) return *value;
    if (warned_.insert(key).second) {
        std::cerr << "[i18n] missing key '" << key << "' (language: '" << language_ << "')\n";
    }
    return key;
}

std::string Translator::tr(const std::string& key, const Args& args) const {
    std::string text = tr(key);
    for (const auto& [name, value] : args) {
        replaceAll(text, "{" + name + "}", value);
    }
    return text;
}

void Translator::reload() {
    current_.clear();
    fallbackTable_.clear();
    warned_.clear();
    if (!language_.empty()) loadTable(language_, current_);
    if (!fallback_.empty() && fallback_ != language_) loadTable(fallback_, fallbackTable_);
}

std::vector<int> Translator::collectCodepoints() const {
    std::set<int> codepoints;
    for (int c = 32; c < 127; ++c) codepoints.insert(c);

    for (const std::string& code : getAvailableLanguages()) {
        Table table;
        if (!loadTable(code, table)) continue;
        for (const auto& [key, value] : table) appendCodepoints(value, codepoints);
    }
    return std::vector<int>(codepoints.begin(), codepoints.end());
}

bool Translator::loadTable(const std::string& code, Table& out) const {
    const std::filesystem::path file = dir_ / (code + ".json");
    std::ifstream input(file);
    if (!input) {
        std::cerr << "[i18n] cannot open '" << file.string() << "'\n";
        return false;
    }
    try {
        const nlohmann::json json = nlohmann::json::parse(input);
        out.clear();
        flatten(json, "", out);
        return true;
    } catch (const nlohmann::json::exception& e) {
        std::cerr << "[i18n] invalid JSON in '" << file.string() << "': " << e.what() << "\n";
        return false;
    }
}

Translator& get() {
    static Translator instance;
    return instance;
}

}  // namespace i18n
