#pragma once

#include "Ast.hpp"
#include "Lexer.hpp"
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

class ParseError : public std::runtime_error {
public:
    SourceLocation loc;
    ParseError(SourceLocation location, const std::string& msg)
        : std::runtime_error(msg), loc(location) {}
};

class Parser
{
public:
    Parser(Lexer &Lexer);

    std::unique_ptr<Program> parse();

private:
    Lexer &lexer;
    Token token;

    // Declaraciones y estructura de programa
    std::unique_ptr<FunctionDecl> functionDecl();
    std::vector<std::unique_ptr<Param>> params();
    std::unique_ptr<Param> param();
    TypeKind parseType(bool allowVoid);
    std::unique_ptr<Block> block();

    // Sentencias (devuelven StmtPtr)
    StmtPtr statement();
    StmtPtr varDecl();
    StmtPtr ifStmt();
    StmtPtr whileStmt();
    StmtPtr forStmt();
    StmtPtr forInit();
    StmtPtr forUpdate();
    StmtPtr returnStmt();
    StmtPtr printStmt();
    StmtPtr readStmt();
    StmtPtr identStmt(); // Desambigua Assign (x = ...) vs CallStmt (f(...);)

    // Expresiones por precedencia (devuelven ExprPtr)
    ExprPtr expr();
    ExprPtr logicalOr();
    ExprPtr logicalAnd();
    ExprPtr equality();
    ExprPtr relational();
    ExprPtr additive();
    ExprPtr multiplicative();
    ExprPtr unary();
    ExprPtr primary();
    std::vector<ExprPtr> args();
    
    // Helpers de lookahead y consumo
    void nextToken();
    Token expect(TokenId expected, const std::string& errormsg);
    ParseError error(const std::string& msg) const;

    bool isFirstType() const;
    bool isFirstStatement() const;
    bool isFirstExpression() const;
};