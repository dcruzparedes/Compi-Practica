#pragma once
#include "Visitor.hpp"
#include "SymbolTable.hpp"
#include <iostream>

class SemanticAnalyzer final : public Visitor<TypeKind>
{
public:
    explicit SemanticAnalyzer( SymbolTable &symbols) : symbols_(symbols) {}

    bool hasErrors() const { return hasErrors_; };

private:
    SymbolTable &symbols_;
    bool hasErrors_ = false;

    void error(SourceLocation loc, const std::string &msg)
    {
        std::cerr << loc.line << ":" << loc.column << ": error: " << msg << '\n';
        hasErrors_ = true;
    }

    static bool isNumeric(TypeKind t)
    {
        return t == TypeKind::Int || t == TypeKind::Float;
    }

    // EXPRESIONES (Suben su TypeKind)
    TypeKind visitIntLiteral(const IntLiteral &) override
    {
        return TypeKind::Int;
    }
    TypeKind visitBoolLiteral(const BoolLiteral &) override
    {
        return TypeKind::Bool;
    }
    TypeKind visitFloatLiteral(const FloatLiteral &) override
    {
        return TypeKind::Float;
    }

    TypeKind visitIdentExpr(const IdentExpr &e) override
    {
        const Symbol *sym = symbols_.lookup(e.name);
        if (!sym)
        {
            error(e.loc(), "Variable no declara " + e.name + "' (S01)");
            return TypeKind::Error;
        }
        return sym->type;
    }
    TypeKind visitUnaryExpr(const UnaryExpr &u) override
    {
        TypeKind t = visit(*u.operand);
        if (t == TypeKind::Error)
            return TypeKind::Error;

        if (u.op == UnaryOp::Neg && isNumeric(t))
            return t;
        if (u.op == UnaryOp::Not && t == TypeKind::Bool)
            return TypeKind::Bool;
        error(u.loc(), "Operador unario incompatible con el tipo del operando (S09)");
        return TypeKind::Error;
    }
    TypeKind visitBinaryExpr(const BinaryExpr &b) override
    {
        TypeKind t1 = visit(*b.left);
        TypeKind t2 = visit(*b.right);

        // Evitar errores en cascada
        if (t1 == TypeKind::Error || t2 == TypeKind::Error)
        {
            return TypeKind::Error;
        }

        switch (b.op)
        {
        // 1. Aritméticos: + - * / (int/float mixtos permitidos)
        case BinaryOp::Add:
        case BinaryOp::Sub:
        case BinaryOp::Div:
        case BinaryOp::Mul:
            if (isNumeric(t1) && isNumeric(t2))
            {
                // Promoción: si alguno es Float, el resultado es Float; si no, Int
                return (t1 == TypeKind::Float || t2 == TypeKind::Float) ? TypeKind::Float : TypeKind::Int;
            }
            error(b.loc(), "Operador aritmetico requiere operandos 'int' o 'float' (S05)");
            return TypeKind::Error;

        // 2. Relacionales: > < >= <= (numéricos -> bool)
        case BinaryOp::Lt:
        case BinaryOp::Le:
        case BinaryOp::Gt:
        case BinaryOp::Ge:
            if (isNumeric(t1) && isNumeric(t2))
            {
                return TypeKind::Bool;
            }
            error(b.loc(), "Operador relacional requiere operandos 'int' o 'float' (S06)");
            return TypeKind::Error;

        // 3. Igualdad: == != (numéricos entre sí o bool con bool -> bool)
        case BinaryOp::Eq:
        case BinaryOp::Ne:
            if ((isNumeric(t1) && isNumeric(t2)) || (t1 == TypeKind::Bool && t2 == TypeKind::Bool))
            {
                return TypeKind::Bool;
            }
            error(b.loc(), "Operador de igualdad requiere tipos compatibles (S07)");
            return TypeKind::Error;

        // 4. Lógicos: && ||
        case BinaryOp::And:
        case BinaryOp::Or:
            if (t1 == TypeKind::Bool && t2 == TypeKind::Bool)
            {
                return TypeKind::Bool;
            }
            error(b.loc(), "Operador logico requiere operandos 'bool' (S08)");
            return TypeKind::Error;

        default:
            return TypeKind::Error;
        }
    }

    // --- SENTENCIAS (Validan y devuelven TypeKind::Void) ---
    TypeKind visitVarDecl(const VarDecl &d) override
    {
        if (d.init)
        {
            TypeKind initType = visit(*d.init);
            if (initType != TypeKind::Error && initType != d.type)
            {
                error(d.loc(), "Tipo incompatible en inicializacion de '" + d.name + "' (S03)");
            }
        }
        if (!symbols_.declare(d.name, d.type, d.loc()))
        {
            error(d.loc(), "Redeclaracion de '" + d.name + "' en el mismo ambito (S02)");
        }
        return TypeKind::Void;
    }

    TypeKind visitAssign(const Assign &a) override
    {
        const Symbol *sym = symbols_.lookup(a.name);
        TypeKind valType = visit(*a.value);

        if (!sym)
        {
            error(a.loc(), "Asignacion a variable no declarada '" + a.name + "' (S01)");
            return TypeKind::Void;
        }
        if (valType != TypeKind::Error && sym->type != valType)
        {
            error(a.loc(), "Tipo incompatible al asignar a '" + a.name + "' (S04)");
        }
        return TypeKind::Void;
    }
    TypeKind visitCallStmt(const CallStmt &) override
    {
        return TypeKind::Void;
    }
    TypeKind visitPrint(const Print &p) override
    {
        visit(*p.expr);
        return TypeKind::Void;
    }

    TypeKind visitRead(const Read &) override
    {
        return TypeKind::Void;
    }
    TypeKind visitIf(const If &i) override
    {
        TypeKind condType = visit(*i.cond);
        if (condType != TypeKind::Error && condType != TypeKind::Bool)
        {
            error(i.loc(), "La condicion del 'if' debe ser 'bool' (S10)");
        }
        visit(*i.thenBlock);
        if (i.elseBranch)
            visit(*i.elseBranch);
        return TypeKind::Void;
    }

    TypeKind visitWhile(const While &w) override
    {
        TypeKind condType = visit(*w.cond);
        if (condType != TypeKind::Error && condType != TypeKind::Bool)
        {
            error(w.loc(), "La condicion del 'while' debe ser 'bool' (S10)");
        }
        visit(*w.body);
        return TypeKind::Void;
    }
    TypeKind visitFor(const For &) override
    {
        return TypeKind::Void;
    }
    TypeKind visitReturn(const Return &) override
    {
        return TypeKind::Void;
    }
    TypeKind visitBlock(const Block &b) override
    {
        symbols_.enterScope();
        for (const auto &stmt : b.stmts)
        {
            visit(*stmt);
        }
        symbols_.exitScope();
        return TypeKind::Void;
    }

    // Declaraciones y raíz
    TypeKind visitCallExpr(const CallExpr &) override
    {
        return TypeKind::Error;
    }
    TypeKind visitFunctionDecl(const FunctionDecl &) override
    {
        return TypeKind::Void;
    }
    TypeKind visitParam(const Param &) override
    {
        return TypeKind::Void;
    }
    TypeKind visitProgram(const Program &p) override
    {
        for (const auto &item : p.items)
            visit(*item);
        return TypeKind::Void;
    }
};
