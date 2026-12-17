#include "engine.hpp"
#include "layout.hpp"
#include <array>
#include <string_view>
#include <stdexcept>

namespace taktak {
using namespace layout;
namespace {
constexpr char32_t virama = U'्';
constexpr std::size_t max_composition_keys = 64;
}

bool Engine::State::empty() const noexcept {
    return base.empty() && vowel.empty() && marks.empty() && !prefix_i && !reph;
}
bool Engine::State::dead() const noexcept { return !base.empty() && base.back() == virama; }
std::u32string Engine::State::render() const {
    std::u32string out;
    if (reph) out += U"र्";
    out += base;
    // A pretyped i must follow the consonant cluster in logical Unicode order.
    // If a composition is incomplete, keep the typed mark, not hidden data.
    if (prefix_i) out += U"ि";
    out += vowel;
    out += marks;
    return out;
}
std::u32string Engine::preedit() const { return state_.render(); }
void Engine::flush(std::u32string& out) {
    out += state_.render(); state_ = {}; undo_.clear();
}
void Engine::remember() { undo_.push_back(state_); }
Update Engine::commit() { Update out; flush(out.committed); return out; }
Update Engine::cancel() { state_ = {}; undo_.clear(); return {}; }
Update Engine::set_mode(Mode value) { auto out = commit(); mode_ = value; return out; }
Update Engine::backspace() {
    if (undo_.empty()) return {{},preedit(),false};
    state_ = std::move(undo_.back()); undo_.pop_back();
    return {{},preedit(),true};
}
Update Engine::feed_numpad(char key) {
    if (key >= '0' && key <= '9') return feed(key);
    if (key == '.' || key == '/' || key == '*' || key == '+' || key == '-') {
        auto out = commit(); out.committed.push_back(static_cast<unsigned char>(key)); return out;
    }
    return {{},preedit(),false};
}
Update Engine::feed(char key) {
    const unsigned char u = static_cast<unsigned char>(key);
    if (!(u >= 32 && u <= 126) && key != '\n' && key != '\t') return {{},preedit(),false};
    Update out;
    if (undo_.size() >= max_composition_keys) flush(out.committed);
    const auto finish = [&]() { out.preedit = preedit(); return out; };
    const auto literal = [&](std::u32string_view text) { flush(out.committed); out.committed += text; };
    if (mode_ == Mode::English) { flush(out.committed); out.committed.push_back(u); return finish(); }
    if (key >= '0' && key <= '9') {
        flush(out.committed);
        out.committed.push_back(digits_ == Digits::Marathi ? U'०' + key - '0' : static_cast<char32_t>(u));
        return finish();
    }
    if (auto value = lookup(punctuation,key); !value.empty()) { literal(value); return finish(); }
    if (key == ' ' || key == '\n' || key == '\t') { flush(out.committed); out.committed.push_back(u); return finish(); }
    if (auto value = lookup(consonants,key); !value.empty()) {
        if (!(state_.dead() && state_.vowel.empty() && state_.marks.empty()) && !(state_.base.empty() && state_.vowel.empty() && state_.marks.empty())) flush(out.committed);
        remember(); state_.base += value; state_.independent = false; state_.legacy_base = key == '>' || key == '='; state_.legacy_k = false; state_.half_completed = false; return finish();
    }
    if (auto value = lookup(independent,key); !value.empty()) {
        flush(out.committed); remember(); state_.base = value; state_.independent = true; return finish();
    }
    if (key == 'f') {
        // i is typed before its syllable, including an arbitrary conjunct.
        flush(out.committed); remember(); state_.prefix_i = true; return finish();
    }
    if (key == 'Z') {
        if (state_.independent && state_.base == U"इ" && state_.marks.empty()) { remember(); state_.base = U"ई"; }
        else if (!state_.base.empty() && !state_.independent && !state_.reph) {
            remember();
            if (state_.legacy_k && state_.vowel == U"ा") state_.vowel.clear();
            state_.legacy_k = false; state_.reph = true;
        }
        else { flush(out.committed); remember(); state_.base = U"र्"; }
        return finish();
    }
    if (key == 'z') {
        if (!state_.base.empty() && !state_.independent && state_.vowel.empty() && state_.marks.empty()) {
            remember(); if (!state_.dead()) state_.base += virama; state_.base += U'र'; state_.legacy_base = false; state_.legacy_k = false;
        } else { flush(out.committed); remember(); state_.base = U"्र"; }
        return finish();
    }
    if (key == '~') {
        // New explicit sequence a~ produces visarga (previous Shift+5 is colon).
        if (state_.marks == U"ं") { remember(); state_.marks = U"ः"; }
        else if (state_.dead() && state_.vowel.empty() && state_.marks.empty()) { return finish(); }
        else if (!state_.base.empty() && !state_.independent && !state_.dead() && state_.vowel.empty() && !state_.prefix_i && state_.marks.empty()) { remember(); state_.base += virama; }
        else { flush(out.committed); remember(); state_.base = U"्"; }
        return finish();
    }
    if (key == 'a') {
        if (state_.marks == U"ं") { remember(); state_.marks = U"ँ"; }
        else if (state_.marks.empty()) { remember(); state_.marks = U"ं"; state_.legacy_k = false; }
        else { flush(out.committed); remember(); state_.marks = U"ं"; }
        return finish();
    }
    if (key == '+') {
        // Rare nasal on an explicit two-key sequence, freeing Shift+Backslash
        // for ध्य without requiring AltGr. Works inside conjuncts too.
        if (!state_.base.empty() && !state_.independent && state_.base.back() == U'ङ' && state_.marks.empty() && state_.vowel.empty()) {
            remember(); state_.base.back() = U'ञ'; return finish();
        }
        if (!state_.base.empty() && !state_.independent && state_.base.back() != U'़' && state_.marks.empty() && state_.vowel.empty()) {
            remember(); state_.base.insert(state_.base.end() - (state_.dead() ? 1 : 0), U'़');
        } else { flush(out.committed); remember(); state_.base = U"़"; }
        return finish();
    }
    if (auto value = lookup(dependent,key); !value.empty()) {
        if (state_.independent && state_.marks.empty()) {
            const auto old = state_.base;
            char32_t combined = 0;
            if (old == U"अ" && key == 'k') combined = U'आ';
            else if (old == U"अ" && key == 'W') combined = U'ॲ';
            else if (old == U"आ" && key == 'W') combined = U'ऑ';
            else if (old == U"आ" && key == 's') combined = U'ओ';
            else if (old == U"आ" && key == 'S') combined = U'औ';
            else if (old == U"ए" && (key == 'S' || key == 's')) combined = U'ऐ';
            else if (old == U"उ" && (key == 'w' || key == 'q')) combined = U'ऊ';
            if (combined) { remember(); state_.base = combined; return finish(); }
        }
        if (state_.legacy_base && state_.marks.empty() && !state_.independent && !state_.dead()) {
            if (state_.prefix_i && key == 'k' && state_.vowel.empty()) {
                remember(); state_.legacy_k = true; return finish();
            }
            if (!state_.prefix_i && state_.vowel.empty() && key == 'k') {
                remember(); state_.vowel = value; state_.legacy_k = true; return finish();
            }
            if (state_.legacy_k && state_.vowel == U"ा") {
                remember(); state_.legacy_k = false;
                // A second k confirms आ; another vowel makes the first k a
                // legacy completion key, as in =ks (त्रे), =kks (त्रो).
                if (key != 'k') state_.vowel = value;
                return finish();
            }
        }
        if (state_.half_completed && state_.vowel == U"ा" && key == 'h' && state_.marks.empty() && !state_.prefix_i) {
            remember(); state_.vowel = value; return finish();
        }
        if (!state_.independent && state_.dead() && state_.vowel.empty() && state_.marks.empty()) {
            // Typewriter half-letter + vowel resolves the trailing virama.
            // The traditional 'k' completes the consonant without a matra.
            if (key == 'k' || !state_.prefix_i) {
                remember(); state_.base.pop_back(); state_.half_completed = key == 'k';
                if (key != 'k') state_.vowel = value;
                return finish();
            }
        }
        if (!state_.independent && !state_.base.empty() && !state_.dead() && !state_.prefix_i && state_.marks.empty()) {
            if (state_.vowel.empty()) { remember(); state_.vowel = value; return finish(); }
            if (state_.vowel == U"ा" && (key == 's' || key == 'S' || key == 'W')) {
                remember(); state_.vowel = key == 's' ? U"ो" : key == 'S' ? U"ौ" : U"ॉ"; return finish();
            }
        }
        // Invalid/unattached input remains visible instead of being dropped.
        flush(out.committed); remember(); state_.vowel = value; return finish();
    }
    // All printable ANSI key identities are covered; pass through if extended.
    flush(out.committed); out.committed.push_back(u); return finish();
}

std::string utf8(const std::u32string& input) {
    std::string out;
    for (char32_t c : input) {
        if (c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff)) throw std::invalid_argument("Invalid Unicode scalar");
        if (c <= 0x7f) out.push_back(static_cast<char>(c));
        else if (c <= 0x7ff) { out.push_back(static_cast<char>(0xc0 | (c >> 6))); out.push_back(static_cast<char>(0x80 | (c & 63))); }
        else if (c <= 0xffff) { out.push_back(static_cast<char>(0xe0 | (c >> 12))); out.push_back(static_cast<char>(0x80 | ((c >> 6) & 63))); out.push_back(static_cast<char>(0x80 | (c & 63))); }
        else { out.push_back(static_cast<char>(0xf0 | (c >> 18))); out.push_back(static_cast<char>(0x80 | ((c >> 12) & 63))); out.push_back(static_cast<char>(0x80 | ((c >> 6) & 63))); out.push_back(static_cast<char>(0x80 | (c & 63))); }
    }
    return out;
}
}

