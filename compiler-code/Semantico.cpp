#include "Semantico.h"
#include "Constants.h"
#include <iostream>
#include <map>
#include <tuple>

using namespace std;

string Semantico::resultType(
    string left,
    string op,
    string right
) {
    static const map<tuple<string, string, string>, string> table = {

        // INT
        {{"Int", "+", "Int"}, "Int"},
        {{"Int", "-", "Int"}, "Int"},
        {{"Int", "*", "Int"}, "Int"},
        {{"Int", "/", "Int"}, "Int"},
        {{"Int", "%", "Int"}, "Int"},

        // FLOAT
        {{"Float", "+", "Float"}, "Float"},
        {{"Float", "-", "Float"}, "Float"},
        {{"Float", "*", "Float"}, "Float"},
        {{"Float", "/", "Float"}, "Float"},

        // STRING
        {{"String", "+", "String"}, "String"},

        // INT
        {{"Int", "==", "Int"}, "Boolean"},
        {{"Int", "!=", "Int"}, "Boolean"},
        {{"Int", ">", "Int"}, "Boolean"},
        {{"Int", "<", "Int"}, "Boolean"},
        {{"Int", ">=", "Int"}, "Boolean"},
        {{"Int", "<=", "Int"}, "Boolean"},

        // FLOAT
        {{"Float", "==", "Float"}, "Boolean"},
        {{"Float", "!=", "Float"}, "Boolean"},
        {{"Float", ">", "Float"}, "Boolean"},
        {{"Float", "<", "Float"}, "Boolean"},
        {{"Float", ">=", "Float"}, "Boolean"},
        {{"Float", "<=", "Float"}, "Boolean"},

        // CHAR
        {{"Char", "==", "Char"}, "Boolean"},
        {{"Char", "!=", "Char"}, "Boolean"},

        // STRING
        {{"String", "==", "String"}, "Boolean"},
        {{"String", "!=", "String"}, "Boolean"},
        
        //BIT OPERATIONS
        {{"Int", "&", "Int"}, "Int"},
    };

    auto result = table.find({left, op, right});

    if (result == table.end()) {
        throw SemanticError(
            "Invalid operation: " +
            left + " " + op + " " + right
        );
    }

    return result->second;
}


string Semantico::atribType(
    string left,
    string right
) {
    static const map<pair<string, string>, string> table = {
        {{"Int", "Int"}, "OK"},
        {{"Float", "Float"}, "OK"},
        {{"Char", "Char"}, "OK"},
        {{"String", "String"}, "OK"},
        {{"Boolean", "Boolean"}, "OK"}
    };

    auto result = table.find({left, right});

    if (result == table.end()) {
        return "ERROR";
    }

    return result->second;
}

void Semantico::executeAction(int action, const Token *token)
{
    this->printAction(action, token);
    
    string lexema = token->getLexeme();
    
    switch (action) {
        case 1: // reading type
            this->readedType = lexema;
            break;
            
        case 9: // reading id
            this->readedId = lexema;
            this->readedIds.push_back(lexema);
            break;
            
        case 2: {// variable id declaration
            
            string id = this->readedIds.front();
            this->lastDeclaratedId = id;
            if(this->alreadyDeclarated(id)) throw SemanticError("id '" + id + "' already declarated");
            
            Symbol symbol = this->createSymbol(id, "variable");
            
            this->symbols.push_back(symbol);
            
            this->readedIds.clear();
            
            break;
        }
        case 3:{ //vector id declaration
            
            string id = this->readedIds.front();
            this->lastDeclaratedId = id;
            if(this->alreadyDeclarated(id)) throw SemanticError("id '" + id + "' already declarated");
            
            Symbol symbol = this->createSymbol(id, "vector");
            symbol.init = true;
            symbol.initialVectorValues = this->readedVectorValues;
            this->readedVectorValues.clear();
            
            this->symbols.push_back(symbol);
            
      
            
            this->readedIds.clear();
            
            break;
        }
        case 4: { // Function declaration
            string id = this->readedIds.front();
            this->currentFunctionDefinitionName = id;
            
            if (this->alreadyDeclarated(id)) {
                throw SemanticError("id '" + id + "' already declarated");
            }

            Symbol symbol = this->createSymbol(id, "function");
            symbol.init = true;

            this->symbols.push_back(symbol);
            this->readedIds.clear();

            // Geração de código
            string endLabel = "APOS_FUNCAO_" +
                to_string(++this->functionLabelCounter);

            this->functionEndLabels.push_back(endLabel);

            // Ignora a definição durante o fluxo normal
            this->textCode += "JMP " + endLabel + "\n";

            // Rótulo de entrada da função
            this->textCode += "_" + id + ":\n";

            break;
        }
        case 5:{ // function parameter id declaration
            
            string id = this->readedIds.front();
            
            if(this->alreadyDeclarated(id)) throw SemanticError("id '" + id + "' already declarated");
            Symbol symbol = this->createSymbol(id, "parameter");
            symbol.init = true;
            
            this->symbols.push_back(symbol);
            
            string assemblyId = "PARAM_" +
                to_string(symbol.scope) +
                "_" + symbol.id;

            this->functionParameters[this->currentFunctionDefinitionName]
                .push_back({symbol.type, assemblyId});
            
            this->readedIds.clear();
            
            break;
        }
        case 6: { // scope open
            this->scopes.push_back(this->nextScope);
            this->nextScope++;
            
            cout << "escopo incrementado " << this->scopes.back() << endl;
            break;
        }
            
        case 7: { // scope close
            cout << "escopo closed " << endl;
            // desempilhar escopo no topo da pilha
            this->scopes.pop_back();
            break;
        }
            
        
        case 8: { // USING ID

            string id = this->readedIds.back();

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr) {

                vector<Symbol*> found =
                    this->findSymbolsWithLexema(id);

                if (found.empty()) {
                    throw SemanticError(
                        "id '" + id + "' not declarated!"
                    );
                }

                throw SemanticError(
                    "id '" + id + "' out of scope!"
                );
            }

            // Marca somente o símbolo acessível mais próximo
            symbol->used = true;

            this->readedIds.pop_back();

            break;
        }

            
        case 10: { // verifing not used IDs
            for(Symbol symbol : this->symbols){
                if(!symbol.used){
                    cout << endl << "ID '" << symbol.id << "' declarated but not used!" << endl;
                }
            }
            cout << endl;
            
            for(Symbol symbol : this->symbols){
                if(symbol.used && !symbol.init){
                    cout << endl << "ID '" << symbol.id << "' used without been initilized!" << endl;
                }
            }
            
            break;
        }
            
        case 11: { //declaration assignment
            int currentScope = this->scopes.back();
            string id = this->lastDeclaratedId;
            cout << "Readed: " << id << " currentScope: " << currentScope << endl;
            cout << "OPERATIONS: " << this->operacoes.at(0) << endl;
            
            
            //achar na tabela de simbolos o id no escopo atual;
            vector<Symbol*> findedSymbols = this->findSymbolsWithLexema(id);
            for(Symbol* s : findedSymbols){
                if (currentScope == s->scope) {
                    
                    string res = this->atribType(s->type, this->operacoes.at(0));
                    cout << "RESULT: " << res << endl;
                    if(res == "ERROR") throw SemanticError("Attribution not allowed (" + s->type + " = " + this->operacoes.at(0) + ")");
                    // Variável sendo inicializada
                    s->init = true;

                    if (s->type == "Int") {
                        // O valor será definido em tempo de execução
                        s->initialValue = "0";

                        // A expressão já deixou seu resultado no ACC
                        this->textCode += "STO " + id + "\n";
                    } else {
                        // Mantém temporariamente o comportamento anterior
                        // para os outros tipos
                        s->initialValue = this->readedIntValue;
                    }

                    this->readedIntValue.clear();
                    this->operacoes.clear();
                    this->isDeclarationInitializer = false;
                    break;
                }
            }
            
            break;
        }
            
        
        case 24: { // Preparing variable assignment
            string id = this->readedId;

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr) {
                throw SemanticError(
                    "id '" + id + "' not accessible!"
                );
            }

            this->lastAttributionId = id;
            this->isAssignmentExpression = true;

            break;
        }

            
       
        case 25: { // Validate variable assignment
            string id = this->lastAttributionId;

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr) {
                throw SemanticError(
                    "id '" + id + "' not accessible!"
                );
            }

            if (this->operacoes.size() != 1) {
                throw SemanticError(
                    "Invalid assignment expression"
                );
            }

            string expressionType = this->operacoes.back();

            string result = this->atribType(
                symbol->type,
                expressionType
            );

            if (result == "ERROR") {
                throw SemanticError(
                    "Attribution not allowed (" +
                    symbol->type + " = " + expressionType + ")"
                );
            }

            // Assignment is valid
            symbol->init = true;
            
            string assemblyId = id;

            if (symbol->genre == "parameter") {
                assemblyId = "PARAM_" +
                    to_string(symbol->scope) +
                    "_" + symbol->id;
            }

            this->textCode += "STO " + assemblyId + "\n";
            this->isAssignmentExpression = false;

            // Consume expression result
            this->operacoes.pop_back();

            this->lastAttributionId.clear();

            break;
        }

            
        case 12: { // LITERAL_INT
            this->operacoes.push_back("Int");
            this->readedIntValue = lexema;
            
            if (this->isOutputExpression ||
                this->isAssignmentExpression ||
                this->isConditionExpression ||
                this->isReturnExpression ||
                this->isDeclarationInitializer ||
                !this->pendingFunctionCallNames.empty()) {
                if (this->isSumOperation) {
                    this->textCode += "ADDI " + lexema + "\n";
                    this->isSumOperation = false;
                }
                else if (this->isSubOperation) {
                    this->textCode += "SUBI " + lexema + "\n";
                    this->isSubOperation = false;
                }
                else {
                    this->textCode += "LDI " + lexema + "\n";
                }
            }
            
            break;
        }
        case 13: { // LITERAL_HEXA
            break;
        }
        case 14: { // LITERAL_FLOAT
            this->operacoes.push_back("Float");
            break;
        }
        case 15: { // LITERAL_STRING
            this->operacoes.push_back("String");

            string value = lexema.substr(1, lexema.size() - 2);
            string ascii = "";

            for (unsigned char c : value) {
                if (!ascii.empty()) ascii += ", ";
                ascii += to_string(static_cast<int>(c));
            }

            if (!ascii.empty()) ascii += ", ";
            ascii += "0";

            this->readedIntValue = ascii;

            break;
        }
        case 16: { // LITERAL_CHAR
            this->operacoes.push_back("Char");
            break;
        }
            
      
        case 17: { // GETTING ID TYPE

            string id = this->readedId;

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr) {
                throw SemanticError(
                    "id '" + id + "' not accessible!"
                );
            }

            string assemblyId = id;

            if (symbol->genre == "parameter") {
                assemblyId = "PARAM_" +
                    to_string(symbol->scope) +
                    "_" + symbol->id;
            }
            
            this->operacoes.push_back(symbol->type);
            
            if (this->isOutputExpression ||
                   this->isAssignmentExpression ||
                   this->isConditionExpression ||
                this->isReturnExpression ||
                this->isDeclarationInitializer ||
                !this->pendingFunctionCallNames.empty()) {
                if (this->isSumOperation) {
                    this->textCode += "ADD " + assemblyId + "\n";
                    this->isSumOperation = false;
                }
                else if (this->isSubOperation) {
                    this->textCode += "SUB " + assemblyId + "\n";
                    this->isSubOperation = false;
                }
                else if (this->isAndOperation) {
                    this->textCode += "AND " + assemblyId + "\n";
                    this->isAndOperation = false;
                }
                else {
                    this->textCode += "LD " + assemblyId + "\n";
                }
            }

            break;
        }

            
        case 18: { // PLUS_OPERATOR
            this->operacoes.push_back("+");
            this->pendingOperator = "+";
            this->isSumOperation = true;
            break;
        }
            
        case 19: { // MINUS_OPERATOR
            this->operacoes.push_back("-");
            this->pendingOperator = "-";
            this->isSubOperation = true;
            break;
        }
            
        case 20: { // MULT_OPERATOR
            this->operacoes.push_back("*");
            break;
        }
        case 21: { // DIVISOR_OPERATOR
            this->operacoes.push_back("/");
            break;
        }
        case 22: { // MOD_OPERATOR
            this->operacoes.push_back("%");
            break;
        }
        case 23: { // reduce expression

            if (this->operacoes.size() < 3) {
                throw SemanticError("Invalid expression");
            }

            string right = this->operacoes.back();
            this->operacoes.pop_back();

            string op = this->operacoes.back();
            this->operacoes.pop_back();

            string left = this->operacoes.back();
            this->operacoes.pop_back();

            string result = this->resultType(left, op, right);

            this->operacoes.push_back(result);
            
            static const map<string, string> relationalBranches = {
                {"==", "BEQ"},
                {"!=", "BNE"},
                {">",  "BGT"},
                {">=", "BGE"},
                {"<",  "BLT"},
                {"<=", "BLE"}
            };

            auto branch = relationalBranches.find(op);

            if (branch != relationalBranches.end() &&
                 (this->isOutputExpression ||
                    this->isAssignmentExpression ||
                    this->isConditionExpression)) {

                if (left != "Int" || right != "Int") {
                    throw SemanticError(
                        "BIP relational code generation supports only Int operands"
                    );
                }

                if (this->relationalLeftTemps.empty()) {
                    throw SemanticError("Missing relational operand");
                }

                string leftTemp = this->relationalLeftTemps.back();
                this->relationalLeftTemps.pop_back();

                string rightTemp = this->createTemp();

                // Preserva o operando direito
                this->textCode += "STO " + rightTemp + "\n";

                // Calcula a diferença
                this->textCode += "LD " + leftTemp + "\n";
                this->textCode += "SUB " + rightTemp + "\n";

                int labelId = ++this->relationalLabelCounter;

                string trueLabel = "REL_TRUE_" + to_string(labelId);
                string endLabel = "REL_END_" + to_string(labelId);

                // Desvia se a comparação for verdadeira
                this->textCode += branch->second + " " + trueLabel + "\n";

                // Falso
                this->textCode += "LDI 0\n";
                this->textCode += "JMP " + endLabel + "\n";

                // Verdadeiro
                this->textCode += trueLabel + ":\n";
                this->textCode += "LDI 1\n";

                this->textCode += endLabel + ":\n";
            }

            break;
        }
        case 26: { // Relational operator
            this->operacoes.push_back(lexema);

            if (this->isOutputExpression ||
                this->isAssignmentExpression ||
                this->isConditionExpression) {
                string temp = this->createTemp();

                this->relationalLeftTemps.push_back(temp);

                // Preserva o operando esquerdo
                this->textCode += "STO " + temp + "\n";
            }

            break;
        }
            
        case 27: { // BITWISE OPERATORS
            this->operacoes.push_back(lexema);
            break;
        }
            
        case 28: {  // validate and consume condition
            if (this->operacoes.size() != 1) {
                throw SemanticError(
                    "Invalid conditional expression"
                );
            }

            string type = this->operacoes.back();

            if (type != "Boolean") {
                throw SemanticError(
                    "Condition must be Boolean, received: " + type
                );
            }

            this->operacoes.pop_back();
            
            this->isConditionExpression = false;

            break;
        }
            
        case 29: { // consume expression result
            cout << this->operacoes.size() << endl;
            if (this->operacoes.size() != 1) {
                throw SemanticError("Invalid expression");
            }

            this->operacoes.pop_back();
            break;
        }
        case 30: { // Begin vector initializer
            this->readedVectorValues.clear();
            
            if (!this->operacoes.empty()) {
                throw SemanticError(
                    "Unconsumed expression before vector"
                );
            }

            this->vectorElementTypes.clear();

            break;
        }
            
        case 31: { // Register vector element type

            if (this->operacoes.size() != 1) {
                throw SemanticError(
                    "Invalid vector element expression"
                );
            }

            string elementType = this->operacoes.back();

            this->operacoes.pop_back();

            this->vectorElementTypes.push_back(elementType);
            
            if (!this->readedVectorValues.empty()) {
                this->readedVectorValues += ", ";
            }

            this->readedVectorValues += this->readedIntValue;

            break;
        }
            
        case 32: { // Validate vector declaration

            this->validateVectorElements(this->readedType);

            break;
        }
            
        case 33: { // Validate vector assignment

            string id = this->lastAttributionId;

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr) {
                throw SemanticError(
                    "id '" + id + "' not accessible!"
                );
            }

            if (symbol->genre != "vector") {
                throw SemanticError(
                    "id '" + id + "' is not a vector!"
                );
            }

            this->validateVectorElements(symbol->type);

            symbol->init = true;

            this->lastAttributionId.clear();

            break;
        }
            
            
        case 34: { // Prepare function call

            string id = this->readedId;

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr) {
                throw SemanticError(
                    "Function '" + id + "' not declared!"
                );
            }

            if (symbol->genre != "function") {
                throw SemanticError(
                    "id '" + id + "' is not a function!"
                );
            }
            
            this->pendingFunctionCallNames.push_back(id);
            this->pendingFunctionArgumentIndexes.push_back(0);
            // Save the return type
            this->pendingFunctionReturnTypes.push_back(
                symbol->type
            );
            this->functionCallOperationBases.push_back(
                this->operacoes.size()
            );
            this->pendingFunctionArgumentTemps.push_back({});
            
            // Verifica se existe uma operação aritmética externa
            string op = "";

            if (this->isSumOperation) {
                op = "+";
            } else if (this->isSubOperation) {
                op = "-";
            }

            string leftTemp = "";

            // Preserva o operando esquerdo
            if (!op.empty()) {
                leftTemp = this->createTemp();
                this->textCode += "STO " + leftTemp + "\n";
            }

            this->functionCallOperators.push_back(op);
            this->functionCallLeftTemps.push_back(leftTemp);

            // Suspende a operação externa durante os argumentos
            this->isSumOperation = false;
            this->isSubOperation = false;
            this->pendingOperator.clear();

            break;
        }
            
        case 35: { // Function call as expression
            if (this->pendingFunctionReturnTypes.empty() ||
                this->pendingFunctionCallNames.empty() ||
                this->pendingFunctionArgumentIndexes.empty()) {
                throw SemanticError("No pending function call!");
            }

            string functionName = this->pendingFunctionCallNames.back();
            string returnType = this->pendingFunctionReturnTypes.back();

            if (returnType == "Void" || returnType == "void") {
                throw SemanticError(
                    "Void function '" + functionName +
                    "' cannot be used as expression!"
                );
            }

            // Valida a quantidade de argumentos
            size_t received = this->pendingFunctionArgumentIndexes.back();

            auto it = this->functionParameters.find(functionName);

            size_t expected = it == this->functionParameters.end()
                ? 0
                : it->second.size();

            if (received != expected) {
                throw SemanticError(
                    "Function '" + functionName + "' expected " +
                    to_string(expected) + " arguments, received " +
                    to_string(received)
                );
            }

            // Executa a função
            // Copia os argumentos para os parâmetros da função
            const auto& argumentTemps =
                this->pendingFunctionArgumentTemps.back();

            for (size_t i = 0; i < argumentTemps.size(); i++) {
                this->textCode += "LD " + argumentTemps[i] + "\n";
                this->textCode += "STO " + it->second[i].assemblyId + "\n";
            }

            // Executa a função
            this->textCode += "CALL _" + functionName + "\n";

            // Remove os temporários dessa chamada
            this->pendingFunctionArgumentTemps.pop_back();
            string op = this->functionCallOperators.back();
            this->functionCallOperators.pop_back();

            string leftTemp = this->functionCallLeftTemps.back();
            this->functionCallLeftTemps.pop_back();

            if (!op.empty()) {
                // Preserva o valor retornado pela função
                string rightTemp = this->createTemp();

                this->textCode += "STO " + rightTemp + "\n";

                // Recupera o operando esquerdo
                this->textCode += "LD " + leftTemp + "\n";

                if (op == "+") {
                    this->textCode += "ADD " + rightTemp + "\n";
                } else if (op == "-") {
                    this->textCode += "SUB " + rightTemp + "\n";
                }
            }

            // A operação externa foi concluída
            this->isSumOperation = false;
            this->isSubOperation = false;
            this->pendingOperator.clear();
            // Limpa o contexto da chamada
            this->pendingFunctionReturnTypes.pop_back();
            this->pendingFunctionCallNames.pop_back();
            this->pendingFunctionArgumentIndexes.pop_back();
            this->functionCallOperationBases.pop_back();
            
            // O resultado da função passa a ser um operando da expressão
            this->operacoes.push_back(returnType);

            break;
        }
            
            
        case 37: { // Function call as statement
            if (this->pendingFunctionCallNames.empty() ||
                this->pendingFunctionReturnTypes.empty()) {
                throw SemanticError("No pending function call!");
            }

            string functionName = this->pendingFunctionCallNames.back();
            size_t received = this->pendingFunctionArgumentIndexes.back();

            auto it = this->functionParameters.find(functionName);

            size_t expected = it == this->functionParameters.end()
                ? 0
                : it->second.size();

            if (received != expected) {
                throw SemanticError(
                    "Function '" + functionName + "' expected " +
                    to_string(expected) + " arguments, received " +
                    to_string(received)
                );
            }

            // Copia os argumentos para os parâmetros da função
            const auto& argumentTemps =
                this->pendingFunctionArgumentTemps.back();

            for (size_t i = 0; i < argumentTemps.size(); i++) {
                this->textCode += "LD " + argumentTemps[i] + "\n";
                this->textCode += "STO " + it->second[i].assemblyId + "\n";
            }

            // Executa a função
            this->textCode += "CALL _" + functionName + "\n";

            // Remove os temporários dessa chamada
            this->pendingFunctionArgumentTemps.pop_back();

            this->pendingFunctionCallNames.pop_back();
            this->pendingFunctionArgumentIndexes.pop_back();
            this->pendingFunctionReturnTypes.pop_back();
            this->functionCallOperationBases.pop_back();
            
            this->functionCallOperators.pop_back();
            this->functionCallLeftTemps.pop_back();
            break;
        }
        case 41: { // Input variable
            string id = this->readedId;

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr || symbol->genre != "variable") {
                throw SemanticError("Invalid input variable: " + id);
            }

            this->textCode += "LD $in_port\n";
            this->textCode += "STO " + id + "\n";

            symbol->init = true;

            break;
        }
        case 42: { // Reading vector index
            this->readedVectorIndex = lexema;
            break;
        }
        case 43: { // Input vector
            string id = this->readedId;

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr || symbol->genre != "vector") {
                throw SemanticError("Invalid input vector: " + id);
            }

            this->textCode += "LDI " + this->readedVectorIndex + "\n";
            this->textCode += "STO $indr\n";
            this->textCode += "LD $in_port\n";
            this->textCode += "STOV " + id + "\n";

            symbol->init = true;

            this->readedVectorIndex.clear();
            this->readedIds.pop_back();

            break;
        }
        case 44: { // Begin output expression
            this->isOutputExpression = true;
            break;
        }
        case 45: { // End output expression
            if (this->operacoes.size() != 1) {
                throw SemanticError("Invalid output expression");
            }

            this->operacoes.pop_back();

            this->textCode += "STO $out_port\n";

            this->isOutputExpression = false;

            break;
        }
        case 46: { // Reading vector index
            this->readedVectorIndex = lexema;
            break;
        }
        case 47: { // Vector element expression
            string id = this->readedId;

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr || symbol->genre != "vector") {
                throw SemanticError("Invalid vector: " + id);
            }

            // Mantém a verificação de tipos
            this->operacoes.push_back(symbol->type);

            // Gera Assembly somente dentro de cout
            if (this->isOutputExpression || this->isAssignmentExpression) {
                this->textCode += "LDI " + this->readedVectorIndex + "\n";
                this->textCode += "STO $indr\n";
                this->textCode += "LDV " + id + "\n";
            }

            this->readedVectorIndex.clear();

            break;
        }
        case 48: { // Prepare vector position assignment
            string id = this->readedId;

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr || symbol->genre != "vector") {
                throw SemanticError("Invalid vector: " + id);
            }

            this->lastAttributionId = id;
            this->isAssignmentExpression = true;

            this->vectorAssignmentIndexTemp = this->createTemp();

            this->textCode += "LDI " + this->readedVectorIndex + "\n";
            this->textCode += "STO " + this->vectorAssignmentIndexTemp + "\n";
            this->readedVectorIndex.clear();

            break;
        }
        case 49: { // Finish vector position assignment
            string id = this->lastAttributionId;

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr || symbol->genre != "vector") {
                throw SemanticError("Invalid vector: " + id);
            }

            if (this->operacoes.size() != 1) {
                throw SemanticError("Invalid vector assignment expression");
            }

            string expressionType = this->operacoes.back();

            if (this->atribType(symbol->type, expressionType) == "ERROR") {
                throw SemanticError(
                    "Attribution not allowed (" +
                    symbol->type + " = " + expressionType + ")"
                );
            }

            // Guarda o valor que será atribuído
            string valueTemp = this->createTemp();
            this->textCode += "STO " + valueTemp + "\n";

            // Restaura o índice do vetor de destino
            this->textCode += "LD " + this->vectorAssignmentIndexTemp + "\n";
            this->textCode += "STO $indr\n";

            // Recupera o valor e atribui ao vetor
            this->textCode += "LD " + valueTemp + "\n";
            this->textCode += "STOV " + id + "\n";

            this->vectorAssignmentIndexTemp.clear();

            symbol->init = true;
            this->operacoes.pop_back();

            this->lastAttributionId.clear();
            this->isAssignmentExpression = false;

            break;
        }
        case 50: {
            this->parenthesesDepth++;

            // Reserva um temporário
            string temp = this->createTemp();
            this->parenthesesTemps.push_back(temp);

            // Só preserva o acumulador se existir uma operação pendente
            if (!this->pendingOperator.empty()) {
                this->textCode += "STO " + temp + "\n";
            }

            // Guarda o operador externo
            this->parenthesesOperators.push_back(this->pendingOperator);
            this->pendingOperator.clear();
            
            this->parenthesesOperationFlags.push_back({
                this->isSumOperation,
                this->isSubOperation
            });

            this->isSumOperation = false;
            this->isSubOperation = false;

            break;
        }
        case 51: {
            // Recupera o temporário reservado
            string temp = this->parenthesesTemps.back();
            this->parenthesesTemps.pop_back();

            this->parenthesesDepth--;

            // Recupera o operador externo
            this->pendingOperator = this->parenthesesOperators.back();
            this->parenthesesOperators.pop_back();
            
            auto flags = this->parenthesesOperationFlags.back();
            this->parenthesesOperationFlags.pop_back();

            this->isSumOperation = flags.first;
            this->isSubOperation = flags.second;
            
            if (this->pendingOperator == "-") {
                string resultTemp = this->createTemp();

                this->textCode += "STO " + resultTemp + "\n";
                this->textCode += "LD " + temp + "\n";
                this->textCode += "SUB " + resultTemp + "\n";
            }
            else if (this->pendingOperator == "+") {
                string resultTemp = this->createTemp();

                this->textCode += "STO " + resultTemp + "\n";
                this->textCode += "LD " + temp + "\n";
                this->textCode += "ADD " + resultTemp + "\n";
            }
            
            this->isSumOperation = false;
            this->isSubOperation = false;
            this->pendingOperator.clear();

            break;
        }
        case 52: { // BIT_AND
            this->operacoes.push_back("&");
            this->isAndOperation = true;
            break;
        }
        case 54: { // Begin conditional expression
            this->isConditionExpression = true;
            break;
        }
        case 55: { // Begin IF body
            string label = "FIM_IF_" + to_string(++this->ifLabelCounter);

            this->ifEndLabels.push_back(label);
            this->ifElseEndLabels.push_back("");

            this->textCode += "SUBI 0\n";
            this->textCode += "BEQ " + label + "\n";

            break;
        }
        case 56: { // End IF / ELSE
            string falseLabel = this->ifEndLabels.back();
            this->ifEndLabels.pop_back();

            string endLabel = this->ifElseEndLabels.back();
            this->ifElseEndLabels.pop_back();

            if (endLabel.empty()) {
                // IF simples
                this->textCode += falseLabel + ":\n";
            } else {
                // IF com ELSE
                this->textCode += endLabel + ":\n";
            }

            break;
        }
        case 57: { // Begin ELSE
            string falseLabel = this->ifEndLabels.back();

            string endLabel = "FIM_ELSE_" +
                to_string(++this->ifLabelCounter);

            this->ifElseEndLabels.back() = endLabel;

            // Se o IF foi verdadeiro, pula o ELSE
            this->textCode += "JMP " + endLabel + "\n";

            // Se o IF foi falso, começa aqui
            this->textCode += falseLabel + ":\n";

            break;
        }
        case 58: { // Begin WHILE
            int id = ++this->whileLabelCounter;

            string startLabel = "INICIO_WHILE_" + to_string(id);
            string endLabel = "FIM_WHILE_" + to_string(id);

            this->whileLabels.push_back({startLabel, endLabel});

            this->textCode += startLabel + ":\n";

            break;
        }
        case 59: { // Validate WHILE condition
            string endLabel = this->whileLabels.back().second;

            this->textCode += "SUBI 0\n";
            this->textCode += "BEQ " + endLabel + "\n";

            break;
        }
        case 60: { // End WHILE
            string startLabel = this->whileLabels.back().first;
            string endLabel = this->whileLabels.back().second;

            this->whileLabels.pop_back();

            this->textCode += "JMP " + startLabel + "\n";
            this->textCode += endLabel + ":\n";

            break;
        }
        case 61: { // Begin DO WHILE
            string startLabel = "INICIO_DO_" +
                to_string(++this->doWhileLabelCounter);

            this->doWhileStartLabels.push_back(startLabel);

            this->textCode += startLabel + ":\n";

            break;
        }
        case 62: { // End DO WHILE
            string startLabel = this->doWhileStartLabels.back();
            this->doWhileStartLabels.pop_back();

            this->textCode += "SUBI 0\n";
            this->textCode += "BNE " + startLabel + "\n";

            break;
        }
        case 63: { // Begin FOR
            // Inicializa a variável de controle em tempo de execução
            

            int id = ++this->forLabelCounter;

            ForLabels labels = {
                "INICIO_FOR_" + to_string(id),
                "INCREMENTO_FOR_" + to_string(id),
                "CORPO_FOR_" + to_string(id),
                "FIM_FOR_" + to_string(id)
            };

            this->forLabels.push_back(labels);

            this->textCode += labels.start + ":\n";

            break;
        }
        case 64: { // FOR condition
            ForLabels& labels = this->forLabels.back();

            // Sai do FOR quando a condição for falsa
            this->textCode += "SUBI 0\n";
            this->textCode += "BEQ " + labels.end + "\n";

            // Pula o incremento e executa o corpo
            this->textCode += "JMP " + labels.body + "\n";

            // Início do bloco de incremento
            this->textCode += labels.increment + ":\n";

            break;
        }
        case 65: { // End FOR increment
            ForLabels& labels = this->forLabels.back();

            // Após incrementar, avalia novamente a condição
            this->textCode += "JMP " + labels.start + "\n";

            // Início do corpo
            this->textCode += labels.body + ":\n";

            break;
        }
        case 66: { // End FOR
            ForLabels labels = this->forLabels.back();
            this->forLabels.pop_back();

            // Após executar o corpo, realiza o incremento
            this->textCode += "JMP " + labels.increment + "\n";

            // Fim do laço
            this->textCode += labels.end + ":\n";

            break;
        }
        case 67: { // INCREMENT
            string id = this->readedId;

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr ||
                symbol->genre != "variable" ||
                symbol->type != "Int") {
                throw SemanticError("Invalid increment: " + id);
            }

            this->textCode += "LD " + id + "\n";
            this->textCode += "ADDI 1\n";
            this->textCode += "STO " + id + "\n";

            break;
        }
        case 68: { // DECREMENT
            string id = this->readedId;

            Symbol* symbol = this->findAccessibleSymbol(id);

            if (symbol == nullptr ||
                symbol->genre != "variable" ||
                symbol->type != "Int") {
                throw SemanticError("Invalid decrement: " + id);
            }

            this->textCode += "LD " + id + "\n";
            this->textCode += "SUBI 1\n";
            this->textCode += "STO " + id + "\n";

            break;
        }
        case 69: { // End function
            if (this->functionEndLabels.empty()) {
                throw SemanticError("Invalid function end");
            }

            string endLabel = this->functionEndLabels.back();
            this->functionEndLabels.pop_back();

            // Retorna ao ponto de chamada
            this->textCode += "RETURN 0\n";

            // Continuação do programa
            this->textCode += endLabel + ":\n";

            this->currentFunctionDefinitionName.clear();
            
            break;
        }
        case 70: { // Function argument
            size_t base = this->functionCallOperationBases.back();

            if (this->operacoes.size() != base + 1) {
                throw SemanticError("Invalid function argument");
            }

            string argumentType = this->operacoes.back();

            string functionName = this->pendingFunctionCallNames.back();
            size_t index = this->pendingFunctionArgumentIndexes.back();

            auto it = this->functionParameters.find(functionName);

            if (it == this->functionParameters.end() ||
                index >= it->second.size()) {
                throw SemanticError(
                    "Too many arguments for function '" + functionName + "'"
                );
            }

            const FunctionParameter& parameter = it->second[index];

            if (this->atribType(parameter.type, argumentType) == "ERROR") {
                throw SemanticError(
                    "Invalid argument type for function '" + functionName +
                    "': expected " + parameter.type +
                    ", received " + argumentType
                );
            }

            // Preserva o argumento em um temporário
            string temp = this->createTemp();

            this->textCode += "STO " + temp + "\n";

            this->pendingFunctionArgumentTemps.back().push_back(temp);

            // Avança para o próximo parâmetro
            this->pendingFunctionArgumentIndexes.back()++;

            this->operacoes.pop_back();

            break;
        }
        case 71: { // Begin return expression
            if (this->currentFunctionDefinitionName.empty()) {
                throw SemanticError("Return outside of function");
            }

            this->isReturnExpression = true;

            break;
        }
        case 72: { // Finish return expression

            if (this->operacoes.size() != 1) {
                throw SemanticError("Invalid return expression");
            }

            string expressionType = this->operacoes.back();

            string functionName = this->currentFunctionDefinitionName;

            Symbol* function = this->findAccessibleSymbol(functionName);

            if (function == nullptr || function->genre != "function") {
                throw SemanticError(
                    "Function '" + functionName + "' not found"
                );
            }

            if (function->type == "Void" || function->type == "void") {
                throw SemanticError(
                    "Void function '" + functionName +
                    "' cannot return a value"
                );
            }

            if (this->atribType(function->type, expressionType) == "ERROR") {
                throw SemanticError(
                    "Invalid return type for function '" + functionName +
                    "': expected " + function->type +
                    ", received " + expressionType
                );
            }

            // O resultado da expressão já está no acumulador
            this->textCode += "RETURN 0\n";

            this->operacoes.pop_back();
            this->isReturnExpression = false;

            break;
        }
        case 73: { // Begin declaration initializer
            this->isDeclarationInitializer = true;
            break;
        }
    
    }
    
    //this->printSymbols();
}

void Semantico::printAction(int action, const Token *token){
    std::cout << "Ação: " << action << ", Token: "  << token->getId()
              << ", Lexema: " << token->getLexeme() << std::endl;
};

void Semantico::printSymbols(){
    cout << endl;
    cout << "Tabela de símbolos: " << endl;
    cout << "ID | Type | Genre | Scope | Used | Init" << endl;
    //cout << "ID" << " | " << "TIPO" << endl;
    for(Symbol s : this->symbols){
        cout << s.id << " | " << s.type << " | " << s.genre << " | " << s.scope << " | " << s.used << " | " << s.init << endl;
    }
    cout << endl;
};

Symbol Semantico::createSymbol(string lexema, string genre){
    Symbol symbol{};
    symbol.type = this->readedType;
    symbol.id = lexema;
    symbol.genre = genre;
    
    if(genre == "parameter"){
        //quando um parametro é lido, ele esta dentro dos argumentos de uma funcao
        // entao ele tem o mesmo escopo da funcao, que é o proximo escopo
        symbol.scope = this->nextScope;
    }else{
        symbol.scope = this->scopes.back();
    }

    return symbol;
};


vector<Symbol*> Semantico::findSymbolsWithLexema(string lexema){
    vector<Symbol*> findedSymbols = {};
    
    for(Symbol& s : this->symbols){
        if(s.id == lexema) {
         findedSymbols.push_back(&s);
        }
    }
    
    return findedSymbols;
}

bool Semantico::alreadyDeclarated(string lexema){
    bool already = false;
    int currentScope = this->scopes.back();
    vector<Symbol*> findedSymbols = this->findSymbolsWithLexema(lexema);
    
    //achei varias declaracoes do lexema
    for(Symbol* s : findedSymbols){
        if(s->scope == currentScope){ //se alguma delas esta no mesmo escopo
            already = true;
            break;
        }
    }
    
    return already;
}



Symbol* Semantico::findAccessibleSymbol(const string& id) {

    // Percorre os escopos ativos do mais interno
    // para o mais externo
    for (auto it = this->scopes.rbegin();
         it != this->scopes.rend(); ++it) {

        int scope = *it;

        // Procura o identificador naquele escopo
        for (Symbol& symbol : this->symbols) {
            if (symbol.id == id &&
                symbol.scope == scope) {

                return &symbol;
            }
        }
    }

    return nullptr;
}


void Semantico::validateVectorElements(
    const string& expectedType
) {
    for (size_t i = 0;
         i < this->vectorElementTypes.size();
         i++) {

        string elementType =
            this->vectorElementTypes[i];

        string result = this->atribType(
            expectedType,
            elementType
        );

        if (result == "ERROR") {
            throw SemanticError(
                "Invalid vector element at position " +
                to_string(i) +
                ": expected " + expectedType +
                ", received " + elementType
            );
        }
    }

    this->vectorElementTypes.clear();
}


//CODE GENERATOR

string Semantico::generateData() {
    string code = ".data\n";

    for (const Symbol& symbol : this->symbols) {
        if (symbol.genre == "variable") {
            code += symbol.id + ": " + symbol.initialValue + "\n";
        }
        else if (symbol.genre == "vector") {
            code += symbol.id + ": " + symbol.initialVectorValues + "\n";
        }
        else if (symbol.genre == "parameter") {
            code += "PARAM_" + to_string(symbol.scope)
                  + "_" + symbol.id + ": 0\n";
        }
    }
    
    for (int i = 1; i <= this->tempCounter; i++) {
        code += "temp" + to_string(i) + ": 0\n";
    }

    return code;
}

string Semantico::generateAssembly() {
    string code = this->generateData();

    code += "\n.text\n";
    code += this->textCode;
    code += "HLT 0\n";

    return code;
}

string Semantico::createTemp() {
    string name = "temp" + to_string(++this->tempCounter);
    return name;
}


