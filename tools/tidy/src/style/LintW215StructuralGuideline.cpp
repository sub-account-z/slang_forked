// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/SelectExpressions.h"
#include "slang/ast/types/AllTypes.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w215_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        struct SelectVisitor : public ASTVisitor<SelectVisitor, true, true> {
            bool found = false;
            SourceLocation loc;
            void handle(const ElementSelectExpression& expr) {
                if (found)
                    return;
                auto& valType = expr.value().type->getCanonicalType();
                if (valType.kind == SymbolKind::PredefinedIntegerType) {
                    auto& pit = valType.as<PredefinedIntegerType>();
                    if (pit.integerKind == PredefinedIntegerType::Integer ||
                        pit.integerKind == PredefinedIntegerType::Time) {
                        found = true;
                        loc = expr.sourceRange.start();
                    }
                }
            }
            void handle(const RangeSelectExpression& expr) {
                if (found)
                    return;
                auto& valType = expr.value().type->getCanonicalType();
                if (valType.kind == SymbolKind::PredefinedIntegerType) {
                    auto& pit = valType.as<PredefinedIntegerType>();
                    if (pit.integerKind == PredefinedIntegerType::Integer ||
                        pit.integerKind == PredefinedIntegerType::Time) {
                        found = true;
                        loc = expr.sourceRange.start();
                    }
                }
            }
        };

        SelectVisitor v;
        symbol.visit(v);
        if (v.found)
            diags.add(diag::LintW215StructuralGuideline, v.loc);
    }
};

} // namespace lint_w215_structural_guideline

using namespace lint_w215_structural_guideline;

class LintW215StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW215StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW215StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports inappropriate bit-selects of integer or time variables";
    }
    std::string name() const override { return "LintW215StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports inappropriate bit-selects of integer or time variables";
    }
};

REGISTER(LintW215StructuralGuideline, LintW215StructuralGuideline, TidyKind::Style)
