// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/AssignmentExpressions.h"
#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/types/NetType.h"
#include "slang/numeric/SVInt.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w541_tristate_usage {

static bool containsHighImpedance(const SVInt& value) {
    if (!value.hasUnknown())
        return false;

    for (uint32_t index = 0; index < value.getBitWidth(); index++) {
        if (exactlyEqual(value[(int32_t)index], logic_t::z))
            return true;
    }

    return false;
}

static bool isTristateNet(const NetSymbol& symbol) {
    switch (symbol.netType.netKind) {
        case NetType::Tri:
        case NetType::Tri0:
        case NetType::Tri1:
        case NetType::TriReg:
        case NetType::TriAnd:
        case NetType::TriOr:
            return true;
        default:
            return false;
    }
}

struct ZFinder : ASTVisitor<ZFinder, false, true> {
    bool found = false;

    void handle(const UnbasedUnsizedIntegerLiteral& lit) {
        found = exactlyEqual(lit.getLiteralValue(), logic_t::z);
    }

    void handle(const IntegerLiteral& lit) {
        found = containsHighImpedance(lit.getValue());
    }
};

static void reportInferredTristate(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::LintW541TristateUsage, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const NetSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isTristateNet(symbol))
            reportInferredTristate(diags, symbol.location);
    }

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        ZFinder finder;
        symbol.getAssignment().visit(finder);
        if (finder.found)
            reportInferredTristate(diags, symbol.location);
    }

    void handle(const ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        symbol.visitStmts(makeVisitor([&](auto&, const AssignmentExpression& expr) {
            ZFinder finder;
            expr.right().visit(finder);
            if (finder.found)
                reportInferredTristate(diags, expr.sourceRange.start());
        }));
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }

};

} // namespace lint_w541_tristate_usage

using namespace lint_w541_tristate_usage;

class LintW541TristateUsage : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW541TristateUsage(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW541TristateUsage; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Note; }
    std::string diagString() const override {
        return "A tristate is inferred";
    }
    std::string name() const override { return "LintW541TristateUsage"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "A tristate is inferred";
    }
};

REGISTER(LintW541TristateUsage, LintW541TristateUsage, TidyKind::Synthesis)
