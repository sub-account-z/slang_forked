// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/LiteralExpressions.h"
#include "slang/ast/types/NetType.h"
#include "slang/numeric/SVInt.h"

using namespace slang;
using namespace slang::ast;

namespace tristate_usage {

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

static void reportTristateUsage(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::TristateUsage, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::NetSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (isTristateNet(symbol))
            reportTristateUsage(diags, symbol.location);
    }

    void handle(const ContinuousAssignSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        ZFinder finder;
        symbol.getAssignment().visit(finder);
        if (finder.found)
            reportTristateUsage(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace tristate_usage

using namespace tristate_usage;

class TristateUsage : public TidyCheck {
public:
    [[maybe_unused]] explicit TristateUsage(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::TristateUsage; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Tristate port detected";
    }
    std::string name() const override { return "TristateUsage"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Tristate port detected";
    }
};

REGISTER(TristateUsage, TristateUsage, TidyKind::Synthesis)
