// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/syntax/AllSyntax.h"
#include "slang/syntax/SyntaxVisitor.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w19_structural_guideline {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const slang::ast::InstanceBodySymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        auto* syntaxNode = symbol.getDefinition().getSyntax();
        if (!syntaxNode)
            return;

        // Check for integer vector literals where digit count exceeds declared size
        struct LitVisitor : public syntax::SyntaxVisitor<LitVisitor> {
            bool found = false;
            SourceLocation loc;
            void handle(const syntax::IntegerVectorExpressionSyntax& syntax) {
                if (found)
                    return;
                auto sizeText = syntax.size.rawText();
                auto baseText = syntax.base.rawText();
                auto valueText = syntax.value.rawText();
                if (sizeText.empty() || baseText.empty() || valueText.empty())
                    return;

                int declaredSize = 0;
                for (char c : sizeText) {
                    if (c >= '0' && c <= '9')
                        declaredSize = declaredSize * 10 + (c - '0');
                }
                if (declaredSize <= 0)
                    return;

                // Determine base and max digits
                int bitsPerDigit = 1;
                char base = 0;
                for (char c : baseText) {
                    char lc = c | 0x20;
                    if (lc == 'b') { bitsPerDigit = 1; base = 'b'; break; }
                    if (lc == 'o') { bitsPerDigit = 3; base = 'o'; break; }
                    if (lc == 'h') { bitsPerDigit = 4; base = 'h'; break; }
                    if (lc == 'd') { base = 'd'; break; }
                }

                if (base == 'd')
                    return; // Skip decimal, hard to count bits

                // Count meaningful digits (skip _)
                int digitCount = 0;
                for (char c : valueText) {
                    if (c != '_')
                        digitCount++;
                }

                int maxDigits = (declaredSize + bitsPerDigit - 1) / bitsPerDigit;
                if (digitCount > maxDigits) {
                    found = true;
                    loc = syntax.size.location();
                }
            }
        };

        LitVisitor v;
        syntaxNode->visit(v);
        if (v.found)
            diags.add(diag::LintW19StructuralGuideline, v.loc);
    }
};

} // namespace lint_w19_structural_guideline

using namespace lint_w19_structural_guideline;

class LintW19StructuralGuideline : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW19StructuralGuideline(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW19StructuralGuideline; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override {
        return "Reports the truncation of extra bits";
    }
    std::string name() const override { return "LintW19StructuralGuideline"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override {
        return "Reports the truncation of extra bits";
    }
};

REGISTER(LintW19StructuralGuideline, LintW19StructuralGuideline, TidyKind::Style)
