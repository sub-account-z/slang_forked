// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/parsing/LexerFacts.h"
#include "slang/syntax/AllSyntax.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <string>

using namespace slang;
using namespace slang::ast;
using namespace slang::parsing;

namespace starc051113_naming_convention {

static void reportReservedName(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::STARC051113NamingConvention, location);
}

static std::string normalizeIdentifier(std::string_view name) {
    std::string normalized(name);
    if (!normalized.empty() && normalized.front() == '\\')
        normalized.erase(normalized.begin());

    while (!normalized.empty() && std::isspace(static_cast<unsigned char>(normalized.back())))
        normalized.pop_back();

    return normalized;
}

static bool isReservedVhdlWord(std::string_view name) {
    static constexpr std::array<std::string_view, 8> vhdlKeywords = {
        "architecture", "begin", "downto", "end", "entity", "process", "signal", "variable"
    };

    std::string lowered(name);
    std::transform(lowered.begin(), lowered.end(), lowered.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });

    return std::find(vhdlKeywords.begin(), vhdlKeywords.end(), lowered) != vhdlKeywords.end();
}

static bool isReservedWord(std::string_view name) {
    auto normalized = normalizeIdentifier(name);
    auto* keywordTable = LexerFacts::getKeywordTable(KeywordVersion::v1800_2023);
    return (keywordTable && keywordTable->find(normalized) != keywordTable->end()) ||
           isReservedVhdlWord(normalized);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isReservedWord(symbol.name))
            reportReservedName(diags, symbol.location);
    }

    void handle(const slang::ast::FormalArgumentSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isReservedWord(symbol.name))
            reportReservedName(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc051113_naming_convention

using namespace starc051113_naming_convention;

class STARC051113NamingConvention : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC051113NamingConvention(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC051113NamingConvention; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Do not use the reserved Verilog, SystemVerilog, or VHDL keywords. (Verilog)"; }
    std::string name() const override { return "STARC051113NamingConvention"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Do not use the reserved Verilog, SystemVerilog, or VHDL keywords. (Verilog)"; }
};

REGISTER(STARC051113NamingConvention, STARC051113NamingConvention, TidyKind::Style)
