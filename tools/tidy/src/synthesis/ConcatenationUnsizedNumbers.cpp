// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <unordered_set>

#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/ast/symbols/ParameterSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace concatenation_unsized_numbers {

static bool hasExplicitDeclaredType(const ParameterSymbol& symbol) {
    auto declaredType = symbol.getDeclaredType();
    return declaredType->getTypeSyntax() || declaredType->getDimensionSyntax();
}

static const ParameterSymbol* getReferencedParameter(const Expression& expr) {
    auto& unwrapped = expr.unwrapImplicitConversions();
    if (unwrapped.kind == ExpressionKind::NamedValue) {
        auto& namedValue = unwrapped.as<NamedValueExpression>();
        return namedValue.symbol.as_if<ParameterSymbol>();
    }
    return nullptr;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    std::unordered_set<const ParameterSymbol*> unsizedParameters;

    void handle(const ParameterSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (hasExplicitDeclaredType(symbol))
            return;

        auto* initializer = symbol.getInitializer();
        if (initializer && initializer->isUnsizedInteger())
            unsizedParameters.emplace(&symbol);
    }

    void handle(const ConcatenationExpression& expr) {
        for (auto operand : expr.operands()) {
            auto& unwrapped = operand->unwrapImplicitConversions();
            if (unwrapped.isUnsizedInteger()) {
                diags.add(diag::ConcatenationUnsizedNumbers, operand->sourceRange.start());
                return;
            }

            if (auto* parameter = getReferencedParameter(unwrapped);
                parameter && unsizedParameters.contains(parameter)) {
                diags.add(diag::ConcatenationUnsizedNumbers, operand->sourceRange.start());
                return;
            }
        }
    }
};

} // namespace concatenation_unsized_numbers

using namespace concatenation_unsized_numbers;

class ConcatenationUnsizedNumbers : public TidyCheck {
public:
    [[maybe_unused]] explicit ConcatenationUnsizedNumbers(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::ConcatenationUnsizedNumbers; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports violations for concatenation of unsized numbers";
    }
    std::string name() const override { return "ConcatenationUnsizedNumbers"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports violations for concatenation of unsized numbers";
    }
};

REGISTER(ConcatenationUnsizedNumbers, ConcatenationUnsizedNumbers, TidyKind::Synthesis)
