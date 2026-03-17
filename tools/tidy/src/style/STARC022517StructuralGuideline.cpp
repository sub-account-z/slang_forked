// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/symbols/MemberSymbols.h"
#include "slang/ast/statements/ConditionalStatements.h"

#include "slang/numeric/SVInt.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace starc022517_structural_guideline {

static bool hasUsableType(const Expression& expr) {
    return expr.type && !expr.type->isError();
}

static bool containsHighImpedance(const SVInt& value) {
    if (!value.hasUnknown())
        return false;

    for (uint32_t index = 0; index < value.getBitWidth(); index++) {
        if (exactlyEqual(value[(int32_t)index], logic_t::z))
            return true;
    }

    return false;
}

static bool containsZLiteral(const Expression& expr) {
    struct ZLiteralFinder : ASTVisitor<ZLiteralFinder, false, true> {
        bool found = false;

        void handle(const IntegerLiteral& lit) { found = containsHighImpedance(lit.getValue()); }

        void handle(const UnbasedUnsizedIntegerLiteral& lit) {
            found = exactlyEqual(lit.getLiteralValue(), logic_t::z);
        }
    } finder;

    expr.visit(finder);
    return finder.found;
}

static const ValueSymbol* getWholeAssignedSymbol(const Expression& expr) {
    if (!hasUsableType(expr))
        return nullptr;

    auto& unwrapped = expr.unwrapImplicitConversions();
    if (ValueExpressionBase::isKind(unwrapped.kind))
        return &unwrapped.as<ValueExpressionBase>().symbol;

    return nullptr;
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    std::unordered_set<const ValueSymbol*> tristateSignals;

    void handle(const ContinuousAssignSymbol& symbol) {
        auto* assignment = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!assignment)
            return;

        auto* assigned = getWholeAssignedSymbol(assignment->left());
        if (assigned && containsZLiteral(assignment->right()))
            tristateSignals.emplace(assigned);
    }

    void handle(const ConditionalStatement& statement) {
        for (auto& condition : statement.conditions) {
            auto* symbol = condition.expr->getSymbolReference();
            auto* value = symbol ? symbol->as_if<ValueSymbol>() : nullptr;
            if (value && tristateSignals.count(value)) {
                diags.add(diag::STARC022517StructuralGuideline, condition.expr->sourceRange.start());
                return;
            }
        }

        visitDefault(statement);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace starc022517_structural_guideline

using namespace starc022517_structural_guideline;

class STARC022517StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022517StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022517StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use tristate signals in if conditions";
    }
    std::string name() const override { return "STARC022517StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects tristate signals used as if-condition controls";
    }
};

REGISTER(STARC022517StructuralGuideline, STARC022517StructuralGuideline, TidyKind::Style)
