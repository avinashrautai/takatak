#pragma once
#include <string>
#include <vector>

namespace taktak {
// The host inserts committed text, and replaces (never appends to) its
// previous preedit with this value. All text is Unicode scalar values.
struct Update {
    std::u32string committed;
    std::u32string preedit;
    bool handled = true;
};
enum class Mode { Marathi, English };
enum class Digits { Marathi, Western };
class Engine {
public:
    // Physical US ANSI key identities represented by their unshifted/shifted
    // ASCII symbols; a TSF adapter must resolve hardware keys, not WM_CHAR.
    // Non-printable keys other than space, LF and tab are not consumed.
    Update feed(char key);
    // Distinct numeric keypad path: digits and ASCII arithmetic operators.
    // The host handles Num Lock-off navigation keys.
    Update feed_numpad(char key);
    Update backspace();
    Update commit();
    Update cancel();
    Update set_mode(Mode value);
    void set_digits(Digits value) noexcept { digits_ = value; }
    Mode mode() const noexcept { return mode_; }
    std::u32string preedit() const;
private:
    struct State {
        std::u32string base, vowel, marks;
        bool prefix_i = false;
        bool reph = false;
        bool independent = false;
        // Legacy Remington completion marker for झ / त्र; the first k
        // can be a visible आ until a following key disambiguates it.
        bool legacy_base = false;
        bool legacy_k = false;
        bool half_completed = false;
        bool empty() const noexcept;
        bool dead() const noexcept;
        std::u32string render() const;
    };
    State state_;
    std::vector<State> undo_;
    Mode mode_ = Mode::Marathi;
    Digits digits_ = Digits::Marathi;
    void flush(std::u32string& out);
    void remember();
};
std::string utf8(const std::u32string& input);
}

