#pragma once
#include "Ast.hpp"
#include <ranges>
#include <string>
#include <unordered_map>
#include <vector>

struct Symbol
{
    std::string name;
    TypeKind type;
    SourceLocation loc;
};

class SymbolTable
{
    using Scope = std::unordered_map<std::string, Symbol>;
    std::vector<Scope> scopes_;

public:
    SymbolTable() { enterScope(); } // Inicio con el ambito global

    void enterScope() { scopes_.emplace_back(); }
    void exitScope() { scopes_.pop_back(); }

    // Falla (false) solo si ya existe en el ámbito ACTUAL (S02)
    bool declare(const std::string &name, TypeKind type, SourceLocation loc)
    {
        return scopes_.back().emplace(name, Symbol{name, type, loc}).second;
    }

    // Busca del ámbito más interno al global; nullptr si no existe (S01)
    const Symbol *lookup(const std::string &name) const
    {
        for (const auto &scope : scopes_ | std::views::reverse)
        {
            if (auto it = scope.find(name); it != scope.end())
            {
                return &it->second;
            }
        }
        return nullptr;
    }
};