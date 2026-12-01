#include <algorithm>
#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "Lexico.h"
#include "Sintatico.h"
#include "Semantico.h"

// Produz uma string JSON, incluindo aspas e escapes dos caracteres especiais.
std::string jsonString(const std::string &value)
{
    std::ostringstream out;
    out << '"';
    for (unsigned char ch : value)
    {
        switch (ch)
        {
        case '"':
            out << "\\\"";
            break;
        case '\\':
            out << "\\\\";
            break;
        case '\n':
            out << "\\n";
            break;
        case '\r':
            out << "\\r";
            break;
        case '\t':
            out << "\\t";
            break;
        default:
            if (ch < 0x20)
            {
                out << "\\u" << std::hex << std::setw(4)
                    << std::setfill('0') << static_cast<int>(ch);
            }
            else
            {
                out << static_cast<char>(ch);
            }
        }
    }
    out << '"';
    return out.str();
}

// Converte o offset em bytes do GALS em linha/coluna para o Monaco.
// A entrada recebida da IDE e UTF-8; as colunas do Monaco usam UTF-16.
void writePosition(const std::string &code, int offset)
{
    if (offset < 0)
        return; // Algumas excecoes atuais nao informam a posicao.
    const auto limit = std::min(static_cast<std::size_t>(offset), code.size());
    int line = 1;
    int column = 1;
    for (std::size_t i = 0; i < limit; ++i)
    {
        const auto ch = static_cast<unsigned char>(code[i]);
        if (ch == '\n')
        {
            ++line;
            column = 1;
        }
        else if ((ch & 0xC0) != 0x80)
        {
            column += ch >= 0xF0 ? 2 : 1;
        }
    }
    std::cout << ",\"line\":" << line << ",\"column\":" << column;
}

// Nomes correspondentes aos IDs do Constants.h atual.
std::string tokenName(TokenId id)
{
    static const char *names[] = {
        "EPSILON", "DOLLAR", "ID", "IF_KEYWORD", "ELSE_KEYWORD",
        "DO_KEYWORD", "WHILE_KEYWORD", "FOR_KEYWORD", "INT_KEYWORD",
        "FLOAT_KEYWORD", "BOOLEAN_KEYWORD", "STRING_KEYWORD", "RETURN_KEYWORD",
        "CIN_KEYWORD", "COUT_KEYWORD", "VOID_KEYWORD", "PLUS_OPERATOR",
        "MINUS_OPERATOR", "MULT_OPERATOR", "DIVISOR_OPERATOR",
        "EXPONENTIATION_OPERATOR", "MOD_OPERATOR", "GREATER_THAN", "LESS_THAN",
        "GREATER_OR_EQUALS", "LESS_OR_EQUALS", "DIFFERENTE_FROM", "EQUALS",
        "ASSIGNMENT", "AND", "OR", "NEGATION", "BIT_AND", "BIT_OR", "BIT_NOT",
        "BIT_XOR", "BIT_LEFT_SHIFT", "BIT_RIGHT_SHIFT", "LITERAL_BINARY",
        "LITERAL_INT", "LITERAL_HEXA", "LITERAL_FLOAT", "LITERAL_STRING",
        "LITERAL_CHAR", "COMMENT", "MULTIPLE_LINES_COMMENT", "LSB", "RSB",
        "LP", "RP", "RB", "LB", "SEMICOLON", "COLON", "DOT", "COMMA",
        "VECTOR", "VECTOR_COMPONENT", "TOKEN_58", "INCREMENT_OPERATOR",
        "DECREMENT_OPERATOR"};
    const int index = static_cast<int>(id);
    if (index >= 0 && static_cast<std::size_t>(index) < sizeof(names) / sizeof(names[0]))
        return names[index];
    return std::to_string(index);
}

struct Diagnostic
{
    std::string phase;
    std::string message;
    int position;
};

// Captura os cout existentes no Semantico.cpp sem alterar seus algoritmos.
// Ao sair do bloco, cout volta ao destino original para emitir o JSON.
struct CaptureLogs
{
    std::ostringstream text;
    std::streambuf *previous;
    CaptureLogs() : previous(std::cout.rdbuf(text.rdbuf())) {}
    ~CaptureLogs() { std::cout.rdbuf(previous); }
};

int main()
{
    const std::string code{
        std::istreambuf_iterator<char>(std::cin),
        std::istreambuf_iterator<char>()};
    std::vector<Token> tokens;
    std::vector<Diagnostic> diagnostics;
    Semantico semantic;
    std::string logs;
    bool internalFailure = false;
    std::string assembly;

    {
        CaptureLogs output;
        try
        {
            // Uma instancia coleta os tokens sem consumir o lexico do parser.
            Lexico tokenScanner(code.c_str());
            while (true)
            {
                std::unique_ptr<Token> token(tokenScanner.nextToken());
                if (!token)
                    break;
                tokens.push_back(*token);
            }

            Lexico parserScanner(code.c_str());
            Sintatico parser;
            parser.parse(&parserScanner, &semantic);
            assembly = semantic.generateAssembly();
        }
        catch (const LexicalError &error)
        {
            diagnostics.push_back({"lexical", error.getMessage(), error.getPosition()});
        }
        catch (const SyntacticError &error)
        {
            diagnostics.push_back({"syntax", error.getMessage(), error.getPosition()});
        }
        catch (const SemanticError &error)
        {
            diagnostics.push_back({"semantic", error.getMessage(), error.getPosition()});
        }
        catch (const std::exception &error)
        {
            internalFailure = true;
            std::cout << "Internal analyzer error: " << error.what() << '\n';
        }
        catch (...)
        {
            internalFailure = true;
            std::cout << "Unknown internal analyzer error.\n";
        }
        logs = output.text.str();
    }

    const bool success = diagnostics.empty() && !internalFailure;
    std::cout << "{\"success\":" << (success ? "true" : "false")
              << ",\"assembly\":" << (success ? jsonString(assembly) : "null")
              << ",\"tokens\":[";

    bool first = true;
    for (const Token &token : tokens)
    {
        if (!first)
            std::cout << ',';
        first = false;
        std::cout << "{\"lexeme\":" << jsonString(token.getLexeme())
                  << ",\"type\":" << jsonString(tokenName(token.getId()));
        writePosition(code, token.getPosition());
        std::cout << '}';
    }

    std::cout << "],\"symbols\":[";
    first = true;
    for (const Symbol &symbol : semantic.getSymbols())
    {
        if (!first)
            std::cout << ',';
        first = false;
        std::cout << "{\"identifier\":" << jsonString(symbol.id)
                  << ",\"type\":" << jsonString(symbol.type)
                  << ",\"category\":" << jsonString(symbol.genre)
                  << ",\"scope\":" << jsonString(std::to_string(symbol.scope))
                  << ",\"used\":" << (symbol.used ? "true" : "false")
                  << ",\"init\":" << (symbol.init ? "true" : "false") << '}';
    }

    std::cout << "],\"diagnostics\":[";
    first = true;
    for (const Diagnostic &diagnostic : diagnostics)
    {
        if (!first)
            std::cout << ',';
        first = false;
        std::cout << "{\"phase\":" << jsonString(diagnostic.phase)
                  << ",\"severity\":\"error\",\"message\":" << jsonString(diagnostic.message);
        writePosition(code, diagnostic.position);
        std::cout << '}';
    }

    std::cout << "],\"console\":[";
    if (!logs.empty())
        std::cout << jsonString(logs) << ',';
    std::cout << jsonString(success ? "Analysis completed successfully." : "Analysis failed.")
              << "]}" << std::endl;

    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
