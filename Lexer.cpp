#include <iostream>
#include "Lexer.hpp"

namespace
{

    TokenId keywordOrIdent(const std::string &text)
    {
        if (text == "func")
            return TokenId::KeywordFunc;
        if (text == "int")
            return TokenId::KeywordInt;
        if (text == "bool")
            return TokenId::KeywordBool;
        if (text == "void")
            return TokenId::KeywordVoid;
        if (text == "true")
            return TokenId::KeywordTrue;
        if (text == "false")
            return TokenId::KeywordFalse;
        if (text == "if")
            return TokenId::KeywordIf;
        if (text == "else")
            return TokenId::KeywordElse;
        if (text == "while")
            return TokenId::KeywordWhile;
        if (text == "for")
            return TokenId::KeywordFor;
        if (text == "return")
            return TokenId::KeywordReturn;
        if (text == "print")
            return TokenId::KeywordPrint;
        if (text == "read")
            return TokenId::KeywordRead;
        return TokenId::Identifier;
    }

} // namespace

Token Lexer::nextToken()
{
    while (true)
    {
        // 1. Saltar espacios en blanco y saltos de línea
        while (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n')
        {
            nextChar();
        }

        // 2. Guardar la ubicación exacta donde empieza el token
        SourceLocation startLoc{line, column};

        if (ch == EOF)
        {
            return {TokenId::EndOfFile, "<<EOF>>", startLoc};
        }

        // 3. Identificadores y palabras clave
        if (std::isalpha(static_cast<unsigned char>(ch)) || ch == '_')
        {
            std::string text;
            while (std::isalnum(static_cast<unsigned char>(ch)) || ch == '_')
            {
                text += static_cast<char>(ch);
                nextChar();
            }
            return {keywordOrIdent(text), text, startLoc};
        }

        // 4. Literales enteros decimales
        if (std::isdigit(static_cast<unsigned char>(ch)))
        {
            std::string text;
            while (std::isdigit(static_cast<unsigned char>(ch)))
            {
                text += static_cast<char>(ch);
                nextChar();
            }
            return {TokenId::DecimalConstant, text, startLoc};
        }

        // 5. Operadores y delimitadores (con maximal munch)
        char c = static_cast<char>(ch);
        nextChar();

        switch (c)
        {
        case '(':
            return {TokenId::OpenParenthesis, "(", startLoc};
        case ')':
            return {TokenId::CloseParenthesis, ")", startLoc};
        case '{':
            return {TokenId::OpenCurly, "{", startLoc};
        case '}':
            return {TokenId::CloseCurly, "}", startLoc};
        case ';':
            return {TokenId::Semicolon, ";", startLoc};
        case ',':
            return {TokenId::Comma, ",", startLoc};
        case '+':
            return {TokenId::OpAdd, "+", startLoc};
        case '-':
            return {TokenId::OpSub, "-", startLoc};
        case '*':
            return {TokenId::OpMul, "*", startLoc};
        case '%':
            return {TokenId::OpMod, "%", startLoc};

        case '/':
            if (ch == '/')
            {
                // Comentario de línea: ignorar hasta '\n' o EOF y repetir el bucle
                while (ch != '\n' && ch != EOF)
                {
                    nextChar();
                }
                continue;
            }
            return {TokenId::OpDiv, "/", startLoc};

        case '=':
            if (ch == '=')
            {
                nextChar();
                return {TokenId::OpEqual, "==", startLoc};
            }
            return {TokenId::Assign, "=", startLoc};

        case '!':
            if (ch == '=')
            {
                nextChar();
                return {TokenId::OpNotEqual, "!=", startLoc};
            }
            return {TokenId::OpNot, "!", startLoc};

        case '<':
            if (ch == '=')
            {
                nextChar();
                return {TokenId::OpLessEqual, "<=", startLoc};
            }
            return {TokenId::OpLess, "<", startLoc};

        case '>':
            if (ch == '=')
            {
                nextChar();
                return {TokenId::OpGreaterEqual, ">=", startLoc};
            }
            return {TokenId::OpGreater, ">", startLoc};

        case '&':
            if (ch == '&')
            {
                nextChar();
                return {TokenId::OpAnd, "&&", startLoc};
            }
            return {TokenId::Unknown, "&", startLoc};

        case '|':
            if (ch == '|')
            {
                nextChar();
                return {TokenId::OpOr, "||", startLoc};
            }
            return {TokenId::Unknown, "|", startLoc};

        default:
            return {TokenId::Unknown, std::string(1, c), startLoc};
        }
    }
}

const char *Lexer::tokenToString(TokenId tid)
{
    switch (tid)
    {
    case TokenId::Unknown:
        return "Unknown";
    case TokenId::EndOfFile:
        return "EndOfFile";
    case TokenId::Identifier:
        return "Identifier";
    case TokenId::DecimalConstant:
        return "DecimalConstant";
    case TokenId::KeywordFunc:
        return "KeywordFunc";
    case TokenId::KeywordInt:
        return "KeywordInt";
    case TokenId::KeywordBool:
        return "KeywordBool";
    case TokenId::KeywordVoid:
        return "KeywordVoid";
    case TokenId::KeywordTrue:
        return "KeywordTrue";
    case TokenId::KeywordFalse:
        return "KeywordFalse";
    case TokenId::KeywordIf:
        return "KeywordIf";
    case TokenId::KeywordElse:
        return "KeywordElse";
    case TokenId::KeywordWhile:
        return "KeywordWhile";
    case TokenId::KeywordFor:
        return "KeywordFor";
    case TokenId::KeywordReturn:
        return "KeywordReturn";
    case TokenId::KeywordPrint:
        return "KeywordPrint";
    case TokenId::KeywordRead:
        return "KeywordRead";
    case TokenId::OpenParenthesis:
        return "(";
    case TokenId::CloseParenthesis:
        return ")";
    case TokenId::OpenCurly:
        return "{";
    case TokenId::CloseCurly:
        return "}";
    case TokenId::Semicolon:
        return ";";
    case TokenId::Comma:
        return ",";
    case TokenId::Assign:
        return "=";
    case TokenId::OpAdd:
        return "+";
    case TokenId::OpSub:
        return "-";
    case TokenId::OpMul:
        return "*";
    case TokenId::OpDiv:
        return "/";
    case TokenId::OpLess:
        return "<";
    case TokenId::OpLessEqual:
        return "<=";
    case TokenId::OpGreater:
        return ">";
    case TokenId::OpGreaterEqual:
        return ">=";
    case TokenId::OpEqual:
        return "==";
    case TokenId::OpNotEqual:
        return "!=";
    case TokenId::OpAnd:
        return "&&";
    case TokenId::OpOr:
        return "||";
    case TokenId::OpNot:
        return "!";
    case TokenId::OpMod:
        return "%";
    }
    return "NotDefined";
}