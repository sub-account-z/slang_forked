// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <unordered_set>

#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/symbols/ParameterSymbols.h"
#include "slang/parsing/TokenKind.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w175_unused_parameter {

static bool hasAdditionalIdentifierUse(const InstanceBodySymbol& symbol,
                                       const ParameterSymbol& parameter) {
    auto* syntax = symbol.getSyntax();
    if (!syntax)
        return false;

    size_t occurrences = 0;
    for (auto it = syntax->tokens_begin(); it != syntax->tokens_end(); ++it) {
        if (it->kind != parsing::TokenKind::Identifier)
            continue;

        if (it->valueText() != parameter.name)
            continue;

        occurrences++;
        if (occurrences > 1)
            return true;
    }

    return false;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    std::unordered_set<const ParameterSymbol*> declared;
    std::unordered_set<const ParameterSymbol*> used;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ParameterSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        declared.emplace(&symbol);
    }

    void handle(const NamedValueExpression& expr) {
        auto* symbol = expr.getSymbolReference();
        auto* parameter = symbol ? symbol->as_if<ParameterSymbol>() : nullptr;
        if (parameter)
            used.emplace(parameter);
    }

    void handle(const InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        visitDefault(symbol);

        for (auto& member : symbol.members()) {
            auto* parameter = member.as_if<ParameterSymbol>();
            if (!parameter || used.count(parameter))
                continue;

            if (hasAdditionalIdentifierUse(symbol, *parameter))
                used.emplace(parameter);
        }
    }

    void finalize() {
        for (auto* parameter : declared) {
            if (!used.count(parameter)) {
                diags.add(diag::LintW175UnusedParameter, parameter->location);
                return;
            }
        }
    }
};

} // namespace lint_w175_unused_parameter

using namespace lint_w175_unused_parameter;

class LintW175UnusedParameter : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW175UnusedParameter(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        visitor.finalize();
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW175UnusedParameter; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "A parameter has been defined but is not used"; }
    std::string name() const override { return "LintW175UnusedParameter"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A parameter has been defined but is not used";
    }
};

REGISTER(LintW175UnusedParameter, LintW175UnusedParameter, TidyKind::Synthesis)
