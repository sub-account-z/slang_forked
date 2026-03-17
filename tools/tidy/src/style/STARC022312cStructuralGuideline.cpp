// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/symbols/InstanceSymbols.h"
#include "slang/syntax/AllSyntax.h"

using namespace slang;
using namespace slang::ast;

namespace starc022312c_structural_guideline {

static bool isForbiddenPrimitive(const PrimitiveInstanceSymbol& symbol) {
    auto& primitiveType = symbol.primitiveType;
    return primitiveType.primitiveKind == PrimitiveSymbol::UserDefined &&
           primitiveType.isSequential;
}

static void reportPrimitiveUsage(Diagnostics& diags, SourceLocation location) {
    diags.add(diag::STARC022312cStructuralGuideline, location);
}

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const PrimitiveInstanceSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (isForbiddenPrimitive(symbol))
            reportPrimitiveUsage(diags, symbol.location);
    }

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        visitDefault(symbol);
    }
};

} // namespace starc022312c_structural_guideline

using namespace starc022312c_structural_guideline;

class STARC022312cStructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit STARC022312cStructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::STARC022312cStructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Avoid describing synthesizable storage behavior with sequential UDP primitives";
    }
    std::string name() const override { return "STARC022312cStructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Rejects sequential user-defined primitives used as storage elements";
    }
};

REGISTER(STARC022312cStructuralGuideline, STARC022312cStructuralGuideline, TidyKind::Style)
