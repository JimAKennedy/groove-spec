// SPDX-License-Identifier: Apache-2.0
#include "json.h"

#include <set>
#include <utility>

namespace groovespec::json {

std::string pointerToken(std::string_view key) {
  std::string out;
  for (char c : key) {
    if (c == '~') out += "~0";
    else if (c == '/') out += "~1";
    else out += c;
  }
  return out;
}

namespace {

class Parser {
 public:
  explicit Parser(std::string_view text) : text_(text) {}

  std::variant<Value, ParseError> run() {
    // Syntax first: text that is not JSON is reported as such, before any value
    // rule. The syntax pass does not recurse.
    checkValues_ = false;
    if (!syntaxPass()) return std::move(error_);
    pos_ = 0;
    line_ = col_ = 1;
    checkValues_ = true;
    Value v;
    skipWs();
    if (!parseValue(v, 0)) return std::move(error_);
    return v;
  }

 private:
  std::string_view text_;
  std::size_t pos_ = 0, line_ = 1, col_ = 1;
  std::vector<std::string> path_;
  ParseError error_;
  bool checkValues_ = true;  // false in the syntax pass: value rules are not applied

  bool atEnd() const { return pos_ >= text_.size(); }
  unsigned char peek() const { return static_cast<unsigned char>(text_[pos_]); }

  void advance() {
    unsigned char c = peek();
    ++pos_;
    if (c == '\n') {
      ++line_;
      col_ = 1;
    } else if ((c & 0xC0) != 0x80) {
      ++col_;
    }
  }

  // Not JSON: no pointer, at the current position.
  bool syntax(const char* reason) {
    error_ = ParseError{std::nullopt, line_, col_, reason};
    return false;
  }
  bool syntaxAt(std::size_t line, std::size_t col, const char* reason) {
    error_ = ParseError{std::nullopt, line, col, reason};
    return false;
  }
  std::string pointer(const std::string* extra = nullptr) const {
    std::string p;
    for (const auto& t : path_) p += "/" + t;
    if (extra) p += "/" + *extra;
    return p;
  }
  bool located(std::size_t line, std::size_t col, std::string ptr, const char* reason) {
    error_ = ParseError{std::move(ptr), line, col, reason};
    return false;
  }

  void skipWs() {
    while (!atEnd()) {
      unsigned char c = peek();
      if (c == ' ' || c == '\t' || c == '\n' || c == '\r') advance();
      else break;
    }
  }

  // Reads a string key, the colon after it, and leaves the position at the value.
  bool syntaxKey() {
    skipWs();
    if (atEnd()) return syntax("the text ends inside an object");
    if (peek() != '"') return syntax("a string key is expected");
    std::string key;
    if (!parseString(key)) return false;
    skipWs();
    if (atEnd()) return syntax("the text ends inside an object");
    if (peek() != ':') return syntax("a colon is expected after a key");
    advance();
    return true;
  }

  // Checks that the whole text is JSON, without recursion and without keeping
  // the values. Containers are tracked on an explicit stack.
  bool syntaxPass() {
    std::vector<char> stack;
    bool wantValue = true;
    Value scratch;
    for (;;) {
      if (wantValue) {
        skipWs();
        if (atEnd()) return syntax("the text ends where a value is expected");
        unsigned char c = peek();
        if (c == '[') {
          advance();
          skipWs();
          if (!atEnd() && peek() == ']') {
            advance();
            wantValue = false;
          } else {
            stack.push_back('[');
          }
        } else if (c == '{') {
          advance();
          skipWs();
          if (!atEnd() && peek() == '}') {
            advance();
            wantValue = false;
          } else {
            stack.push_back('{');
            if (!syntaxKey()) return false;
          }
        } else {
          scratch = Value{};
          if (c == '"') {
            if (!parseString(scratch.text)) return false;
          } else if (c == 't') {
            if (!parseLiteral("true", scratch, true)) return false;
          } else if (c == 'f') {
            if (!parseLiteral("false", scratch, false)) return false;
          } else if (c == 'n') {
            if (!parseLiteral("null", scratch, false)) return false;
          } else if (c == '-' || isDigit(c)) {
            if (!parseNumber(scratch)) return false;
          } else {
            return syntax("not the start of a JSON value");
          }
          wantValue = false;
        }
        continue;
      }
      skipWs();
      if (stack.empty()) {
        if (!atEnd()) return syntax("unexpected text after the JSON value");
        return true;
      }
      if (atEnd()) return syntax("the text ends inside an array or object");
      const char top = stack.back();
      const unsigned char c = peek();
      if (c == ',') {
        advance();
        wantValue = true;
        if (top == '{' && !syntaxKey()) return false;
      } else if ((top == '[' && c == ']') || (top == '{' && c == '}')) {
        advance();
        stack.pop_back();
      } else {
        return syntax(top == '[' ? "a comma or a closing bracket is expected"
                                 : "a comma or a closing brace is expected");
      }
    }
  }

  bool parseValue(Value& v, std::size_t depth) {
    if (atEnd()) return syntax("the text ends where a value is expected");
    v.line = line_;
    v.column = col_;
    v.offset = pos_;
    unsigned char c = peek();
    switch (c) {
      case '{': return parseObject(v, depth + 1);
      case '[': return parseArray(v, depth + 1);
      case '"':
        v.type = Value::Type::String;
        return parseString(v.text);
      case 't': return parseLiteral("true", v, true);
      case 'f': return parseLiteral("false", v, false);
      case 'n': return parseLiteral("null", v, false);
      default:
        if (c == '-' || (c >= '0' && c <= '9')) return parseNumber(v);
        return syntax("not the start of a JSON value");
    }
  }

  bool parseLiteral(const char* word, Value& v, bool truth) {
    for (const char* p = word; *p; ++p) {
      if (atEnd()) return syntax("the text ends inside a literal");
      if (peek() != static_cast<unsigned char>(*p)) return syntax("not a JSON literal");
      advance();
    }
    if (word[0] == 'n') {
      v.type = Value::Type::Null;
    } else {
      v.type = Value::Type::Bool;
      v.boolean = truth;
    }
    return true;
  }

  static bool isDigit(unsigned char c) { return c >= '0' && c <= '9'; }

  bool parseNumber(Value& v) {
    const std::size_t startLine = line_, startCol = col_, start = pos_;
    bool negative = false;
    if (peek() == '-') {
      negative = true;
      advance();
    }
    if (atEnd()) return syntax("the text ends inside a number");
    if (!isDigit(peek())) return syntax("a digit is expected");
    std::uint64_t mag = 0;
    bool overflow = false;
    const std::uint64_t limit = negative ? (std::uint64_t{1} << 63) : (std::uint64_t{1} << 63) - 1;
    auto accumulate = [&](unsigned d) {
      if (mag > (limit - d) / 10) overflow = true;
      else mag = mag * 10 + d;
    };
    if (peek() == '0') {
      advance();
    } else {
      while (!atEnd() && isDigit(peek())) {
        accumulate(peek() - '0');
        advance();
      }
    }
    bool integral = true;
    if (!atEnd() && peek() == '.') {
      integral = false;
      advance();
      if (atEnd()) return syntax("the text ends inside a number");
      if (!isDigit(peek())) return syntax("a digit is expected after the decimal point");
      while (!atEnd() && isDigit(peek())) advance();
    }
    if (!atEnd() && (peek() == 'e' || peek() == 'E')) {
      integral = false;
      advance();
      if (!atEnd() && (peek() == '+' || peek() == '-')) advance();
      if (atEnd()) return syntax("the text ends inside a number");
      if (!isDigit(peek())) return syntax("a digit is expected in the exponent");
      while (!atEnd() && isDigit(peek())) advance();
    }
    if (!integral) {
      v.type = Value::Type::Number;
      v.text = std::string(text_.substr(start, pos_ - start));
      return true;
    }
    if (overflow && checkValues_) {
      return located(startLine, startCol, pointer(), "the integer does not fit in 64 bits");
    }
    v.type = Value::Type::Integer;
    if (overflow) {
      v.integer = 0;  // syntax pass only
    } else if (negative) {
      v.integer = mag == (std::uint64_t{1} << 63) ? INT64_MIN
                                                  : -static_cast<std::int64_t>(mag);
    } else {
      v.integer = static_cast<std::int64_t>(mag);
    }
    return true;
  }

  static int hexValue(unsigned char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
  }

  // Reads four hex digits after "\u"; the position is just past the 'u'.
  bool readHex4(std::uint32_t& out) {
    out = 0;
    for (int i = 0; i < 4; ++i) {
      if (atEnd()) return syntax("the text ends inside a \\u escape");
      int h = hexValue(peek());
      if (h < 0) return syntax("a hexadecimal digit is expected in a \\u escape");
      out = out * 16 + static_cast<std::uint32_t>(h);
      advance();
    }
    return true;
  }

  static void appendUtf8(std::string& s, std::uint32_t cp) {
    if (cp < 0x80) {
      s += static_cast<char>(cp);
    } else if (cp < 0x800) {
      s += static_cast<char>(0xC0 | (cp >> 6));
      s += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
      s += static_cast<char>(0xE0 | (cp >> 12));
      s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
      s += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
      s += static_cast<char>(0xF0 | (cp >> 18));
      s += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
      s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
      s += static_cast<char>(0x80 | (cp & 0x3F));
    }
  }

  // Validates and copies one UTF-8 sequence starting at a byte >= 0x80. A fault
  // is reported at the first byte that cannot continue the sequence (one column
  // per byte read), or one past the end when the text stops inside it.
  bool copyUtf8(std::string& out) {
    unsigned char b0 = peek();
    std::size_t n;
    unsigned char lo = 0x80, hi = 0xBF;  // the range of the second byte
    if (b0 >= 0xC2 && b0 <= 0xDF) n = 2;
    else if (b0 >= 0xE0 && b0 <= 0xEF) {
      n = 3;
      if (b0 == 0xE0) lo = 0xA0;
      if (b0 == 0xED) hi = 0x9F;
    } else if (b0 >= 0xF0 && b0 <= 0xF4) {
      n = 4;
      if (b0 == 0xF0) lo = 0x90;
      if (b0 == 0xF4) hi = 0x8F;
    } else {
      return syntax("invalid UTF-8");
    }
    for (std::size_t i = 1; i < n; ++i) {
      bool bad = pos_ + i >= text_.size();
      if (!bad) {
        unsigned char b = static_cast<unsigned char>(text_[pos_ + i]);
        bad = i == 1 ? (b < lo || b > hi) : (b & 0xC0) != 0x80;
      }
      if (bad) return syntaxAt(line_, col_ + i, "invalid UTF-8");
    }
    out.append(text_.substr(pos_, n));
    advance();  // one code point: one column
    pos_ += n - 1;
    return true;
  }

  // At the opening quote.
  bool parseString(std::string& out) {
    out.clear();
    advance();
    for (;;) {
      if (atEnd()) return syntax("the text ends inside a string");
      unsigned char c = peek();
      if (c == '"') {
        advance();
        return true;
      }
      if (c < 0x20) return syntax("a control character must be escaped in a string");
      if (c >= 0x80) {
        if (!copyUtf8(out)) return false;
        continue;
      }
      if (c != '\\') {
        out += static_cast<char>(c);
        advance();
        continue;
      }
      const std::size_t escLine = line_, escCol = col_;
      advance();
      if (atEnd()) return syntax("the text ends inside an escape");
      unsigned char e = peek();
      switch (e) {
        case '"': out += '"'; advance(); break;
        case '\\': out += '\\'; advance(); break;
        case '/': out += '/'; advance(); break;
        case 'b': out += '\b'; advance(); break;
        case 'f': out += '\f'; advance(); break;
        case 'n': out += '\n'; advance(); break;
        case 'r': out += '\r'; advance(); break;
        case 't': out += '\t'; advance(); break;
        case 'u': {
          advance();
          std::uint32_t cp;
          if (!readHex4(cp)) return false;
          if (cp >= 0xDC00 && cp <= 0xDFFF) {
            return syntaxAt(escLine, escCol, "a low surrogate escape without a high one");
          }
          if (cp >= 0xD800 && cp <= 0xDBFF) {
            bool paired = false;
            // The pairing is judged once the escape after it is complete: text
            // that ends first, at or just after a backslash, ends too soon.
            if (pos_ >= text_.size()) {
              return syntax("the text ends after a high surrogate escape");
            }
            if (text_[pos_] == '\\' && pos_ + 1 >= text_.size()) {
              advance();
              return syntax("the text ends inside an escape");
            }
            if (text_[pos_] == '\\' && std::string_view("\"\\/bfnrtu").find(text_[pos_ + 1]) == std::string_view::npos) {
              // Not an escape at all: the fault is the character after the backslash.
              advance();
              return syntax("not a JSON escape");
            }
            if (pos_ + 1 < text_.size() && text_[pos_] == '\\' && text_[pos_ + 1] == 'u') {
              advance();
              advance();
              std::uint32_t lo;
              if (!readHex4(lo)) return false;
              if (lo < 0xDC00 || lo > 0xDFFF) {
                return syntaxAt(escLine, escCol, "a high surrogate escape without a low one");
              }
              cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
              paired = true;
            }
            if (!paired) {
              return syntaxAt(escLine, escCol, "a high surrogate escape without a low one");
            }
          }
          appendUtf8(out, cp);
          break;
        }
        default: return syntax("not a JSON escape");
      }
    }
  }

  bool parseArray(Value& v, std::size_t depth) {
    if (depth > kMaxDepth) {
      return located(line_, col_, pointer(), "arrays and objects nest too deeply");
    }
    v.type = Value::Type::Array;
    advance();
    skipWs();
    if (!atEnd() && peek() == ']') {
      advance();
      return true;
    }
    for (std::size_t i = 0;; ++i) {
      skipWs();
      v.items.emplace_back();
      path_.push_back(std::to_string(i));
      bool ok = parseValue(v.items.back(), depth);
      path_.pop_back();
      if (!ok) return false;
      skipWs();
      if (atEnd()) return syntax("the text ends inside an array");
      if (peek() == ',') {
        advance();
        continue;
      }
      if (peek() == ']') {
        advance();
        return true;
      }
      return syntax("a comma or a closing bracket is expected");
    }
  }

  bool parseObject(Value& v, std::size_t depth) {
    if (depth > kMaxDepth) {
      return located(line_, col_, pointer(), "arrays and objects nest too deeply");
    }
    v.type = Value::Type::Object;
    advance();
    skipWs();
    if (!atEnd() && peek() == '}') {
      advance();
      return true;
    }
    std::set<std::string> seen;
    for (;;) {
      skipWs();
      if (atEnd()) return syntax("the text ends inside an object");
      if (peek() != '"') return syntax("a string key is expected");
      std::string key;
      if (!parseString(key)) return false;
      skipWs();
      if (atEnd()) return syntax("the text ends inside an object");
      if (peek() != ':') return syntax("a colon is expected after a key");
      advance();
      skipWs();
      if (atEnd()) return syntax("the text ends where a value is expected");
      std::string token = pointerToken(key);
      if (checkValues_ && !seen.insert(key).second) {
        return located(line_, col_, pointer(&token), "the key appears twice in one object");
      }
      v.members.emplace_back();
      v.members.back().key = key;
      path_.push_back(token);
      bool ok = parseValue(v.members.back().value, depth);
      path_.pop_back();
      if (!ok) return false;
      skipWs();
      if (atEnd()) return syntax("the text ends inside an object");
      if (peek() == ',') {
        advance();
        continue;
      }
      if (peek() == '}') {
        advance();
        return true;
      }
      return syntax("a comma or a closing brace is expected");
    }
  }
};

}  // namespace

std::variant<Value, ParseError> parse(std::string_view text) { return Parser(text).run(); }

}  // namespace groovespec::json
