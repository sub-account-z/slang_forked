// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

#include <regex>

using namespace slang;
using namespace slang::ast;

namespace starc0211110_naming_convention {

static void reportNamingViolation(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::STARC0211110NamingConvention, location);
}

static bool isBasicSnakeCase(std::string_view name) {
    static const std::regex pattern(R"(^[a-z][a-z0-9]*(?:_[a-z0-9]+)*$)");
    return std::regex_match(name.begin(), name.end(), pattern);
}

static bool looksLikeClock(std::string_view name) {
    return name.find("clk") != std::string_view::npos || name.find("clock") != std::string_view::npos;
}

static bool looksLikeReset(std::string_view name) {
    return name.find("rst") != std::string_view::npos || name.find("reset") != std::string_view::npos;
}

static bool isPreferredClockName(std::string_view name) {
    static const std::regex pattern(R"(^clk(?:_[a-z0-9]+)*_(?:i|o|io)$)");
    return std::regex_match(name.begin(), name.end(), pattern);
}

static bool isPreferredResetName(std::string_view name) {
    static const std::regex pattern(R"(^rst(?:_[a-z0-9]+)*_(?:n)?(?:i|o|io)$)");
    return std::regex_match(name.begin(), name.end(), pattern);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::VariableSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (!isBasicSnakeCase(symbol.name)) {
            reportNamingViolation(diags, symbol.location);
            return;
        }

        if (looksLikeClock(symbol.name) && !isPreferredClockName(symbol.name)) {
            reportNamingViolation(diags, symbol.location);
            return;
        }

        if (looksLikeReset(symbol.name) && !isPreferredResetName(symbol.name))
            reportNamingViolation(diags, symbol.location);
    }

    void handle(const slang::ast::PortSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (!isBasicSnakeCase(symbol.name)) {
            reportNamingViolation(diags, symbol.location);
            return;
        }

        if (looksLikeClock(symbol.name) && !isPreferredClockName(symbol.name)) {
            reportNamingViolation(diags, symbol.location);
            return;
        }

        if (looksLikeReset(symbol.name) && !isPreferredResetName(symbol.name))
            reportNamingViolation(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc0211110_naming_convention

using namespace starc0211110_naming_convention;

class STARC0211110NamingConvention : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC0211110NamingConvention(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC0211110NamingConvention; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Signal names should follow snake_case, with conventional clock and reset suffixes"; }
    std::string name() const override { return "STARC0211110NamingConvention"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Requires snake_case naming and conventional clock/reset suffixes"; }
};

REGISTER(STARC0211110NamingConvention, STARC0211110NamingConvention, TidyKind::Style)
