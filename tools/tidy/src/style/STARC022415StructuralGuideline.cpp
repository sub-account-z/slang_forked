// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/MiscExpressions.h"
#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/statements/ConditionalStatements.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_set>
#include <vector>

using namespace slang;
using namespace slang::ast;

namespace starc022415_structural_guideline {

static const ValueSymbol* getBaseValueSymbol(const Expression& expr) {
    if (ValueExpressionBase::isKind(expr.kind))
        return &expr.as<ValueExpressionBase>().symbol;

    if (ElementSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<ElementSelectExpression>().value());

    if (RangeSelectExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<RangeSelectExpression>().value());

    if (MemberAccessExpression::isKind(expr.kind))
        return getBaseValueSymbol(expr.as<MemberAccessExpression>().value());

    return nullptr;
}

struct LatchInfo {
    const ValueSymbol* enable = nullptr;
    std::unordered_set<const ValueSymbol*> assigned;
    std::unordered_set<const ValueSymbol*> reads;
    SourceLocation location;
};

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, true, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    std::vector<LatchInfo> latches;

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.procedureKind != ProceduralBlockKind::AlwaysLatch)
            return;

        LatchInfo info;
        info.location = symbol.location;

        if (symbol.getBody().kind == StatementKind::Conditional) {
            auto& stmt = symbol.getBody().as<ConditionalStatement>();
            if (!stmt.conditions.empty() && stmt.conditions[0].expr)
                info.enable = getBaseValueSymbol(*stmt.conditions[0].expr);
        }

        symbol.visitStmts(makeVisitor([&](auto&, const AssignmentExpression& expr) {
            if (auto* lhs = getBaseValueSymbol(expr.left()))
                info.assigned.emplace(lhs);

            expr.right().visit(makeVisitor([&](auto&, const NamedValueExpression& valueExpr) {
                auto* value = valueExpr.getSymbolReference();
                auto* symbolRef = value ? value->as_if<ValueSymbol>() : nullptr;
                if (symbolRef)
                    info.reads.emplace(symbolRef);
            }));
        }));

        if (info.enable && !info.assigned.empty())
            latches.emplace_back(std::move(info));
    }

    void finalize() {
        for (size_t i = 0; i < latches.size(); i++) {
            for (size_t j = 0; j < latches.size(); j++) {
                if (i == j)
                    continue;

                auto& producer = latches[i];
                auto& consumer = latches[j];
                if (producer.enable != consumer.enable)
                    continue;

                bool dependent = false;
                for (auto* assigned : producer.assigned) {
                    if (consumer.reads.count(assigned)) {
                        dependent = true;
                        break;
                    }
                }

                if (dependent) {
                    diags.add(diag::STARC022415StructuralGuideline, consumer.location);
                    return;
                }
            }
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022415_structural_guideline

using namespace starc022415_structural_guideline;

class STARC022415StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022415StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        visitor.finalize();
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022415StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not place dependent two-level latches on the same enable phase";
    }
    std::string name() const override { return "STARC022415StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects same-phase dependent latch chains";
    }
};

REGISTER(STARC022415StructuralGuideline, STARC022415StructuralGuideline, TidyKind::Style)
