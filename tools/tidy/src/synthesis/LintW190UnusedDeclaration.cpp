// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include "slang/ast/expressions/CallExpression.h"
#include "slang/ast/symbols/SubroutineSymbols.h"
#include "slang/syntax/AllSyntax.h"

#include <unordered_set>

using namespace slang;
using namespace slang::ast;

namespace lint_w190_unused_declaration {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    std::unordered_set<const SubroutineSymbol*> declared;
    std::unordered_set<const SubroutineSymbol*> used;

    void handle(const slang::ast::SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)

        if (symbol.subroutineKind == SubroutineKind::Task) {
            declared.emplace(&symbol);
        }
    }

    void handle(const CallExpression& expr) {
        if (expr.isSystemCall())
            return;

        auto* callee = std::get_if<const SubroutineSymbol*>(&expr.subroutine);
        if (callee && *callee)
            used.emplace(*callee);
    }

    void finalize() {
        for (auto* subroutine : declared) {
            if (!used.count(subroutine)) {
                diags.add(diag::LintW190UnusedDeclaration, subroutine->location);
                return;
            }
        }
    }
};

} // namespace lint_w190_unused_declaration

using namespace lint_w190_unused_declaration;

class LintW190UnusedDeclaration : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW190UnusedDeclaration(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        visitor.finalize();
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW190UnusedDeclaration; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Task declared but not used"; }
    std::string name() const override { return "LintW190UnusedDeclaration"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Task declared but not used"; }
};

REGISTER(LintW190UnusedDeclaration, LintW190UnusedDeclaration, TidyKind::Synthesis)
