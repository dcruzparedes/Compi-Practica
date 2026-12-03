#pragma once

#include <istream>

struct SourceLocation
{
    std::size_t line = 1;
    std::size_t column = 1;
};

enum class TokenId
{
    Unknown,
    EndOfFile,

    // Literales e identificadores
    Identifier,
    DecimalConstant, // Números enteros (int)

    // Palabras clave (Keywords)
    KeywordFunc,
    KeywordInt,
    KeywordBool,
    KeywordVoid,
    KeywordTrue,
    KeywordFalse,
    KeywordIf,
    KeywordElse,
    KeywordWhile,
    KeywordFor,
    KeywordReturn,
    KeywordPrint,
    KeywordRead,

    // Delimitadores
    OpenParenthesis,  // (
    CloseParenthesis, // )
    OpenCurly,        // {
    CloseCurly,       // }
    Semicolon,        // ;
    Comma,            // ,

    // Operadores
    Assign,         // =
    OpAdd,          // +
    OpSub,          // -
    OpMul,          // *
    OpDiv,          // /
    OpLess,         // <
    OpLessEqual,    // <=
    OpGreater,      // >
    OpGreaterEqual, // >=
    OpEqual,        // ==
    OpNotEqual,     // !=
    OpAnd,          // &&
    OpOr,           // ||
    OpNot,          // !
    OpMod,          // %
};

struct Token
{
    TokenId tokenId;
    std::string text;
    SourceLocation loc;

    Token(TokenId tid, std::string txt, SourceLocation location = {}) : tokenId(tid), text(std::move(txt)), loc(location)
    {
    }
};

class Lexer
{
public:
    Lexer(std::istream &in) : input(in)
    {
        nextChar();
    }

    Token nextToken();
    static const char *tokenToString(TokenId tid);

private:
    void nextChar()
    {
        ch = input.get();
        if (ch == '\n')
        {
            ++line;
            column = 0;
        }
        else if (ch != EOF)
        {
            ++column;
        }
    }

    std::istream &input;
    int ch = 0;
    std::size_t line = 1;
    std::size_t column = 0;
};