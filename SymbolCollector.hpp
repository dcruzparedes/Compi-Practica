#pragma once
#include "Visitor.hpp"
#include "SymbolTable.hpp"
#include <iostream>

class SymbolCollector final : public Visitor<void>
{
public:
    explicit SymbolCollector(SymbolTable &symbols) : symbols_(symbols) {}
    bool hasErrors() { return hasErrors_; }

private:
    SymbolTable &symbols_;
    bool hasErrors_ = false;

    void error(SourceLocation loc, const std::string &msg)
    {
        std::cerr << loc.line << ":" << loc.column << ": error: " << msg << '\n';
        hasErrors_ = true;
    }

    void visitVarDecl(const VarDecl &d) override
    {
        if (!symbols_.declare(d.name, d.type, d.loc()))
        {
            error(d.loc(), "Redeclaracion de la variable '" + d.name + "' (S02)");
        }
    }

    void visitProgram(const Program &p) override
    {
        for (const auto &item : p.items)
            visit(*item);
    }

    void visitBlock(const Block &b) override
    {
        for (const auto &stmt : b.stmts)
            visit(*stmt);
    }

    void visitFunctionDecl(const FunctionDecl &f) override
    {
        visit(*f.body);
    }

    void visitIf(const If &s) override
    {
        visit(*s.thenBlock);
        if (s.elseBranch)
            visit(*s.elseBranch);
    }

    void visitWhile(const While &w) override
    {
        visit(*w.body);
    }

    void visitFor(const For &w) override
    {
        if (w.init)
            visit(*w.init);
        visit(*w.body);
    }

    // El resto de nodos no declaran variables, así que no hacen nada:
    void visitIntLiteral(const IntLiteral &) override {}
    void visitFloatLiteral(const FloatLiteral &) override {}
    void visitBoolLiteral(const BoolLiteral &) override {}
    void visitIdentExpr(const IdentExpr &) override {}
    void visitUnaryExpr(const UnaryExpr &) override {}
    void visitBinaryExpr(const BinaryExpr &) override {}
    void visitCallExpr(const CallExpr &) override {}
    void visitAssign(const Assign &) override {}
    void visitCallStmt(const CallStmt &) override {}
    void visitPrint(const Print &) override {}
    void visitRead(const Read &) override {}
    void visitReturn(const Return &) override {}
    void visitParam(const Param &) override {}
};