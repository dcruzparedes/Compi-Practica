#pragma once

#include "Lexer.hpp" // Para SourceLocation
#include <memory>
#include <string>
#include <utility>
#include <vector>

// ==========================================
// 1. ENUMERACIONES DE MINILANG (Diapositiva 10 y 12)
// ==========================================

enum class NodeKind
{
    // Expresiones
    IntLiteral,
    BoolLiteral,
    FloatLiteral,
    IdentExpr,
    UnaryExpr,
    BinaryExpr,
    CallExpr,
    // Sentencias
    VarDecl,
    Assign,
    CallStmt,
    Print,
    Read,
    If,
    While,
    For,
    Return,
    Block,
    // Declaraciones y raíz
    FunctionDecl,
    Param,
    Program
};

enum class TypeKind
{
    Int,
    Bool,
    Void,
    Float,
    Error
};

enum class UnaryOp
{
    Neg,
    Not
};

enum class BinaryOp
{
    Add,
    Sub,
    Mul,
    Div,
    Mod,
    Lt,
    Le,
    Gt,
    Ge,
    Eq,
    Ne,
    And,
    Or,
};

// ==========================================
// 2. CLASE BASE Y CATEGORÍAS ABSTRACTAS (Diapositiva 11 y 12)
// ==========================================

class Node
{
public:
    virtual ~Node() = default;
    Node(const Node &) = delete;
    Node &operator=(const Node &) = delete;

    NodeKind kind() const { return kind_; }
    SourceLocation loc() const { return loc_; }

    template <class T>
    bool is() const { return kind_ == T::Kind; }

    template <class T>
    const T &as() const { return static_cast<const T &>(*this); }

protected:
    Node(NodeKind kind, SourceLocation loc) : kind_(kind), loc_(loc) {}

private:
    const NodeKind kind_;
    const SourceLocation loc_;
};

class Expr : public Node
{
protected:
    Expr(NodeKind kind, SourceLocation loc) : Node(kind, loc) {}
};

class Stmt : public Node
{
protected:
    Stmt(NodeKind kind, SourceLocation loc) : Node(kind, loc) {}
};

class Decl : public Node
{
protected:
    Decl(NodeKind kind, SourceLocation loc) : Node(kind, loc) {}
};

// Alias de punteros inteligentes para manejar la propiedad de memoria
using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;
using DeclPtr = std::unique_ptr<Decl>;

// ==========================================
// 3. NODOS DE EXPRESIÓN (Calculan un valor)
// ==========================================

class IntLiteral final : public Expr
{
public:
    static constexpr NodeKind Kind = NodeKind::IntLiteral;
    const int value;

    IntLiteral(SourceLocation loc, int value)
        : Expr(Kind, loc), value(value) {}
};

class BoolLiteral final : public Expr
{
public:
    static constexpr NodeKind Kind = NodeKind::BoolLiteral;
    const bool value;

    BoolLiteral(SourceLocation loc, bool value)
        : Expr(Kind, loc), value(value) {}
};

class FloatLiteral final : public Expr
{
public:
    static constexpr NodeKind Kind = NodeKind::FloatLiteral;
    const double value;

    FloatLiteral(SourceLocation loc, double value)
        : Expr(Kind, loc), value(value) {}
};

class IdentExpr final : public Expr
{
public:
    static constexpr NodeKind Kind = NodeKind::IdentExpr;
    const std::string name;

    IdentExpr(SourceLocation loc, std::string name)
        : Expr(Kind, loc), name(std::move(name)) {}
};

// +x , -x, x++
class UnaryExpr final : public Expr
{
public:
    static constexpr NodeKind Kind = NodeKind::UnaryExpr;
    const UnaryOp op;
    const ExprPtr operand;

    UnaryExpr(SourceLocation loc, UnaryOp op, ExprPtr operand)
        : Expr(Kind, loc), op(op), operand(std::move(operand)) {}
};

class BinaryExpr final : public Expr
{
public:
    static constexpr NodeKind Kind = NodeKind::BinaryExpr;
    const BinaryOp op;
    const ExprPtr left;
    const ExprPtr right;

    BinaryExpr(SourceLocation loc, BinaryOp op, ExprPtr left, ExprPtr right)
        : Expr(Kind, loc), op(op), left(std::move(left)), right(std::move(right)) {}
};

class CallExpr final : public Expr
{
public:
    static constexpr NodeKind Kind = NodeKind::CallExpr;
    const std::string callee;
    const std::vector<ExprPtr> args;

    CallExpr(SourceLocation loc, std::string callee, std::vector<ExprPtr> args)
        : Expr(Kind, loc), callee(std::move(callee)), args(std::move(args)) {}
};

// ==========================================
// 4. NODOS DE SENTENCIA (Ejecutan una acción)
// ==========================================

class Block final : public Stmt
{
public:
    static constexpr NodeKind Kind = NodeKind::Block;
    const std::vector<StmtPtr> stmts;

    Block(SourceLocation loc, std::vector<StmtPtr> stmts)
        : Stmt(Kind, loc), stmts(std::move(stmts)) {}
};

class VarDecl final : public Stmt
{
public:
    static constexpr NodeKind Kind = NodeKind::VarDecl;
    const TypeKind type;
    const std::string name;
    const ExprPtr init; // Opcional (nullptr si no tiene "= expr")

    VarDecl(SourceLocation loc, TypeKind type, std::string name, ExprPtr init)
        : Stmt(Kind, loc), type(type), name(std::move(name)), init(std::move(init)) {}
};

class Assign final : public Stmt
{
public:
    static constexpr NodeKind Kind = NodeKind::Assign;
    const std::string name;
    const ExprPtr value;

    Assign(SourceLocation loc, std::string name, ExprPtr value)
        : Stmt(Kind, loc), name(std::move(name)), value(std::move(value)) {}
};

class CallStmt final : public Stmt
{
public:
    static constexpr NodeKind Kind = NodeKind::CallStmt;
    const std::unique_ptr<CallExpr> call;

    CallStmt(SourceLocation loc, std::unique_ptr<CallExpr> call)
        : Stmt(Kind, loc), call(std::move(call)) {}
};

class Print final : public Stmt
{
public:
    static constexpr NodeKind Kind = NodeKind::Print;
    const ExprPtr expr;

    Print(SourceLocation loc, ExprPtr expr)
        : Stmt(Kind, loc), expr(std::move(expr)) {}
};

class Read final : public Stmt
{
public:
    static constexpr NodeKind Kind = NodeKind::Read;
    const std::string name;

    Read(SourceLocation loc, std::string name)
        : Stmt(Kind, loc), name(std::move(name)) {}
};

class If final : public Stmt
{
public:
    static constexpr NodeKind Kind = NodeKind::If;
    const ExprPtr cond;
    const std::unique_ptr<Block> thenBlock;
    const StmtPtr elseBranch; // Opcional: puede ser Block, otro If, o nullptr

    If(SourceLocation loc, ExprPtr cond, std::unique_ptr<Block> thenBlock, StmtPtr elseBranch)
        : Stmt(Kind, loc),
          cond(std::move(cond)),
          thenBlock(std::move(thenBlock)),
          elseBranch(std::move(elseBranch)) {}
};

class While final : public Stmt
{
public:
    static constexpr NodeKind Kind = NodeKind::While;
    const ExprPtr cond;
    const std::unique_ptr<Block> body;

    While(SourceLocation loc, ExprPtr cond, std::unique_ptr<Block> body)
        : Stmt(Kind, loc), cond(std::move(cond)), body(std::move(body)) {}
};

class For final : public Stmt
{
public:
    static constexpr NodeKind Kind = NodeKind::For;
    const StmtPtr init;   // Opcional (nullptr)
    const ExprPtr cond;   // Opcional (nullptr)
    const StmtPtr update; // Opcional (nullptr)
    const std::unique_ptr<Block> body;

    For(SourceLocation loc, StmtPtr init, ExprPtr cond, StmtPtr update, std::unique_ptr<Block> body)
        : Stmt(Kind, loc),
          init(std::move(init)),
          cond(std::move(cond)),
          update(std::move(update)),
          body(std::move(body)) {}
};

class Return final : public Stmt
{
public:
    static constexpr NodeKind Kind = NodeKind::Return;
    const ExprPtr value; // Opcional (nullptr en funciones void)

    Return(SourceLocation loc, ExprPtr value)
        : Stmt(Kind, loc), value(std::move(value)) {}
};

// ==========================================
// 5. DECLARACIONES Y NODO RAÍZ (Diapositiva 10)
// ==========================================

class Param final : public Decl
{
public:
    static constexpr NodeKind Kind = NodeKind::Param;
    const TypeKind type;
    const std::string name;

    Param(SourceLocation loc, TypeKind type, std::string name)
        : Decl(Kind, loc), type(type), name(std::move(name)) {}
};

class FunctionDecl final : public Decl
{
public:
    static constexpr NodeKind Kind = NodeKind::FunctionDecl;
    const TypeKind returnType;
    const std::string name;
    const std::vector<std::unique_ptr<Param>> params;
    const std::unique_ptr<Block> body;

    FunctionDecl(SourceLocation loc,
                 TypeKind returnType,
                 std::string name,
                 std::vector<std::unique_ptr<Param>> params,
                 std::unique_ptr<Block> body)
        : Decl(Kind, loc),
          returnType(returnType),
          name(std::move(name)),
          params(std::move(params)),
          body(std::move(body)) {}
};

class Program final : public Node
{
public:
    static constexpr NodeKind Kind = NodeKind::Program;
    const std::vector<std::unique_ptr<Node>> items; // Puede contener FunctionDecl o Stmt

    Program(SourceLocation loc, std::vector<std::unique_ptr<Node>> items)
        : Node(Kind, loc), items(std::move(items)) {}
};