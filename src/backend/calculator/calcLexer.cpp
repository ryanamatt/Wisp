// src/backend/calculator/calcLexer.cpp

#include "calcLexer.hpp"
#include "calcFunctions.hpp"
#include <cctype>
#include <charconv>
#include <string>

namespace wisp::calc {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kE = 2.71828182845904523536;

// Protects the recursive parser and evaluator from absurd input.
constexpr size_t kMaxTokens = 2000;

bool isDigit(char c) {
    return std::isdigit(static_cast<unsigned char>(c)) != 0;
}
bool isAlpha(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) != 0;
}
bool isSpace(char c) {
    return std::isspace(static_cast<unsigned char>(c)) != 0;
}
bool isNumberChar(char c) {
    return isDigit(c) || c == '.';
}

// One name the lexer can pull out of a run of letters.
struct Word {
    std::string_view name;
    TokenType type;
    int func;
    double value;
};

// Longest known word that starts at text[0], so "2pie" is pi then e.
// Returns false if nothing matches.
bool matchWord(std::string_view text, Word &out) {
    bool found = false;
    auto consider = [&](std::string_view name, TokenType type, int func, double value) {
        if (name.size() <= text.size() && text.substr(0, name.size()) == name &&
            (!found || name.size() > out.name.size())) {
            out = {name, type, func, value};
            found = true;
        }
    };

    consider("pi", TokenType::Number, -1, kPi);
    consider("e", TokenType::Number, -1, kE);
    consider("x", TokenType::X, -1, 0.0);
    consider("y", TokenType::Y, -1, 0.0);
    for (int i = 0; i < functionCount(); i++) consider(functionAt(i).name, TokenType::Func, i, 0.0);

    return found;
}

[[noreturn]] void fail(const char *message, int pos) {
    throw ParseError{message, pos};
}

// Maps a one character operator to its token type. Returns false if ch is not one.
bool singleCharType(char ch, TokenType &out) {
    switch (ch) {
        case '+': out = TokenType::Add; return true;
        case '-': out = TokenType::Sub; return true;
        case '*': out = TokenType::Mul; return true;
        case '/': out = TokenType::Div; return true;
        case '%': out = TokenType::Mod; return true;
        case '^': out = TokenType::Pow; return true;
        case '!': out = TokenType::Fact; return true;
        case '(': out = TokenType::LParen; return true;
        case ')': out = TokenType::RParen; return true;
        case '=': out = TokenType::Eq; return true;
        default: return false;
    }
}

class Lexer {
public:
    explicit Lexer(std::string_view source) : text(source) {
    }

    std::vector<Token> run() {
        while (i < text.size()) {
            char ch = text[i];

            if (isSpace(ch)) {
                i++;
                continue;
            }

            if (tokens.size() > kMaxTokens) fail("Expression is too long", static_cast<int>(i));

            if (isNumberChar(ch)) {
                lexNumber();
            } else if (isAlpha(ch)) {
                lexWord();
            } else {
                lexOperator(ch);
            }
        }
        return std::move(tokens);
    }

private:
    std::string_view text;
    std::vector<Token> tokens;
    size_t i = 0;

    void push(TokenType type, size_t pos) {
        Token t;
        t.type = type;
        t.pos = static_cast<int>(pos);
        tokens.push_back(t);
    }

    void lexNumber() {
        size_t start = i;
        int dots = 0;
        while (i < text.size() && isNumberChar(text[i])) {
            if (text[i] == '.' && ++dots > 1) fail("Multiple decimal points in number", static_cast<int>(i));
            i++;
        }
        if (text[i - 1] == '.' && i - start == 1) fail("Lone decimal point", static_cast<int>(start));
        if (text[i - 1] == '.') fail("Trailing decimal point", static_cast<int>(i) - 1);

        Token t;
        t.type = TokenType::Number;
        t.pos = static_cast<int>(start);
        std::from_chars(text.data() + start, text.data() + i, t.value);
        tokens.push_back(t);
    }

    // True if the text at index end is "10", which turns a trailing "log" into log10.
    [[nodiscard]] bool hasTenSuffix(size_t end) const {
        return end + 1 < text.size() && text[end] == '1' && text[end + 1] == '0';
    }

    // Lowercased run of letters starting at i. Sets runEnd to one past its last letter.
    std::string readLetters(size_t &runEnd) const {
        std::string run;
        runEnd = i;
        while (runEnd < text.size() && isAlpha(text[runEnd])) {
            run += static_cast<char>(std::tolower(static_cast<unsigned char>(text[runEnd])));
            runEnd++;
        }
        return run;
    }

    void lexWord() {
        size_t runEnd = 0;
        const std::string run = readLetters(runEnd);

        size_t offset = 0;
        while (offset < run.size()) {
            Word w;
            if (!matchWord(std::string_view(run).substr(offset), w)) {
                fail("Unknown function or identifier", static_cast<int>(i + offset));
            }

            Token t;
            t.type = w.type;
            t.func = w.func;
            t.value = w.value;
            t.pos = static_cast<int>(i + offset);
            offset += w.name.size();

            // Letters stop at digits, so "log10" arrives as "log" then "10"
            if (w.name == "log" && offset == run.size() && hasTenSuffix(runEnd)) {
                runEnd += 2;
                t.func = findFunction("log10");
            }

            tokens.push_back(t);
        }
        i = runEnd;
    }

    // Handles < <= > >=
    void lexComparison(char ch) {
        bool hasEq = i + 1 < text.size() && text[i + 1] == '=';
        TokenType type;
        if (ch == '<') {
            type = hasEq ? TokenType::Le : TokenType::Lt;
        } else {
            type = hasEq ? TokenType::Ge : TokenType::Gt;
        }
        push(type, i);
        i += hasEq ? 2 : 1;
    }

    void lexOperator(char ch) {
        if (ch == '<' || ch == '>') {
            lexComparison(ch);
            return;
        }

        TokenType type = TokenType::Number;
        if (!singleCharType(ch, type)) fail("Unknown character in expression", static_cast<int>(i));
        push(type, i);
        i++;
    }
};

} // namespace

std::vector<Token> tokenize(std::string_view text) {
    return Lexer(text).run();
}

} // namespace wisp::calc
