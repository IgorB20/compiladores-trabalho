#ifndef SEMANTICO_H
#define SEMANTICO_H

#include "Token.h"
#include "SemanticError.h"
#include <list>
#include <vector>
#include <string>
#include <map>

using namespace std;

struct Symbol{
    string type;
    string id;
    string genre;
    int scope;
    bool used = false;
    bool init = false;
    
    //CODE GENERATION
    string initialValue = "0";
    string initialVectorValues = "";
};


struct FunctionParameter {
    string type;
    string assemblyId;
};

class Semantico
{
private:
    list<Symbol> symbols;
    string readedId;
    vector<string> readedIds;
    string lastDeclaratedId;
    string lastAttributionId;
    string readedType;
    vector<int> scopes = {0};
    int nextScope = 1;
    
    vector<string> operacoes;
    
    vector<string> vectorElementTypes;
    vector<string> pendingFunctionReturnTypes;
    
    void validateVectorElements(const string& expectedType);
    
    void printAction(int action, const Token *token);
    void printSymbols();
    bool alreadyDeclarated(string lexema);
    vector<Symbol*> findSymbolsWithLexema(string lexema);
    Symbol* findAccessibleSymbol(const string& id);
    Symbol createSymbol(string lexema, string genre);
    string resultType(
        string left,
        string op,
        string right
    );
    string atribType(
        string left,
        string right
    );
    
    
    // CODE GENERATION
    string readedIntValue = "";
    string readedVectorValues = "";
    string textCode = "";
    string readedVectorIndex = "";
    bool isOutputExpression = false;
    bool isAssignmentExpression = false;
    bool isSumOperation = false;
    bool isSubOperation = false;
    string pendingOperator = "";
    int tempCounter = 0;
    int parenthesesDepth = 0;
    vector<string> parenthesesTemps;
    vector<string> parenthesesOperators;
    vector<pair<bool, bool>> parenthesesOperationFlags;
    
    bool isAndOperation = false;
    string vectorAssignmentIndexTemp;
    
    vector<string> relationalLeftTemps;
    int relationalLabelCounter = 0;
    
    bool isConditionExpression = false;
    
    int ifLabelCounter = 0;
    vector<string> ifEndLabels;
    
    vector<string> ifElseEndLabels;
    
    int whileLabelCounter = 0;
    vector<pair<string, string>> whileLabels;
    
    int doWhileLabelCounter = 0;
    vector<string> doWhileStartLabels;
    
    struct ForLabels {
        string start;
        string increment;
        string body;
        string end;
    };

    int forLabelCounter = 0;
    vector<ForLabels> forLabels;
    
    int functionLabelCounter = 0;
    vector<string> functionEndLabels;
    
    vector<string> pendingFunctionCallNames;


    string currentFunctionDefinitionName;

    map<string, vector<FunctionParameter>> functionParameters;
    
    vector<size_t> pendingFunctionArgumentIndexes;
    
    bool isReturnExpression = false;
    
    vector<size_t> functionCallOperationBases;
    vector<string> functionCallOperators;
    vector<string> functionCallLeftTemps;
    
    vector<vector<string>> pendingFunctionArgumentTemps;
    
    bool isDeclarationInitializer = false;
    
public:
    const std::list<Symbol>& getSymbols() const {
         return symbols;
     }

    void executeAction(int action, const Token *token);
    string generateData();
    string generateAssembly();
    string createTemp();
};

#endif
