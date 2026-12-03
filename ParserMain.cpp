#include "AstPrinter.hpp"
#include "Parser.hpp"
#include <fstream>
#include <iostream>

int main(int argc, const char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <file>\n";
        return 1;
    }

    std::ifstream in(argv[1]);
    if (!in.is_open()) {
        std::cerr << "Cannot open '" << argv[1] << "'\n";
        return 2;
    }

    Lexer lexer(in);
    Parser parser(lexer);

    try {
        std::unique_ptr<Program> ast = parser.parse();
        AstPrinter printer(std::cout);
        printer.print(*ast);
        return 0;
    } catch (const ParseError& e) {
        std::cerr << "Error en " << e.loc.line << ':' << e.loc.column << " -> " << e.what() << '\n';
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}