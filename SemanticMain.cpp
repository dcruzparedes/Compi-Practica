#include "SemanticAnalyzer.hpp"
#include <iostream>

int main()
{
    std::vector<std::unique_ptr<Node>> items;

    // 1. int x; float y; bool z;
    items.push_back(std::make_unique<VarDecl>(SourceLocation{1, 1}, TypeKind::Int, "x", nullptr));
    items.push_back(std::make_unique<VarDecl>(SourceLocation{2, 1}, TypeKind::Float, "y", nullptr));
    items.push_back(std::make_unique<VarDecl>(SourceLocation{3, 1}, TypeKind::Bool, "z", nullptr));

    // 2. z = (x + y) > 10; (Correcta)
    auto suma = std::make_unique<BinaryExpr>(
        SourceLocation{4, 6}, BinaryOp::Add,
        std::make_unique<IdentExpr>(SourceLocation{4, 6}, "x"),
        std::make_unique<IdentExpr>(SourceLocation{4, 10}, "y"));
    auto comp = std::make_unique<BinaryExpr>(
        SourceLocation{4, 13}, BinaryOp::Gt,
        std::move(suma),
        std::make_unique<IntLiteral>(SourceLocation{4, 15}, 10));
    items.push_back(std::make_unique<Assign>(SourceLocation{4, 1}, "z", std::move(comp)));

    // 4. Bloque interno con scope propio: { bool x; x = true; }
    std::vector<StmtPtr> innerStmts;
    innerStmts.push_back(std::make_unique<VarDecl>(SourceLocation{6, 5}, TypeKind::Bool, "x", nullptr));
    innerStmts.push_back(std::make_unique<Assign>(
        SourceLocation{7, 5}, "x",
        std::make_unique<BoolLiteral>(SourceLocation{7, 9}, true)));

    items.push_back(std::make_unique<Block>(SourceLocation{6, 1}, std::move(innerStmts)));

    Program program(SourceLocation{1, 1}, std::move(items));

    // --- EJECUCIÓN DE LAS DOS PASADAS ---
    SymbolTable symbols;

    SemanticAnalyzer analyzer(symbols);
    analyzer.visit(program);

    if (!analyzer.hasErrors())
    {
        std::cout << "Analisis semantico exitoso: 0 errores.\n";
    }
    return 0;
}