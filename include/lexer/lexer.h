#pragma once

#include <assert.h>
#include <lexer/tokentype.h>

#include <algorithm>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct Location {
  size_t offset = 0;
};

struct Span {
  Location start;
  Location end;
  Span() = default;
  Span(const Span &) = default;
  Span(Location s, Location e) : start{s}, end{e} {}
  static Span merge(Span a, Span b) { return Span(a.start, b.end); }
};

struct Token {
  TokenType type;
  std::string value;
  Span span;

  Token(TokenType t, std::string v, Location s, Location e)
      : type(t), value(std::move(v)), span(s, e) {}
};

class SourceManager {
  struct File {
    std::string source;
    std::string name;
    size_t base;
    std::vector<size_t> lineOffsets;
  };
  std::vector<File> files;
  std::string dialect = "english";

  const File &fileAt(Location loc) const {
    auto it = std::upper_bound(
        files.begin(), files.end(), loc.offset,
        [](size_t offset, const File &file) { return offset < file.base; });
    return *(it - 1);
  }

public:
  explicit SourceManager(std::string src,
                         std::string sourceName = "swa_source") {
    addFile(std::move(src), std::move(sourceName));
  }

  size_t addFile(std::string src, std::string sourceName) {
    size_t base =
        files.empty() ? 0 : files.back().base + files.back().source.size() + 1;
    File file{std::move(src), std::move(sourceName), base, {0}};
    for (size_t i = 0; i < file.source.size(); ++i) {
      if (file.source[i] == '\n') {
        file.lineOffsets.push_back(i + 1);
      }
    }
    files.push_back(std::move(file));
    return base;
  }

  void setDialect(std::string name) { dialect = std::move(name); }
  const std::string &getDialect() const { return dialect; }

  struct LineCol {
    size_t line;
    size_t col;
  };

  LineCol getLineCol(Location loc) const {
    const File &file = fileAt(loc);
    size_t offset = loc.offset - file.base;
    auto it = std::upper_bound(file.lineOffsets.begin(), file.lineOffsets.end(),
                               offset);
    size_t lineIdx = std::distance(file.lineOffsets.begin(), it) - 1;
    size_t colIdx = offset - file.lineOffsets[lineIdx] + 1;
    return {lineIdx + 1, colIdx};
  }

  const std::string &getName(Location loc = {}) const {
    return fileAt(loc).name;
  }

  std::string getText(Span span) const {
    const File &file = fileAt(span.start);
    return file.source.substr(span.start.offset - file.base,
                              span.end.offset - span.start.offset);
  }

  std::string getLineSnippet(size_t lineNum, Location loc = {}) const {
    const File &file = fileAt(loc);
    if (lineNum == 0 || lineNum > file.lineOffsets.size())
      return "";
    size_t start = file.lineOffsets[lineNum - 1];
    size_t end = (lineNum < file.lineOffsets.size())
                     ? file.lineOffsets[lineNum] - 1
                     : file.source.size();
    return file.source.substr(start, end - start);
  }
};

class Lexer {
  std::string src;
  std::unordered_map<std::string, TokenType> keywords;
  size_t pos = 0;
  int currentLine;
  int currentColumn;

  char peek();
  char get();
  Token readByte();

public:
  Lexer(std::string s, std::unordered_map<std::string, TokenType> k)
      : src(s), pos(0), keywords(k) {}
  std::vector<Token> tokenize();
};
