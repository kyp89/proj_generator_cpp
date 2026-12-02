#include "RayLibGamePadLib.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace rgp {

namespace {

std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    size_t b = s.find_first_not_of(ws);
    if (b == std::string::npos) return {};
    size_t e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string part;
    std::istringstream ss(s);
    while (std::getline(ss, part, sep)) out.push_back(part);
    return out;
}

bool isTriggerAxis(int axis) {
    return axis == GAMEPAD_AXIS_LEFT_TRIGGER || axis == GAMEPAD_AXIS_RIGHT_TRIGGER;
}

std::string keyName(int key) {
    if ((key >= KEY_A && key <= KEY_Z) || (key >= KEY_ZERO && key <= KEY_NINE)) {
        return std::string(1, static_cast<char>(key));
    }
    if (key >= KEY_F1 && key <= KEY_F12) return "F" + std::to_string(key - KEY_F1 + 1);
    if (key >= KEY_KP_0 && key <= KEY_KP_9) return "Num " + std::to_string(key - KEY_KP_0);
    switch (key) {
        case KEY_SPACE: return "Space";
        case KEY_ENTER: return "Enter";
        case KEY_ESCAPE: return "Escape";
        case KEY_TAB: return "Tab";
        case KEY_BACKSPACE: return "Backspace";
        case KEY_UP: return "Up";
        case KEY_DOWN: return "Down";
        case KEY_LEFT: return "Left";
        case KEY_RIGHT: return "Right";
        case KEY_LEFT_SHIFT: return "Left Shift";
        case KEY_RIGHT_SHIFT: return "Right Shift";
        case KEY_LEFT_CONTROL: return "Left Ctrl";
        case KEY_RIGHT_CONTROL: return "Right Ctrl";
        case KEY_LEFT_ALT: return "Left Alt";
        case KEY_RIGHT_ALT: return "Right Alt";
        case KEY_INSERT: return "Insert";
        case KEY_DELETE: return "Delete";
        case KEY_HOME: return "Home";
        case KEY_END: return "End";
        case KEY_PAGE_UP: return "Page Up";
        case KEY_PAGE_DOWN: return "Page Down";
        case KEY_COMMA: return ",";
        case KEY_PERIOD: return ".";
        case KEY_SLASH: return "/";
        case KEY_SEMICOLON: return ";";
        case KEY_APOSTROPHE: return "'";
        case KEY_MINUS: return "-";
        case KEY_EQUAL: return "=";
        case KEY_LEFT_BRACKET: return "[";
        case KEY_RIGHT_BRACKET: return "]";
        case KEY_BACKSLASH: return "\\";
        case KEY_GRAVE: return "`";
        default: return "Key " + std::to_string(key);
    }
}

std::string mouseButtonName(int b) {
    switch (b) {
        case MOUSE_BUTTON_LEFT: return "Mouse Left";
        case MOUSE_BUTTON_RIGHT: return "Mouse Right";
        case MOUSE_BUTTON_MIDDLE: return "Mouse Middle";
        case MOUSE_BUTTON_SIDE: return "Mouse Side";
        case MOUSE_BUTTON_EXTRA: return "Mouse Extra";
        case MOUSE_BUTTON_FORWARD: return "Mouse Forward";
        case MOUSE_BUTTON_BACK: return "Mouse Back";
        default: return "Mouse " + std::to_string(b);
    }
}

std::string padButtonName(int b) {
    switch (b) {
        case GAMEPAD_BUTTON_LEFT_FACE_UP: return "D-Pad Up";
        case GAMEPAD_BUTTON_LEFT_FACE_RIGHT: return "D-Pad Right";
        case GAMEPAD_BUTTON_LEFT_FACE_DOWN: return "D-Pad Down";
        case GAMEPAD_BUTTON_LEFT_FACE_LEFT: return "D-Pad Left";
        case GAMEPAD_BUTTON_RIGHT_FACE_UP: return "Face Up (Y / Triangle)";
        case GAMEPAD_BUTTON_RIGHT_FACE_RIGHT: return "Face Right (B / Circle)";
        case GAMEPAD_BUTTON_RIGHT_FACE_DOWN: return "Face Down (A / Cross)";
        case GAMEPAD_BUTTON_RIGHT_FACE_LEFT: return "Face Left (X / Square)";
        case GAMEPAD_BUTTON_LEFT_TRIGGER_1: return "LB / L1";
        case GAMEPAD_BUTTON_LEFT_TRIGGER_2: return "LT / L2";
        case GAMEPAD_BUTTON_RIGHT_TRIGGER_1: return "RB / R1";
        case GAMEPAD_BUTTON_RIGHT_TRIGGER_2: return "RT / R2";
        case GAMEPAD_BUTTON_MIDDLE_LEFT: return "Select / Back";
        case GAMEPAD_BUTTON_MIDDLE: return "Home";
        case GAMEPAD_BUTTON_MIDDLE_RIGHT: return "Start";
        case GAMEPAD_BUTTON_LEFT_THUMB: return "Left Stick Press";
        case GAMEPAD_BUTTON_RIGHT_THUMB: return "Right Stick Press";
        default: return "Pad Button " + std::to_string(b);
    }
}

std::string padAxisName(int axis, AxisDir dir) {
    const char* sign = dir == AxisDir::Positive ? "+" : "-";
    switch (axis) {
        case GAMEPAD_AXIS_LEFT_X: return std::string("Left Stick X") + sign;
        case GAMEPAD_AXIS_LEFT_Y: return std::string("Left Stick Y") + sign;
        case GAMEPAD_AXIS_RIGHT_X: return std::string("Right Stick X") + sign;
        case GAMEPAD_AXIS_RIGHT_Y: return std::string("Right Stick Y") + sign;
        case GAMEPAD_AXIS_LEFT_TRIGGER: return "Left Trigger";
        case GAMEPAD_AXIS_RIGHT_TRIGGER: return "Right Trigger";
        default: return "Axis " + std::to_string(axis) + sign;
    }
}

}  // namespace

// ============================================================================
// Binding
// ============================================================================

Binding Binding::key(int key) { return {InputSource::Key, key}; }
Binding Binding::mouseButton(int button) { return {InputSource::MouseButton, button}; }
Binding Binding::mouseWheel(AxisDir dir) { return {InputSource::MouseWheel, 0, dir}; }
Binding Binding::gamepadButton(int button) { return {InputSource::GamepadButton, button}; }
Binding Binding::gamepadAxis(int axis, AxisDir dir, float threshold) {
    return {InputSource::GamepadAxis, axis, dir, threshold};
}

bool Binding::operator==(const Binding& o) const {
    if (source != o.source) return false;
    switch (source) {
        case InputSource::MouseWheel: return dir == o.dir;
        case InputSource::GamepadAxis: return code == o.code && dir == o.dir;  // próg nie różnicuje wiązania
        default: return code == o.code;
    }
}

std::string Binding::toString() const {
    const char* sign = dir == AxisDir::Positive ? "+" : "-";
    switch (source) {
        case InputSource::Key: return "key:" + std::to_string(code);
        case InputSource::MouseButton: return "mouse:" + std::to_string(code);
        case InputSource::MouseWheel: return std::string("wheel:") + sign;
        case InputSource::GamepadButton: return "pad:" + std::to_string(code);
        case InputSource::GamepadAxis: {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "axis:%d:%s:%.2f", code, sign, threshold);
            return buf;
        }
    }
    return {};
}

std::optional<Binding> Binding::fromString(const std::string& str) {
    std::vector<std::string> p = split(trim(str), ':');
    if (p.size() < 2) return std::nullopt;
    for (auto& s : p) s = trim(s);

    auto parseDir = [](const std::string& s) -> std::optional<AxisDir> {
        if (s == "+") return AxisDir::Positive;
        if (s == "-") return AxisDir::Negative;
        return std::nullopt;
    };

    try {
        const std::string& type = p[0];
        if (type == "key") return key(std::stoi(p[1]));
        if (type == "mouse") return mouseButton(std::stoi(p[1]));
        if (type == "pad") return gamepadButton(std::stoi(p[1]));
        if (type == "wheel") {
            auto d = parseDir(p[1]);
            if (!d) return std::nullopt;
            return mouseWheel(*d);
        }
        if (type == "axis" && p.size() >= 3) {
            auto d = parseDir(p[2]);
            if (!d) return std::nullopt;
            float th = p.size() >= 4 ? std::stof(p[3]) : 0.5f;
            return gamepadAxis(std::stoi(p[1]), *d, th);
        }
    } catch (...) {
        return std::nullopt;
    }
    return std::nullopt;
}

std::string Binding::describe() const {
    switch (source) {
        case InputSource::Key: return keyName(code);
        case InputSource::MouseButton: return mouseButtonName(code);
        case InputSource::MouseWheel: return dir == AxisDir::Positive ? "Wheel Up" : "Wheel Down";
        case InputSource::GamepadButton: return padButtonName(code);
        case InputSource::GamepadAxis: return padAxisName(code, dir);
    }
    return {};
}

InputDevice Binding::device() const {
    switch (source) {
        case InputSource::GamepadButton:
        case InputSource::GamepadAxis: return InputDevice::Gamepad;
        default: return InputDevice::KeyboardMouse;
    }
}

// ============================================================================
// InputMap - przypisania
// ============================================================================

InputMap::ActionState* InputMap::find(const std::string& action) {
    auto it = index_.find(action);
    return it == index_.end() ? nullptr : &actions_[it->second];
}

const InputMap::ActionState* InputMap::find(const std::string& action) const {
    auto it = index_.find(action);
    if (it != index_.end()) return &actions_[it->second];
    if (warned_.insert(action).second) {
        TraceLog(LOG_WARNING, "RGP: unknown action '%s'", action.c_str());
    }
    return nullptr;
}

InputMap::ActionState& InputMap::getOrCreate(const std::string& action) {
    if (ActionState* a = find(action)) return *a;
    index_[action] = actions_.size();
    actions_.push_back(ActionState{});
    actions_.back().name = action;
    return actions_.back();
}

InputMap& InputMap::addAction(const std::string& action) {
    getOrCreate(action);
    return *this;
}

InputMap& InputMap::bind(const std::string& action, const Binding& binding) {
    ActionState& a = getOrCreate(action);
    auto it = std::find(a.bindings.begin(), a.bindings.end(), binding);
    if (it == a.bindings.end()) {
        a.bindings.push_back(binding);
    } else {
        *it = binding;  // np. aktualizacja progu osi
    }
    return *this;
}

InputMap& InputMap::bindKey(const std::string& action, int key) {
    return bind(action, Binding::key(key));
}
InputMap& InputMap::bindMouseButton(const std::string& action, int button) {
    return bind(action, Binding::mouseButton(button));
}
InputMap& InputMap::bindMouseWheel(const std::string& action, AxisDir dir) {
    return bind(action, Binding::mouseWheel(dir));
}
InputMap& InputMap::bindGamepadButton(const std::string& action, int button) {
    return bind(action, Binding::gamepadButton(button));
}
InputMap& InputMap::bindGamepadAxis(const std::string& action, int axis, AxisDir dir, float threshold) {
    return bind(action, Binding::gamepadAxis(axis, dir, threshold));
}

bool InputMap::unbind(const std::string& action, const Binding& binding) {
    ActionState* a = find(action);
    if (!a) return false;
    auto it = std::find(a->bindings.begin(), a->bindings.end(), binding);
    if (it == a->bindings.end()) return false;
    a->bindings.erase(it);
    return true;
}

int InputMap::unbindEverywhere(const Binding& binding) {
    int count = 0;
    for (auto& a : actions_) {
        auto it = std::find(a.bindings.begin(), a.bindings.end(), binding);
        if (it != a.bindings.end()) {
            a.bindings.erase(it);
            ++count;
        }
    }
    return count;
}

void InputMap::clearBindings(const std::string& action) {
    if (ActionState* a = find(action)) a->bindings.clear();
}

bool InputMap::removeAction(const std::string& action) {
    auto it = index_.find(action);
    if (it == index_.end()) return false;
    actions_.erase(actions_.begin() + static_cast<std::ptrdiff_t>(it->second));
    index_.clear();
    for (size_t i = 0; i < actions_.size(); ++i) index_[actions_[i].name] = i;
    return true;
}

void InputMap::clear() {
    actions_.clear();
    index_.clear();
}

bool InputMap::hasAction(const std::string& action) const {
    return index_.count(action) != 0;
}

std::vector<std::string> InputMap::getActions() const {
    std::vector<std::string> out;
    out.reserve(actions_.size());
    for (const auto& a : actions_) out.push_back(a.name);
    return out;
}

const std::vector<Binding>& InputMap::getBindings(const std::string& action) const {
    static const std::vector<Binding> empty;
    const ActionState* a = find(action);
    return a ? a->bindings : empty;
}

std::vector<std::string> InputMap::getActionsForBinding(const Binding& binding) const {
    std::vector<std::string> out;
    for (const auto& a : actions_) {
        if (std::find(a.bindings.begin(), a.bindings.end(), binding) != a.bindings.end()) {
            out.push_back(a.name);
        }
    }
    return out;
}

// ============================================================================
// InputMap - odczyt urządzeń
// ============================================================================

void InputMap::setDeadzone(float dz) {
    deadzone_ = std::clamp(dz, 0.0f, 0.95f);
}

bool InputMap::isGamepadConnected() const {
    if (gamepad_ != ANY_GAMEPAD) return IsGamepadAvailable(gamepad_);
    for (int i = 0; i < MAX_PADS; ++i) {
        if (IsGamepadAvailable(i)) return true;
    }
    return false;
}

float InputMap::readAxis(int pad, const Binding& b) const {
    float v = GetGamepadAxisMovement(pad, b.code);
    if (isTriggerAxis(b.code)) v = (v + 1.0f) * 0.5f;  // spust: -1..1 -> 0..1
    v *= static_cast<float>(b.dir);
    if (v <= deadzone_) return 0.0f;
    return std::min(1.0f, (v - deadzone_) / (1.0f - deadzone_));
}

float InputMap::readBinding(const Binding& b, bool& down) const {
    down = false;
    switch (b.source) {
        case InputSource::Key:
            down = IsKeyDown(b.code);
            return down ? 1.0f : 0.0f;

        case InputSource::MouseButton:
            down = IsMouseButtonDown(b.code);
            return down ? 1.0f : 0.0f;

        case InputSource::MouseWheel:
            down = GetMouseWheelMove() * static_cast<float>(b.dir) > 0.0f;
            return down ? 1.0f : 0.0f;

        case InputSource::GamepadButton:
        case InputSource::GamepadAxis: {
            int first = gamepad_ == ANY_GAMEPAD ? 0 : gamepad_;
            int last = gamepad_ == ANY_GAMEPAD ? MAX_PADS - 1 : gamepad_;
            float best = 0.0f;
            for (int pad = first; pad <= last; ++pad) {
                if (!IsGamepadAvailable(pad)) continue;
                if (b.source == InputSource::GamepadButton) {
                    if (IsGamepadButtonDown(pad, b.code)) {
                        down = true;
                        return 1.0f;
                    }
                } else {
                    float s = readAxis(pad, b);
                    best = std::max(best, s);
                    if (s > 0.0f && s >= b.threshold) down = true;
                }
            }
            return best;
        }
    }
    return 0.0f;
}

// ============================================================================
// InputMap - aktualizacja i zapytania
// ============================================================================

void InputMap::update(float dt) {
    if (dt < 0.0f) dt = GetFrameTime();

    for (auto& a : actions_) {
        a.prevDown = a.down;
        bool physicalDown = false;
        float strength = 0.0f;

        if (enabled_) {
            for (const auto& b : a.bindings) {
                bool d = false;
                float s = readBinding(b, d);
                if (d) {
                    physicalDown = true;
                    lastDevice_ = b.device();
                }
                strength = std::max(strength, s);
            }
        }

        if (a.consumed) {
            if (!physicalDown) a.consumed = false;
            physicalDown = false;
            strength = 0.0f;
        }

        a.down = physicalDown;
        a.strength = strength;

        if (a.down && !a.prevDown) {
            a.holdTime = 0.0f;
        } else if (a.down) {
            a.holdTime += dt;
        }
    }

    // Callbacki po przeliczeniu wszystkich akcji, żeby mogły czytać spójny stan.
    // Iteracja po indeksie - callback może dodać nową akcję.
    for (size_t i = 0; i < actions_.size(); ++i) {
        if (actions_[i].down && !actions_[i].prevDown) {
            auto cbs = actions_[i].onPressed;
            for (auto& cb : cbs) cb();
        } else if (!actions_[i].down && actions_[i].prevDown) {
            auto cbs = actions_[i].onReleased;
            for (auto& cb : cbs) cb();
        }
    }
}

bool InputMap::isActionDown(const std::string& action) const {
    const ActionState* a = find(action);
    return a && a->down;
}

bool InputMap::isActionUp(const std::string& action) const {
    return !isActionDown(action);
}

bool InputMap::isActionJustPressed(const std::string& action) const {
    const ActionState* a = find(action);
    return a && a->down && !a->prevDown;
}

bool InputMap::isActionJustReleased(const std::string& action) const {
    const ActionState* a = find(action);
    return a && !a->down && a->prevDown && !a->consumed;
}

float InputMap::getActionStrength(const std::string& action) const {
    const ActionState* a = find(action);
    return a ? a->strength : 0.0f;
}

float InputMap::getAxis(const std::string& negative, const std::string& positive) const {
    return getActionStrength(positive) - getActionStrength(negative);
}

Vector2 InputMap::getVector(const std::string& left, const std::string& right,
                            const std::string& up, const std::string& down) const {
    Vector2 v{getAxis(left, right), getAxis(up, down)};
    float len = std::sqrt(v.x * v.x + v.y * v.y);
    if (len > 1.0f) {
        v.x /= len;
        v.y /= len;
    }
    return v;
}

float InputMap::getActionHoldTime(const std::string& action) const {
    const ActionState* a = find(action);
    if (!a) return 0.0f;
    bool justReleased = !a->down && a->prevDown;
    return (a->down || justReleased) ? a->holdTime : 0.0f;
}

void InputMap::consumeAction(const std::string& action) {
    ActionState* a = find(action);
    if (!a || !a->down) return;
    a->consumed = true;
    a->down = false;
    a->prevDown = false;  // brak "just released" po zjedzeniu
    a->strength = 0.0f;
}

InputMap& InputMap::onActionPressed(const std::string& action, Callback cb) {
    getOrCreate(action).onPressed.push_back(std::move(cb));
    return *this;
}

InputMap& InputMap::onActionReleased(const std::string& action, Callback cb) {
    getOrCreate(action).onReleased.push_back(std::move(cb));
    return *this;
}

// ============================================================================
// InputMap - przemapowywanie i zapis
// ============================================================================

std::optional<Binding> InputMap::pollAnyInput(float axisThreshold) const {
    for (int k = KEY_SPACE; k <= KEY_KB_MENU; ++k) {
        if (IsKeyPressed(k)) return Binding::key(k);
    }
    for (int m = MOUSE_BUTTON_LEFT; m <= MOUSE_BUTTON_BACK; ++m) {
        if (IsMouseButtonPressed(m)) return Binding::mouseButton(m);
    }
    float wheel = GetMouseWheelMove();
    if (wheel > 0.0f) return Binding::mouseWheel(AxisDir::Positive);
    if (wheel < 0.0f) return Binding::mouseWheel(AxisDir::Negative);

    int first = gamepad_ == ANY_GAMEPAD ? 0 : gamepad_;
    int last = gamepad_ == ANY_GAMEPAD ? MAX_PADS - 1 : gamepad_;
    for (int pad = first; pad <= last; ++pad) {
        if (!IsGamepadAvailable(pad)) continue;
        for (int b = GAMEPAD_BUTTON_LEFT_FACE_UP; b <= GAMEPAD_BUTTON_RIGHT_THUMB; ++b) {
            if (IsGamepadButtonPressed(pad, b)) return Binding::gamepadButton(b);
        }
        int axes = std::min(GetGamepadAxisCount(pad), GAMEPAD_AXIS_RIGHT_TRIGGER + 1);
        for (int ax = 0; ax < axes; ++ax) {
            float v = GetGamepadAxisMovement(pad, ax);
            if (isTriggerAxis(ax)) {
                if ((v + 1.0f) * 0.5f >= axisThreshold) return Binding::gamepadAxis(ax, AxisDir::Positive);
            } else if (std::fabs(v) >= axisThreshold) {
                return Binding::gamepadAxis(ax, v > 0.0f ? AxisDir::Positive : AxisDir::Negative);
            }
        }
    }
    return std::nullopt;
}

std::string InputMap::serialize() const {
    std::ostringstream out;
    for (const auto& a : actions_) {
        out << a.name << " =";
        for (size_t i = 0; i < a.bindings.size(); ++i) {
            out << (i ? "; " : " ") << a.bindings[i].toString();
        }
        out << '\n';
    }
    return out.str();
}

bool InputMap::deserialize(const std::string& text) {
    bool ok = true;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        size_t eq = line.find('=');
        if (eq == std::string::npos) {
            ok = false;
            continue;
        }
        std::string name = trim(line.substr(0, eq));
        if (name.empty()) {
            ok = false;
            continue;
        }

        ActionState& a = getOrCreate(name);
        a.bindings.clear();
        for (const auto& part : split(line.substr(eq + 1), ';')) {
            if (trim(part).empty()) continue;
            if (auto b = Binding::fromString(part)) {
                bind(name, *b);
            } else {
                TraceLog(LOG_WARNING, "RGP: bad binding '%s' for action '%s'", part.c_str(), name.c_str());
                ok = false;
            }
        }
    }
    return ok;
}

bool InputMap::saveToFile(const std::string& path) const {
    std::ofstream f(path);
    if (!f) return false;
    f << "# RayLibGamePadLib bindings\n" << serialize();
    return static_cast<bool>(f);
}

bool InputMap::loadFromFile(const std::string& path) {
    std::ifstream f(path);
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    return deserialize(ss.str());
}

}  // namespace rgp
