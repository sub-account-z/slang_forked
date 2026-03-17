// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/OperatorExpressions.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022146b_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const UnaryExpression& expr) {
        switch (expr.op) {
            case UnaryOperator::BitwiseAnd:
            case UnaryOperator::BitwiseOr:
            case UnaryOperator::BitwiseXor:
            case UnaryOperator::BitwiseNand:
            case UnaryOperator::BitwiseNor:
            case UnaryOperator::BitwiseXnor:
                if (expr.operand().type->getBitWidth() > 64)
                    diags.add(diag::STARC022146bStructuralGuideline, expr.sourceRange.start());
                break;
            default:
                break;
        }
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022146b_structural_guideline

using namespace starc022146b_structural_guideline;

class STARC022146bStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022146bStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022146bStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reduction of Large expression should not be performed (Verilog)";
    }
    std::string name() const override { return "STARC022146bStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reduction of Large expression should not be performed (Verilog)";
    }
};

REGISTER(STARC022146bStructuralGuideline, STARC022146bStructuralGuideline, TidyKind::Style)
