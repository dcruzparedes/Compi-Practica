#include "Parser.hpp"
#include <limits>

Parser::Parser(Lexer &lexer)
    : lexer(lexer), token(TokenId::Unknown, "") {}

// ==========================================
// PROGRAMA Y FUNCIONES
// ==========================================

std::unique_ptr<Program> Parser::parse()
{
    nextToken();
    SourceLocation loc = token.loc;
    std::vector<std::unique_ptr<Node>> items;

    while (token.tokenId != TokenId::EndOfFile)
    {
        if (token.tokenId == TokenId::KeywordFunc)
        {
            items.push_back(functionDecl());
        }
        else if (isFirstStatement())
        {
            items.push_back(statement());
        }
        else
        {
            throw error("Expected function declaration or statement");
        }
    }

    expect(TokenId::EndOfFile, "Expected end of file");
    return std::make_unique<Program>(loc, std::move(items));
}

std::unique_ptr<FunctionDecl> Parser::functionDecl()
{
    SourceLocation loc = expect(TokenId::KeywordFunc, "Expected 'func'").loc;
    TypeKind retType = parseType(true); // Permite int, bool o void
    Token nameTok = expect(TokenId::Identifier, "Expected function name");

    expect(TokenId::OpenParenthesis, "Expected '('");
    std::vector<std::unique_ptr<Param>> paramList;
    if (isFirstType())
    {
        paramList = params();
    }
    expect(TokenId::CloseParenthesis, "Expected ')'");

    std::unique_ptr<Block> body = block();

    return std::make_unique<FunctionDecl>(
        loc, retType, nameTok.text, std::move(paramList), std::move(body));
}

std::vector<std::unique_ptr<Param>> Parser::params()
{
    std::vector<std::unique_ptr<Param>> list;
    list.push_back(param());
    while (token.tokenId == TokenId::Comma)
    {
        nextToken();
        list.push_back(param());
    }
    return list;
}

std::unique_ptr<Param> Parser::param()
{
    SourceLocation loc = token.loc;
    TypeKind type = parseType(false); // Los parámetros no pueden ser void
    Token nameTok = expect(TokenId::Identifier, "Expected parameter name");
    return std::make_unique<Param>(loc, type, nameTok.text);
}

TypeKind Parser::parseType(bool allowVoid)
{
    if (token.tokenId == TokenId::KeywordInt)
    {
        nextToken();
        return TypeKind::Int;
    }
    if (token.tokenId == TokenId::KeywordBool)
    {
        nextToken();
        return TypeKind::Bool;
    }
    if (allowVoid && token.tokenId == TokenId::KeywordVoid)
    {
        nextToken();
        return TypeKind::Void;
    }
    throw error(allowVoid ? "Expected 'int', 'bool', or 'void'" : "Expected 'int' or 'bool'");
}

std::unique_ptr<Block> Parser::block()
{
    SourceLocation loc = expect(TokenId::OpenCurly, "Expected '{'").loc;
    std::vector<StmtPtr> stmts;

    while (isFirstStatement())
    {
        stmts.push_back(statement());
    }

    expect(TokenId::CloseCurly, "Expected '}'");
    return std::make_unique<Block>(loc, std::move(stmts));
}

// ==========================================
// SENTENCIAS
// ==========================================

StmtPtr Parser::statement()
{
    switch (token.tokenId)
    {
    case TokenId::KeywordInt:
    case TokenId::KeywordBool:
        return varDecl();
    case TokenId::KeywordIf:
        return ifStmt();
    case TokenId::KeywordWhile:
        return whileStmt();
    case TokenId::KeywordFor:
        return forStmt();
    case TokenId::KeywordReturn:
        return returnStmt();
    case TokenId::KeywordPrint:
        return printStmt();
    case TokenId::KeywordRead:
        return readStmt();
    case TokenId::Identifier:
        return identStmt();
    case TokenId::OpenCurly:
        return block();
    default:
        throw error("Expected statement");
    }
}

StmtPtr Parser::varDecl()
{
    SourceLocation loc = token.loc;
    TypeKind type = parseType(false);
    Token nameTok = expect(TokenId::Identifier, "Expected variable name");

    ExprPtr init = nullptr;
    if (token.tokenId == TokenId::Assign)
    {
        nextToken();
        init = expr();
    }

    expect(TokenId::Semicolon, "Expected ';'");
    return std::make_unique<VarDecl>(loc, type, nameTok.text, std::move(init));
}

StmtPtr Parser::identStmt()
{
    Token idTok = expect(TokenId::Identifier, "Expected identifier");

    // Si sigue '(', es una llamada como sentencia: foo(a, b);
    if (token.tokenId == TokenId::OpenParenthesis)
    {
        expect(TokenId::OpenParenthesis, "Expected '('");
        std::vector<ExprPtr> arguments;
        if (isFirstExpression())
        {
            arguments = args();
        }
        expect(TokenId::CloseParenthesis, "Expected ')'");
        expect(TokenId::Semicolon, "Expected ';'");

        auto callExpr = std::make_unique<CallExpr>(idTok.loc, idTok.text, std::move(arguments));
        return std::make_unique<CallStmt>(idTok.loc, std::move(callExpr));
    }

    // Si no, debe ser una asignación: x = expr;
    expect(TokenId::Assign, "Expected '=' or '(' after identifier");
    ExprPtr value = expr();
    expect(TokenId::Semicolon, "Expected ';'");
    return std::make_unique<Assign>(idTok.loc, idTok.text, std::move(value));
}

StmtPtr Parser::ifStmt()
{
    SourceLocation loc = expect(TokenId::KeywordIf, "Expected 'if'").loc;
    expect(TokenId::OpenParenthesis, "Expected '('");
    ExprPtr cond = expr();
    expect(TokenId::CloseParenthesis, "Expected ')'");

    std::unique_ptr<Block> thenBlock = block();

    StmtPtr elseBranch = nullptr;
    if (token.tokenId == TokenId::KeywordElse)
    {
        nextToken();
        if (token.tokenId == TokenId::KeywordIf)
        {
            elseBranch = ifStmt();
        }
        else if (token.tokenId == TokenId::OpenCurly)
        {
            elseBranch = block();
        }
        else
        {
            throw error("Expected 'if' or '{' after 'else'");
        }
    }

    return std::make_unique<If>(loc, std::move(cond), std::move(thenBlock), std::move(elseBranch));
}

StmtPtr Parser::whileStmt()
{
    SourceLocation loc = expect(TokenId::KeywordWhile, "Expected 'while'").loc;
    expect(TokenId::OpenParenthesis, "Expected '('");
    ExprPtr cond = expr();
    expect(TokenId::CloseParenthesis, "Expected ')'");
    std::unique_ptr<Block> body = block();

    return std::make_unique<While>(loc, std::move(cond), std::move(body));
}

StmtPtr Parser::forStmt()
{
    SourceLocation loc = expect(TokenId::KeywordFor, "Expected 'for'").loc;
    expect(TokenId::OpenParenthesis, "Expected '('");

    StmtPtr init = nullptr;
    if (isFirstType() || token.tokenId == TokenId::Identifier)
    {
        init = forInit();
    }
    expect(TokenId::Semicolon, "Expected ';'");

    ExprPtr cond = nullptr;
    if (isFirstExpression())
    {
        cond = expr();
    }
    expect(TokenId::Semicolon, "Expected ';'");

    StmtPtr update = nullptr;
    if (token.tokenId == TokenId::Identifier)
    {
        update = forUpdate();
    }
    expect(TokenId::CloseParenthesis, "Expected ')'");

    std::unique_ptr<Block> body = block();

    return std::make_unique<For>(
        loc, std::move(init), std::move(cond), std::move(update), std::move(body));
}

StmtPtr Parser::forInit()
{
    SourceLocation loc = token.loc;
    if (isFirstType())
    {
        TypeKind type = parseType(false);
        Token nameTok = expect(TokenId::Identifier, "Expected variable name");
        ExprPtr init = nullptr;
        if (token.tokenId == TokenId::Assign)
        {
            nextToken();
            init = expr();
        }
        return std::make_unique<VarDecl>(loc, type, nameTok.text, std::move(init));
    }
    return forUpdate();
}

StmtPtr Parser::forUpdate()
{
    Token idTok = expect(TokenId::Identifier, "Expected identifier");
    expect(TokenId::Assign, "Expected '='");
    ExprPtr value = expr();
    return std::make_unique<Assign>(idTok.loc, idTok.text, std::move(value));
}

StmtPtr Parser::returnStmt()
{
    SourceLocation loc = expect(TokenId::KeywordReturn, "Expected 'return'").loc;
    ExprPtr value = nullptr;
    if (isFirstExpression())
    {
        value = expr();
    }
    expect(TokenId::Semicolon, "Expected ';'");
    return std::make_unique<Return>(loc, std::move(value));
}

StmtPtr Parser::printStmt()
{
    SourceLocation loc = expect(TokenId::KeywordPrint, "Expected 'print'").loc;
    ExprPtr value = expr();
    expect(TokenId::Semicolon, "Expected ';'");
    return std::make_unique<Print>(loc, std::move(value));
}

StmtPtr Parser::readStmt()
{
    SourceLocation loc = expect(TokenId::KeywordRead, "Expected 'read'").loc;
    Token idTok = expect(TokenId::Identifier, "Expected identifier after 'read'");
    expect(TokenId::Semicolon, "Expected ';'");
    return std::make_unique<Read>(loc, idTok.text);
}

// ==========================================
// EXPRESIONES (Precedencia ascendente)
// ==========================================

ExprPtr Parser::expr()
{
    return logicalOr();
}

ExprPtr Parser::logicalOr()
{
    SourceLocation loc = token.loc;
    ExprPtr lhs = logicalAnd();
    while (token.tokenId == TokenId::OpOr)
    {
        nextToken();
        ExprPtr rhs = logicalAnd();
        lhs = std::make_unique<BinaryExpr>(loc, BinaryOp::Or, std::move(lhs), std::move(rhs));
    }
    return lhs;
}

ExprPtr Parser::logicalAnd()
{
    SourceLocation loc = token.loc;
    ExprPtr lhs = equality();
    while (token.tokenId == TokenId::OpAnd)
    {
        nextToken();
        ExprPtr rhs = equality();
        lhs = std::make_unique<BinaryExpr>(loc, BinaryOp::And, std::move(lhs), std::move(rhs));
    }
    return lhs;
}

ExprPtr Parser::equality()
{
    SourceLocation loc = token.loc;
    ExprPtr lhs = relational();
    while (token.tokenId == TokenId::OpEqual || token.tokenId == TokenId::OpNotEqual)
    {
        BinaryOp op = (token.tokenId == TokenId::OpEqual) ? BinaryOp::Eq : BinaryOp::Ne;
        nextToken();
        ExprPtr rhs = relational();
        lhs = std::make_unique<BinaryExpr>(loc, op, std::move(lhs), std::move(rhs));
    }
    return lhs;
}

ExprPtr Parser::relational()
{
    SourceLocation loc = token.loc;
    ExprPtr lhs = additive();
    while (token.tokenId == TokenId::OpLess || token.tokenId == TokenId::OpLessEqual ||
           token.tokenId == TokenId::OpGreater || token.tokenId == TokenId::OpGreaterEqual)
    {
        BinaryOp op = BinaryOp::Lt;
        if (token.tokenId == TokenId::OpLess)
            op = BinaryOp::Lt;
        else if (token.tokenId == TokenId::OpLessEqual)
            op = BinaryOp::Le;
        else if (token.tokenId == TokenId::OpGreater)
            op = BinaryOp::Gt;
        else if (token.tokenId == TokenId::OpGreaterEqual)
            op = BinaryOp::Ge;

        nextToken();
        ExprPtr rhs = additive();
        lhs = std::make_unique<BinaryExpr>(loc, op, std::move(lhs), std::move(rhs));
    }
    return lhs;
}

ExprPtr Parser::additive()
{
    SourceLocation loc = token.loc;
    ExprPtr lhs = multiplicative();
    while (token.tokenId == TokenId::OpAdd || token.tokenId == TokenId::OpSub)
    {
        BinaryOp op = (token.tokenId == TokenId::OpAdd) ? BinaryOp::Add : BinaryOp::Sub;
        nextToken();
        ExprPtr rhs = multiplicative();
        lhs = std::make_unique<BinaryExpr>(loc, op, std::move(lhs), std::move(rhs));
    }
    return lhs;
}

ExprPtr Parser::multiplicative()
{
    SourceLocation loc = token.loc;
    ExprPtr lhs = unary();
    while (token.tokenId == TokenId::OpMul || token.tokenId == TokenId::OpDiv || token.tokenId == TokenId::OpMod)
    {
        BinaryOp op = BinaryOp::Mul;
        if (token.tokenId == TokenId::OpDiv)
            op = BinaryOp::Div;
        else if (token.tokenId == TokenId::OpMod)
            op = BinaryOp::Mod;
        nextToken();
        ExprPtr rhs = unary();
        lhs = std::make_unique<BinaryExpr>(loc, op, std::move(lhs), std::move(rhs));
    }
    return lhs;
}

ExprPtr Parser::unary()
{
    if (token.tokenId == TokenId::OpSub || token.tokenId == TokenId::OpNot)
    {
        SourceLocation loc = token.loc;
        UnaryOp op = (token.tokenId == TokenId::OpSub) ? UnaryOp::Neg : UnaryOp::Not;
        nextToken();
        ExprPtr operand = unary(); // Recursivo por la derecha (ej. --x o !!flag)
        return std::make_unique<UnaryExpr>(loc, op, std::move(operand));
    }
    return primary();
}

ExprPtr Parser::primary()
{
    if (token.tokenId == TokenId::DecimalConstant)
    {
        Token numTok = token;
        long long val = 0;
        try
        {
            val = std::stoll(numTok.text);
        }
        catch (...)
        {
            throw error("Integer literal out of range");
        }
        if (val > std::numeric_limits<int>::max())
        {
            throw error("Integer literal exceeds 32-bit signed max");
        }
        nextToken();
        return std::make_unique<IntLiteral>(numTok.loc, static_cast<int>(val));
    }

    if (token.tokenId == TokenId::KeywordTrue || token.tokenId == TokenId::KeywordFalse)
    {
        Token boolTok = token;
        bool val = (boolTok.tokenId == TokenId::KeywordTrue);
        nextToken();
        return std::make_unique<BoolLiteral>(boolTok.loc, val);
    }

    if (token.tokenId == TokenId::Identifier)
    {
        Token idTok = token;
        nextToken();

        if (token.tokenId == TokenId::OpenParenthesis)
        {
            nextToken();
            std::vector<ExprPtr> arguments;
            if (isFirstExpression())
            {
                arguments = args();
            }
            expect(TokenId::CloseParenthesis, "Expected ')'");
            return std::make_unique<CallExpr>(idTok.loc, idTok.text, std::move(arguments));
        }

        return std::make_unique<IdentExpr>(idTok.loc, idTok.text);
    }

    if (token.tokenId == TokenId::OpenParenthesis)
    {
        nextToken();
        ExprPtr inner = expr();
        expect(TokenId::CloseParenthesis, "Expected ')'");
        return inner;
    }

    throw error("Expected expression");
}

std::vector<ExprPtr> Parser::args()
{
    std::vector<ExprPtr> list;
    list.push_back(expr());
    while (token.tokenId == TokenId::Comma)
    {
        nextToken();
        list.push_back(expr());
    }
    return list;
}

// ==========================================
// UTILIDADES Y CONJUNTOS FIRST
// ==========================================

void Parser::nextToken()
{
    token = lexer.nextToken();
}

Token Parser::expect(TokenId expected, const std::string &errormsg)
{
    if (token.tokenId != expected)
    {
        throw error(errormsg);
    }
    Token matched = token;
    nextToken();
    return matched;
}

ParseError Parser::error(const std::string &msg) const
{
    return ParseError(token.loc, msg);
}

bool Parser::isFirstType() const
{
    return token.tokenId == TokenId::KeywordInt || token.tokenId == TokenId::KeywordBool;
}

bool Parser::isFirstStatement() const
{
    switch (token.tokenId)
    {
    case TokenId::KeywordInt:
    case TokenId::KeywordBool:
    case TokenId::KeywordIf:
    case TokenId::KeywordWhile:
    case TokenId::KeywordFor:
    case TokenId::KeywordReturn:
    case TokenId::KeywordPrint:
    case TokenId::KeywordRead:
    case TokenId::Identifier:
    case TokenId::OpenCurly:
        return true;
    default:
        return false;
    }
}

bool Parser::isFirstExpression() const
{
    switch (token.tokenId)
    {
    case TokenId::DecimalConstant:
    case TokenId::KeywordTrue:
    case TokenId::KeywordFalse:
    case TokenId::Identifier:
    case TokenId::OpenParenthesis:
    case TokenId::OpSub:
    case TokenId::OpNot:
        return true;
    default:
        return false;
    }
}