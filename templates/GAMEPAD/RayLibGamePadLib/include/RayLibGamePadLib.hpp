#pragma once

// RayLibGamePadLib - mapowanie wejścia (klawiatura / mysz / gamepad) na nazwane akcje.
//
//   rgp::InputMap input;
//   input.bindKey("jump", KEY_SPACE)
//        .bindGamepadButton("jump", GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
//   input.bindGamepadButton("confirm", GAMEPAD_BUTTON_RIGHT_FACE_DOWN); // ten sam przycisk, druga akcja
//
//   while (!WindowShouldClose()) {
//       input.update();                       // raz na klatkę, przed odczytem akcji
//       if (input.isActionJustPressed("jump")) { ... }
//   }

#include <raylib.h>

#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace rgp {

constexpr int ANY_GAMEPAD = -1;
constexpr int MAX_PADS = 4;

enum class InputSource { Key, MouseButton, MouseWheel, GamepadButton, GamepadAxis };

enum class AxisDir { Negative = -1, Positive = 1 };

enum class InputDevice { None, KeyboardMouse, Gamepad };

// Pojedyncze fizyczne wejście, które może aktywować akcję.
struct Binding {
    InputSource source = InputSource::Key;
    int code = 0;                     // KeyboardKey / MouseButton / GamepadButton / GamepadAxis
    AxisDir dir = AxisDir::Positive;  // dla GamepadAxis i MouseWheel
    float threshold = 0.5f;           // dla GamepadAxis: od jakiej siły (0..1) akcja jest "down"

    static Binding key(int key);
    static Binding mouseButton(int button);
    static Binding mouseWheel(AxisDir dir);
    static Binding gamepadButton(int button);
    static Binding gamepadAxis(int axis, AxisDir dir, float threshold = 0.5f);

    bool operator==(const Binding& o) const;
    bool operator!=(const Binding& o) const { return !(*this == o); }

    // Format do zapisu/odczytu: "key:32", "mouse:0", "wheel:+", "pad:7", "axis:0:-:0.50"
    std::string toString() const;
    static std::optional<Binding> fromString(const std::string& s);

    // Czytelna nazwa do UI, np. "Space", "Left Stick X-", "Face Down (A / Cross)"
    std::string describe() const;

    InputDevice device() const;
};

class InputMap {
public:
    using Callback = std::function<void()>;

    // --- Akcje i przypisania --------------------------------------------------
    // Jedno wejście może być przypisane do dowolnej liczby akcji,
    // a jedna akcja może mieć dowolną liczbę wejść.
    InputMap& addAction(const std::string& action);
    InputMap& bind(const std::string& action, const Binding& binding);
    InputMap& bindKey(const std::string& action, int key);
    InputMap& bindMouseButton(const std::string& action, int button);
    InputMap& bindMouseWheel(const std::string& action, AxisDir dir);
    InputMap& bindGamepadButton(const std::string& action, int button);
    InputMap& bindGamepadAxis(const std::string& action, int axis, AxisDir dir, float threshold = 0.5f);

    bool unbind(const std::string& action, const Binding& binding);
    int unbindEverywhere(const Binding& binding);  // zwraca liczbę akcji, z których usunięto
    void clearBindings(const std::string& action);
    bool removeAction(const std::string& action);
    void clear();

    bool hasAction(const std::string& action) const;
    std::vector<std::string> getActions() const;
    const std::vector<Binding>& getBindings(const std::string& action) const;
    std::vector<std::string> getActionsForBinding(const Binding& binding) const;

    // --- Aktualizacja -----------------------------------------------------------
    // Wołaj raz na klatkę (przed odczytem stanów). dt < 0 => GetFrameTime().
    void update(float dt = -1.0f);

    // --- Zapytania --------------------------------------------------------------
    bool isActionDown(const std::string& action) const;
    bool isActionUp(const std::string& action) const;
    bool isActionJustPressed(const std::string& action) const;
    bool isActionJustReleased(const std::string& action) const;

    // Siła akcji 0..1 (analogowa dla osi, 0/1 dla przycisków).
    float getActionStrength(const std::string& action) const;
    // -1..1: strength(positive) - strength(negative)
    float getAxis(const std::string& negative, const std::string& positive) const;
    // Wektor ruchu; długość ograniczona do 1.
    Vector2 getVector(const std::string& left, const std::string& right,
                      const std::string& up, const std::string& down) const;

    // Ile sekund akcja jest trzymana. W klatce puszczenia zwraca całkowity czas trzymania.
    float getActionHoldTime(const std::string& action) const;

    // "Zjada" akcję: do momentu puszczenia wszystkich jej wejść zwraca up/0.
    // Przydatne, gdy jeden przycisk ma kilka akcji, a tylko jedna ma zareagować.
    void consumeAction(const std::string& action);

    // --- Callbacki (wywoływane w update(), po przeliczeniu wszystkich akcji) ---
    InputMap& onActionPressed(const std::string& action, Callback cb);
    InputMap& onActionReleased(const std::string& action, Callback cb);

    // --- Ustawienia -------------------------------------------------------------
    // Który pad obsługuje ta mapa (ANY_GAMEPAD = dowolny podłączony).
    // Dla multiplayera: jedna InputMap na gracza, każda z innym indeksem.
    void setGamepad(int index) { gamepad_ = index; }
    int getGamepad() const { return gamepad_; }
    bool isGamepadConnected() const;

    void setDeadzone(float dz);
    float getDeadzone() const { return deadzone_; }

    // Wyłączona mapa raportuje wszystkie akcje jako puszczone.
    void setEnabled(bool enabled) { enabled_ = enabled; }
    bool isEnabled() const { return enabled_; }

    // Urządzenie, z którego ostatnio aktywowano jakąkolwiek akcję (np. do podpowiedzi w UI).
    InputDevice getLastDevice() const { return lastDevice_; }

    // --- Przemapowywanie --------------------------------------------------------
    // Zwraca pierwsze wejście wciśnięte w tej klatce (do ekranu "naciśnij przycisk").
    std::optional<Binding> pollAnyInput(float axisThreshold = 0.6f) const;

    // Zapis/odczyt w formacie tekstowym:  jump = key:32; pad:7
    std::string serialize() const;
    // Nadpisuje przypisania akcji występujących w tekście; pozostałe zostają bez zmian.
    bool deserialize(const std::string& text);
    bool saveToFile(const std::string& path) const;
    bool loadFromFile(const std::string& path);

private:
    struct ActionState {
        std::string name;
        std::vector<Binding> bindings;
        bool down = false;
        bool prevDown = false;
        bool consumed = false;
        float strength = 0.0f;
        float holdTime = 0.0f;
        std::vector<Callback> onPressed;
        std::vector<Callback> onReleased;
    };

    ActionState* find(const std::string& action);
    const ActionState* find(const std::string& action) const;
    ActionState& getOrCreate(const std::string& action);

    // Zwraca siłę 0..1; ustawia 'down' wg progu wiązania.
    float readBinding(const Binding& b, bool& down) const;
    float readAxis(int pad, const Binding& b) const;

    std::vector<ActionState> actions_;
    std::unordered_map<std::string, size_t> index_;
    int gamepad_ = ANY_GAMEPAD;
    float deadzone_ = 0.2f;
    bool enabled_ = true;
    InputDevice lastDevice_ = InputDevice::None;
    mutable std::unordered_set<std::string> warned_;
};

}  // namespace rgp
