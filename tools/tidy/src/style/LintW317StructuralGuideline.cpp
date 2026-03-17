// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/VariableSymbols.h"
#include "slang/ast/types/NetType.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w317_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        auto* assign = symbol.getAssignment().as_if<AssignmentExpression>();
        if (!assign)
            return;

        auto& lhs = assign->left();
        if (lhs.kind == ExpressionKind::NamedValue) {
            auto& ref = lhs.as<NamedValueExpression>().symbol;
            if (ref.kind == SymbolKind::Net) {
                auto& net = ref.as<NetSymbol>();
                if (net.netType.netKind == NetType::Supply0 ||
                    net.netType.netKind == NetType::Supply1) {
                    diags.add(diag::LintW317StructuralGuideline, symbol.location);
                }
            }
        }
    }
};

} // namespace lint_w317_structural_guideline

using namespace lint_w317_structural_guideline;

class LintW317StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW317StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW317StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports assignment to a supply net";
    }
    std::string name() const override { return "LintW317StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports assignment to a supply net";
    }
};

REGISTER(LintW317StructuralGuideline, LintW317StructuralGuideline, TidyKind::Style)
