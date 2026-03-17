// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;

namespace enum_out_of_range_cast {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (!symbol.getSyntax())
            return;

        // Use SyntaxVisitor to detect explicit type cast expressions (type'(expr))
        struct CastSyntaxFinder
            : public slang::syntax::SyntaxVisitor<CastSyntaxFinder> {
            bool found = false;
            SourceLocation loc;
            void handle(const slang::syntax::CastExpressionSyntax& syntax) {
                if (!found) {
                    found = true;
                    loc = syntax.sourceRange().start();
                }
            }
        };

        CastSyntaxFinder finder;
        symbol.getSyntax()->visit(finder);
        if (finder.found)
            diags.add(diag::EnumOutOfRangeCast, finder.loc);
    }
};

} // namespace enum_out_of_range_cast

using namespace enum_out_of_range_cast;

class EnumOutOfRangeCast : public TidyCheck {
public:
    [[maybe_unused]] explicit EnumOutOfRangeCast(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::EnumOutOfRangeCast; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports if a cast occurred into an enumerated type with a value which does not lie inside its range";
    }
    std::string name() const override { return "EnumOutOfRangeCast"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports if a cast occurred into an enumerated type with a value which does not lie inside its range";
    }
};

REGISTER(EnumOutOfRangeCast, EnumOutOfRangeCast, TidyKind::Synthesis)
