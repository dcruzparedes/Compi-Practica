#include <fstream>
#include <iostream>
#include "Lexer.hpp"

int main(int argc, const char *argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <file path>\n";
        return 1;
    }

    std::ifstream in(argv[1]);

    if (!in.is_open()) {
        std::cout << "Cannot open file '" << argv[1] << '\n';
        return 2;
    }

    Lexer lexer(in);

    Token token = lexer.nextToken();
    while (token.tokenId != TokenId::EndOfFile) {
        std::cout << "Token: " << Lexer::tokenToString(token.tokenId) << ", '" << token.text << "'" << '\n';
        token = lexer.nextToken();
    }

    in.close();

    return 0;
}
