#pragma once

#include "Visitor.hpp"
#include <ostream>
#include <string>

class AstPrinter final : public Visitor<void>
{
public:
    explicit AstPrinter(std::ostream &out) : os(out) {}

    void print(const Node &root)
    {
        indent = 0;
        visit(root);
    }

private:
    std::ostream &os;
    int indent = 0;

    void pad() const
    {
        os << std::string(static_cast<std::size_t>(indent), ' ');
    }

    static const char *typeToString(TypeKind t)
    {
        switch (t)
        {
        case TypeKind::Int:
            return "int";
        case TypeKind::Bool:
            return "bool";
        case TypeKind::Void:
            return "void";
        }
        return "?";
    }

    static const char *unaryToString(UnaryOp op)
    {
        return (op == UnaryOp::Neg) ? "-" : "!";
    }

    static const char *binaryToString(BinaryOp op)
    {
        switch (op)
        {
        case BinaryOp::Add:
            return "+";
        case BinaryOp::Sub:
            return "-";
        case BinaryOp::Mul:
            return "*";
        case BinaryOp::Div:
            return "/";
        case BinaryOp::Mod:
            return "%";
        case BinaryOp::Lt:
            return "<";
        case BinaryOp::Le:
            return "<=";
        case BinaryOp::Gt:
            return ">";
        case BinaryOp::Ge:
            return ">=";
        case BinaryOp::Eq:
            return "==";
        case BinaryOp::Ne:
            return "!=";
        case BinaryOp::And:
            return "&&";
        case BinaryOp::Or:
            return "||";
        }
        return "?";
    }

    // --- Expresiones ---
    void visitIntLiteral(const IntLiteral &e) override
    {
        pad();
        os << "Int " << e.value << '\n';
    }

    void visitBoolLiteral(const BoolLiteral &e) override
    {
        pad();
        os << "Bool " << (e.value ? "true" : "false") << '\n';
    }

    void visitIdentExpr(const IdentExpr &e) override
    {
        pad();
        os << "Ident " << e.name << '\n';
    }

    void visitUnaryExpr(const UnaryExpr &e) override
    {
        pad();
        os << "Unary " << unaryToString(e.op) << '\n';
        indent += 2;
        visit(*e.operand);
        indent -= 2;
    }

    void visitBinaryExpr(const BinaryExpr &e) override
    {
        pad();
        os << "Binary " << binaryToString(e.op) << '\n';
        indent += 2;
        visit(*e.left);
        visit(*e.right);
        indent -= 2;
    }

    void visitCallExpr(const CallExpr &e) override
    {
        pad();
        os << "Call " << e.callee << '\n';
        indent += 2;
        for (const auto &arg : e.args)
        {
            visit(*arg);
        }
        indent -= 2;
    }

    // --- Sentencias ---
    void visitVarDecl(const VarDecl &s) override
    {
        pad();
        os << "VarDecl " << typeToString(s.type) << ' ' << s.name << '\n';
        if (s.init)
        {
            indent += 2;
            visit(*s.init);
            indent -= 2;
        }
    }

    void visitAssign(const Assign &s) override
    {
        pad();
        os << "Assign " << s.name << '\n';
        indent += 2;
        visit(*s.value);
        indent -= 2;
    }

    void visitCallStmt(const CallStmt &s) override
    {
        pad();
        os << "CallStmt\n";
        indent += 2;
        visit(*s.call);
        indent -= 2;
    }

    void visitPrint(const Print &s) override
    {
        pad();
        os << "Print\n";
        indent += 2;
        visit(*s.expr);
        indent -= 2;
    }

    void visitRead(const Read &s) override
    {
        pad();
        os << "Read " << s.name << '\n';
    }

    void visitIf(const If &s) override
    {
        pad();
        os << "If\n";
        indent += 2;
        pad();
        os << "[cond]\n";
        indent += 2;
        visit(*s.cond);
        indent -= 2;

        pad();
        os << "[then]\n";
        indent += 2;
        visit(*s.thenBlock);
        indent -= 2;

        if (s.elseBranch)
        {
            pad();
            os << "[else]\n";
            indent += 2;
            visit(*s.elseBranch);
            indent -= 2;
        }
        indent -= 2;
    }

    void visitWhile(const While &s) override
    {
        pad();
        os << "While\n";
        indent += 2;
        visit(*s.cond);
        visit(*s.body);
        indent -= 2;
    }

    void visitFor(const For &s) override
    {
        pad();
        os << "For\n";
        indent += 2;
        pad();
        os << "[init] " << (s.init ? "" : "null\n");
        if (s.init)
        {
            indent += 2;
            visit(*s.init);
            indent -= 2;
        }

        pad();
        os << "[cond] " << (s.cond ? "" : "null\n");
        if (s.cond)
        {
            indent += 2;
            visit(*s.cond);
            indent -= 2;
        }

        pad();
        os << "[update] " << (s.update ? "" : "null\n");
        if (s.update)
        {
            indent += 2;
            visit(*s.update);
            indent -= 2;
        }

        pad();
        os << "[body]\n";
        indent += 2;
        visit(*s.body);
        indent -= 2;
        indent -= 2;
    }

    void visitReturn(const Return &s) override
    {
        pad();
        os << "Return\n";
        if (s.value)
        {
            indent += 2;
            visit(*s.value);
            indent -= 2;
        }
    }

    void visitBlock(const Block &b) override
    {
        pad();
        os << "Block\n";
        indent += 2;
        for (const auto &stmt : b.stmts)
        {
            visit(*stmt);
        }
        indent -= 2;
    }

    // --- Declaraciones y Programa ---
    void visitParam(const Param &p) override
    {
        pad();
        os << "Param " << typeToString(p.type) << ' ' << p.name << '\n';
    }

    void visitFunctionDecl(const FunctionDecl &f) override
    {
        pad();
        os << "FunctionDecl " << typeToString(f.returnType) << ' ' << f.name << '\n';
        indent += 2;
        for (const auto &p : f.params)
        {
            visit(*p);
        }
        visit(*f.body);
        indent -= 2;
    }

    void visitProgram(const Program &p) override
    {
        pad();
        os << "Program\n";
        indent += 2;
        for (const auto &item : p.items)
        {
            visit(*item);
        }
        indent -= 2;
    }
};