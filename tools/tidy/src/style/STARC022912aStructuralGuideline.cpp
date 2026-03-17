// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022912a_structural_guideline {

static bool isInitialBlock(const ProceduralBlockSymbol& symbol) {
    return symbol.procedureKind == ProceduralBlockKind::Initial;
}

static void reportInitialBlock(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::STARC022912aStructuralGuideline, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::ProceduralBlockSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (isInitialBlock(symbol))
            reportInitialBlock(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022912a_structural_guideline

using namespace starc022912a_structural_guideline;

class STARC022912aStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022912aStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022912aStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Do not use initial blocks to describe synthesizable loop behavior";
    }
    std::string name() const override { return "STARC022912aStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects loop constructs placed inside initial blocks";
    }
};

REGISTER(STARC022912aStructuralGuideline, STARC022912aStructuralGuideline, TidyKind::Style)
