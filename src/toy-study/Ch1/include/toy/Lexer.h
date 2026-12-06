//===- Lexer.h - Toy 语言的词法分析器 ----------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// 本文件实现 Toy 语言的简单词法分析器。
//
//===----------------------------------------------------------------------===//

#ifndef TOY_LEXER_H
#define TOY_LEXER_H

#include "llvm/ADT/StringRef.h"
#include "llvm/Support/raw_ostream.h"

#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace toy {

/// 文件中的位置结构定义。
struct Location {
  std::shared_ptr<std::string> file; ///< 文件名
  int line;                          ///< 行号
  int col;                           ///< 列号
};

// 词法分析器返回的 Token 列表。
enum Token : int {
  tok_semicolon = ';',
  tok_parenthese_open = '(',
  tok_parenthese_close = ')',
  tok_bracket_open = '{',
  tok_bracket_close = '}',
  tok_sbracket_open = '[',
  tok_sbracket_close = ']',

  tok_eof = -1,

  // 命令
  tok_return = -2,
  tok_var = -3,
  tok_def = -4,

  // 基本类型
  tok_identifier = -5,
  tok_number = -6,
};

/// Lexer 是一个抽象基类，提供 Parser 所需的所有功能。
/// 它逐个 token 地处理输入流，并在处理过程中跟踪文件位置以用于调试。
/// 它依赖于子类提供 `readNextLine()` 方法。子类
/// 可以从标准输入或内存映射文件中读取下一行。
class Lexer {
public:
  /// 为给定文件名创建词法分析器。文件名仅用于
  /// 调试目的（为 Token 附加位置信息）。
  Lexer(std::string filename)
      : lastLocation(
            {std::make_shared<std::string>(std::move(filename)), 0, 0}) {}
  virtual ~Lexer() = default;

   /// Token 及其关联信息的结构体
   struct TokenInfo {
     Token kind;
     Location location;
     std::string identifier;
     double value = 0;
   };

   /// 一次性解析所有 token 并存储到 allTokens 中
   void parseAllTokens() {
     allTokens.clear();
     resetState();
     getNextToken();
     while (curTok != tok_eof) {
       TokenInfo info;
       info.kind = curTok;
       info.location = lastLocation;
       if (curTok == tok_identifier)
         info.identifier = identifierStr;
       if (curTok == tok_number)
         info.value = numVal;
       allTokens.push_back(info);
       getNextToken();
     }
   }

   /// 打印 parseAllTokens 解析的结果（用于调试）。
   void dumpTokens() {
     for (const auto &tok : allTokens) {
       if (tok.kind == tok_identifier)
         llvm::outs() << "IDENTIFIER: " << tok.identifier << "\n";
       else if (tok.kind == tok_number)
         llvm::outs() << "NUMBER: " << tok.value << "\n";
       else if (tok.kind == tok_eof)
         llvm::outs() << "EOF\n";
       else if (tok.kind == tok_return)
         llvm::outs() << "RETURN\n";
       else if (tok.kind == tok_var)
         llvm::outs() << "VAR\n";
       else if (tok.kind == tok_def)
         llvm::outs() << "DEF\n";
       else
         llvm::outs() << "TOKEN: '" << (char)tok.kind << "'\n";
     }
   }

   /// 查看当前 token。
   Token getCurToken() { return curTok; }

   /// 移动到输入流中的下一个 token 并返回它。
   Token getNextToken() { return curTok = getTok(); }

   /// 移动到下一个 token，并断言当前 token 与期望值匹配。
   void consume(Token tok) {
     assert(tok == curTok && "consume: token 与期望值不匹配");
     getNextToken();
   }


  /// 返回当前标识符（前提：getCurToken() == tok_identifier）
  llvm::StringRef getId() {
    assert(curTok == tok_identifier);
    return identifierStr;
  }

  /// 返回当前数值（前提：getCurToken() == tok_number）
  double getValue() {
    assert(curTok == tok_number);
    return numVal;
  }

  /// 返回当前 token 起始位置。
  Location getLastLocation() { return lastLocation; }

  // 返回文件中的当前行号。
  int getLine() { return curLineNum; }

  // 返回文件中的当前列号。
  int getCol() { return curCol; }

private:
  /// 委托给派生类获取下一行。返回空字符串表示文件结束。
  /// 行始终以 "\n" 结尾。
  virtual llvm::StringRef readNextLine() = 0;

  /// 从输入流返回下一个字符。管理当前行的缓冲区，
  /// 并在需要时向派生类请求下一个行缓冲区。
  int getNextChar() {
    // 当前行缓冲区不应为空，除非是文件末尾。
    if (curLineBuffer.empty())
      return EOF;
    ++curCol;
    auto nextchar = curLineBuffer.front();
    curLineBuffer = curLineBuffer.drop_front();
    if (curLineBuffer.empty())
      curLineBuffer = readNextLine();
    if (nextchar == '\n') {
      ++curLineNum;
      curCol = 0;
    }
    return nextchar;
  }

  /// 从标准输入返回下一个 token。
  Token getTok() {
    // 跳过所有空白字符。
    while (isspace(lastChar))
      lastChar = Token(getNextChar());

    // 在读取 token 字符之前保存当前位置。
    lastLocation.line = curLineNum;
    lastLocation.col = curCol;

    // 标识符：[a-zA-Z][a-zA-Z0-9_]*
    if (isalpha(lastChar)) {
      identifierStr = (char)lastChar;
      while (isalnum((lastChar = Token(getNextChar()))) || lastChar == '_')
        identifierStr += (char)lastChar;

      if (identifierStr == "return")
        return tok_return;
      if (identifierStr == "def")
        return tok_def;
      if (identifierStr == "var")
        return tok_var;
      return tok_identifier;
    }

    // 数字：[0-9.]+
    if (isdigit(lastChar) || lastChar == '.') {
      std::string numStr;
      do {
        numStr += lastChar;
        lastChar = Token(getNextChar());
      } while (isdigit(lastChar) || lastChar == '.');

      numVal = strtod(numStr.c_str(), nullptr);
      return tok_number;
    }

    if (lastChar == '#') {
      // 注释，直到行尾。
      do {
        lastChar = Token(getNextChar());
      } while (lastChar != EOF && lastChar != '\n' && lastChar != '\r');

      if (lastChar != EOF)
        return getTok();
    }

    // 检查文件结束。不要吃掉 EOF 字符。
    if (lastChar == EOF)
      return tok_eof;

    // 否则，直接返回字符的 ASCII 值。
    Token thisChar = Token(lastChar);
    lastChar = Token(getNextChar());
    return thisChar;
  }

  /// 从输入流读取的最后一个 token。
  Token curTok = tok_eof;

  /// `curTok` 的位置。
  Location lastLocation;

  /// 如果当前 token 是标识符，该字符串包含其值。
  std::string identifierStr;

  /// 如果当前 token 是数值，该变量包含其值。
  double numVal = 0;

  /// getNextChar() 返回的最后一个值。我们需要保留它，因为我们总是
  /// 需要超前读取一个字符来决定何时结束一个 token，而且
  /// 读取后无法将其放回流中。
  Token lastChar = Token(' ');

   /// 跟踪输入流中的当前行号。
   int curLineNum = 0;

   /// 跟踪输入流中的当前列号。
   int curCol = 0;

   /// 派生类调用 `readNextLine()` 时提供的缓冲区。
   llvm::StringRef curLineBuffer = "\n";

private:
   /// parseAllTokens 解析出的所有 token。
   std::vector<TokenInfo> allTokens;

   // 辅助函数：重置 Lexer 状态，方便下次调用 parseAllTokens
   void resetState() {
     curTok = tok_eof;
     curLineNum = 0;
     curCol = 0;
     curLineBuffer = "\n";
     identifierStr.clear();
     numVal = 0;
   }
};


/// 在内存缓冲区上操作的具体词法分析器实现。
class LexerBuffer final : public Lexer {
public:
  LexerBuffer(const char *begin, const char *end, std::string filename)
      : Lexer(std::move(filename)), current(begin), end(end) {}

private:
  /// 逐行向 Lexer 提供数据，到达缓冲区末尾时返回空字符串。
  llvm::StringRef readNextLine() override {
    auto *begin = current;
    while (current <= end && *current && *current != '\n')
      ++current;
    if (current <= end && *current)
      ++current;
    llvm::StringRef result{begin, static_cast<size_t>(current - begin)};
    return result;
  }
  const char *current, *end;
};
} // namespace toy

#endif // TOY_LEXER_H
