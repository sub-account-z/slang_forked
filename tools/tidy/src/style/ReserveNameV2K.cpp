// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/parsing/LexerFacts.h"
#include "slang/syntax/AllSyntax.h"

#include <cctype>
#include <string>

using namespace slang;
using namespace slang::ast;
using namespace slang::parsing;

namespace reserve_name_v2_k {

static std::string normalizeIdentifier(std::string_view name) {
    std::string normalized(name);
    if (!normalized.empty() && normalized.front() == '\\')
        normalized.erase(normalized.begin());

    while (!normalized.empty() && std::isspace(static_cast<unsigned char>(normalized.back())))
        normalized.pop_back();

    return normalized;
}

static bool isReservedVerilog2001Word(std::string_view name) {
    auto normalized = normalizeIdentifier(name);
    auto* keywordTable = LexerFacts::getKeywordTable(KeywordVersion::v1364_2001);
    return keywordTable && keywordTable->find(normalized) != keywordTable->end();
}

static void reportReservedWord(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::ReserveNameV2K, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isReservedVerilog2001Word(symbol.name))
            reportReservedWord(diags, symbol.location);
    }

    void handle(const slang::ast::FormalArgumentSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isReservedVerilog2001Word(symbol.name))
            reportReservedWord(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace reserve_name_v2_k

using namespace reserve_name_v2_k;

class ReserveNameV2K : public TidyCheck {
public:
    [[maybe_unused]] explicit ReserveNameV2K(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ReserveNameV2K; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Verilog 2001 reserved word used"; }
    std::string name() const override { return "ReserveNameV2K"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Verilog 2001 reserved word used"; }
};

REGISTER(ReserveNameV2K, ReserveNameV2K, TidyKind::Style)
