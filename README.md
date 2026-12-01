# Compiladores — compilador C++ e IDE web

Projeto da disciplina de Compiladores. Este repositório reúne o compilador em C++ e a IDE em Next.js, React, TypeScript e Monaco Editor. O compilador realiza as análises léxica, sintática e semântica e gera código assembly para a arquitetura BIP. A IDE envia o programa ao executável C++ e apresenta os resultados.

## Arquivos da entrega

- **Código-fonte do compilador:** `compiler-code/`, incluindo os analisadores, as tabelas geradas pelo GALS, as ações semânticas e o `main.cpp`.
- **Código-fonte da IDE:** `src/`, com os scripts e arquivos de configuração na raiz.
- **Instruções de compilação e execução:** este README.
- **Gramática do GALS:** pendente de inclusão em `gramatica/gramatica.gals`. O arquivo será adicionado posteriormente. Os fontes gerados já estão incluídos, portanto ele não é necessário para compilar ou executar esta versão.

## Estrutura

```text
.
├── compiler-code/             # Código-fonte C++
│   ├── main.cpp                # Entrada padrão → análise → JSON
│   ├── Lexico.cpp / .h          # Analisador léxico
│   ├── Sintatico.cpp / .h       # Analisador sintático
│   ├── Semantico.cpp / .h       # Análise semântica e geração de assembly
│   ├── Constants.cpp / .h       # Tabelas e constantes do GALS
│   └── ...                     # Token e classes de erro
├── compiler-code.xcodeproj/   # Projeto original do Xcode (opcional)
├── compiler/bin/               # Executável gerado, ignorado pelo Git
├── exemplos/programa.comp      # Programa para testar o compilador
├── gramatica/                  # Local reservado para o arquivo .gals
├── src/                        # IDE e API Next.js
├── scripts/build-compiler.mjs   # Compilação do C++ via npm
├── scripts/copy-monaco.mjs      # Prepara os arquivos locais do editor
├── tests/                      # Testes da integração da IDE
├── .env.example                # Configuração para o compilador real
└── package.json
```

Todos os comandos abaixo devem ser executados na raiz deste repositório, a pasta `ide`. Todos os fontes necessários estão incluídos neste repositório.

## Compilar e executar somente o compilador

Esta opção não precisa de Node.js nem da IDE. É necessário um compilador com suporte a **C++17**, como GCC ou Clang.

No macOS, as ferramentas de linha de comando do Xcode fornecem o compilador. No Linux, utilize GCC ou Clang. No Windows, execute estes comandos em um ambiente WSL com GCC ou Clang.

```bash
mkdir -p compiler/bin
c++ -std=c++17 -I compiler-code \
  compiler-code/main.cpp \
  compiler-code/Constants.cpp \
  compiler-code/Lexico.cpp \
  compiler-code/Sintatico.cpp \
  compiler-code/Semantico.cpp \
  -o compiler/bin/analisador
```

Se necessário, substitua `c++` por `g++` ou `clang++`.

Para analisar o programa de exemplo:

```bash
./compiler/bin/analisador < exemplos/programa.comp
```

O executável lê todo o código pela **entrada padrão** até EOF e escreve um objeto **JSON** na saída padrão. Não recebe o nome do arquivo como argumento. Para salvar a resposta:

```bash
./compiler/bin/analisador < exemplos/programa.comp > resultado.json
```

A resposta contém `success`, `tokens`, `symbols`, `diagnostics`, `console` e `assembly`. O processo retorna código **0** em caso de sucesso e **1** em caso de erro. Quando a análise falha, `assembly` é `null`. O programa analisado e o assembly gerado não são executados pelo compilador.

Exemplo incluído em `exemplos/programa.comp`:

```text
Int a = 10;
cout << a;
```

Os tipos e identificadores são sensíveis a maiúsculas e minúsculas; use `Int` conforme o exemplo.

## Executar com a IDE web

Requisitos: **Node.js 22** (versão indicada em `.nvmrc`), **npm** e um compilador **C++17** disponível no `PATH`. Se utilizar nvm, execute `nvm use` antes da instalação.

```bash
npm ci
npm run compiler:build
cp .env.example .env.local
npm run dev
```

Se já possuir `.env.local`, ajuste suas variáveis conforme o exemplo abaixo em vez de sobrescrever suas configurações.

Abra [http://localhost:3000](http://localhost:3000), digite o programa de exemplo e clique em **Analyze**, ou pressione **Ctrl+Enter / Cmd+Enter**. Consulte as abas **Console**, **Assembly**, **Tokens**, **Symbol Table** e **Problems**. Na aba Assembly é possível copiar o código ou baixar `program.asm` para uso no Bipide.

O `npm ci` instala as dependências fixadas em `package-lock.json` e copia os arquivos do Monaco para `public/monaco`. O editor é servido localmente. O script `compiler:build` compila os fontes deste repositório e gera `compiler/bin/analisador` (`analisador.exe` no Windows). Execute-o novamente sempre que alterar o C++.

Por padrão, o script usa `c++`. Para escolher outro compilador em macOS, Linux ou WSL:

```bash
CXX=g++ npm run compiler:build
```

### Configuração do compilador real

O arquivo `.env.example` já contém:

```dotenv
ANALYZER_BIN=./compiler/bin/analisador
ANALYZER_INPUT=stdin
ANALYZER_OUTPUT=json
ANALYZER_TIMEOUT_MS=5000
```

Copie essas configurações para `.env.local` e reinicie a IDE se alterar as variáveis. `ANALYZER_BIN` é relativo à raiz do repositório ou pode ser um caminho absoluto. No Windows nativo, utilize `./compiler/bin/analisador.exe`, com um compilador C++17 instalado no `PATH`; os comandos de shell deste README foram escritos para macOS, Linux e WSL.

Sem `ANALYZER_BIN`, a IDE entra em **modo de demonstração** e apresenta dados simulados. Para avaliar o compilador, mantenha o binário configurado e confirme o modo **Real** na interface. Um erro ao executar o binário configurado é apresentado como erro, sem usar os dados de demonstração.

### Build de produção local

Após instalar as dependências, compilar o C++ e configurar `.env.local`:

```bash
npm run build
npm start
```

A IDE precisa de um servidor Node.js com acesso ao executável C++, pois a API `/api/analyze` inicia o processo no servidor. Exportação estática não atende a essa integração.

## Verificações

```bash
npm run compiler:build
./compiler/bin/analisador < exemplos/programa.comp
npm run typecheck
npm run lint
npm test
npm run build
```

Os testes automatizados existentes verificam o contrato JSON, a API e o transporte entre a IDE e processos auxiliares. O comando com `exemplos/programa.comp` executa o compilador C++ real.

## Integração entre a IDE e o compilador

O frontend envia `{ "code": "Int a = 10; cout << a;", "filename": "main.comp" }` para `POST /api/analyze`. A API encaminha o código pela entrada padrão ao executável e normaliza sua resposta JSON. Os logs do analisador ficam no campo `console`; o campo `assembly` contém o código gerado em C++. A IDE não realiza as análises em JavaScript.

Os limites padrão são 256 KiB de código UTF-8, 1 MiB de saída, quatro processos simultâneos por processo Node e cinco segundos de execução. `ANALYZER_TIMEOUT_MS` aceita valores entre 100 e 60000 ms.

## Adicionar a gramática do GALS

Salve o arquivo final do GALS em **`gramatica/gramatica.gals`** e inclua-o na entrega. Depois, atualize a indicação de pendência na seção “Arquivos da entrega”. Não é necessário executar o GALS para compilar os fontes C++ já presentes. Caso gere novamente os analisadores, preserve as ações semânticas e o driver `main.cpp` usados nesta integração.

Dependências, executáveis gerados, arquivos de build, configurações pessoais do Xcode e `.env.local` são ignorados pelo Git. O arquivo `.env.example` deve acompanhar o código-fonte.
