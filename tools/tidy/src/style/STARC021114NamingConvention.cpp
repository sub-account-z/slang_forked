// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/parsing/LexerFacts.h"
#include "slang/syntax/AllSyntax.h"

#include <string>

using namespace slang;
using namespace slang::ast;
using namespace slang::parsing;

namespace starc021114_naming_convention {

static void reportReservedName(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::STARC021114NamingConvention, location);
}

static std::string normalizeIdentifier(std::string_view name) {
    std::string normalized(name);
    if (!normalized.empty() && normalized.front() == '\\')
        normalized.erase(normalized.begin());

    while (!normalized.empty() && std::isspace(static_cast<unsigned char>(normalized.back())))
        normalized.pop_back();

    return normalized;
}

static bool isReservedSystemVerilogWord(std::string_view name) {
    auto normalized = normalizeIdentifier(name);
    auto* keywordTable = LexerFacts::getKeywordTable(KeywordVersion::v1800_2023);
    return keywordTable && keywordTable->find(normalized) != keywordTable->end();
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isReservedSystemVerilogWord(symbol.name))
            reportReservedName(diags, symbol.location);
    }

    void handle(const slang::ast::FormalArgumentSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isReservedSystemVerilogWord(symbol.name))
            reportReservedName(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc021114_naming_convention

using namespace starc021114_naming_convention;

class STARC021114NamingConvention : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC021114NamingConvention(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC021114NamingConvention; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Do not use names containing the user specified pattern"; }
    std::string name() const override { return "STARC021114NamingConvention"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Do not use names containing the user specified pattern"; }
};

REGISTER(STARC021114NamingConvention, STARC021114NamingConvention, TidyKind::Style)
