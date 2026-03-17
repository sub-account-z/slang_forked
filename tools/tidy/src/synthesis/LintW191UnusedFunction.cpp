// SPDX-FileCopyrightText: Michael Popoloski
// SPDX-License-Identifier: MIT

#include "ASTHelperVisitors.h"
#include "TidyDiags.h"

#include <unordered_set>

#include "slang/ast/expressions/CallExpression.h"
#include "slang/ast/symbols/SubroutineSymbols.h"

using namespace slang;
using namespace slang::ast;

namespace lint_w191_unused_function {

struct MainVisitor : public TidyVisitor, ASTVisitor<MainVisitor, true, true, false, true> {
    std::unordered_set<const SubroutineSymbol*> declared;
    std::unordered_set<const SubroutineSymbol*> used;

    explicit MainVisitor(Diagnostics& diagnostics) : TidyVisitor(diagnostics) {}

    void handle(const SubroutineSymbol& symbol) {
        NEEDS_SKIP_SYMBOL(symbol)
        if (symbol.subroutineKind == SubroutineKind::Function)
            declared.emplace(&symbol);
    }

    void handle(const CallExpression& expr) {
        if (expr.isSystemCall())
            return;

        if (auto* subroutine = std::get_if<const SubroutineSymbol*>(&expr.subroutine))
            used.emplace(*subroutine);

        visitDefault(expr);
    }

    void finalize() {
        for (auto* subroutine : declared) {
            if (!used.count(subroutine)) {
                diags.add(diag::LintW191UnusedFunction, subroutine->location);
                return;
            }
        }
    }
};

} // namespace lint_w191_unused_function

using namespace lint_w191_unused_function;

class LintW191UnusedFunction : public TidyCheck {
public:
    [[maybe_unused]] explicit LintW191UnusedFunction(
        TidyKind kind, std::optional<slang::DiagnosticSeverity> severity) :
        TidyCheck(kind, severity) {}

    bool check(const ast::RootSymbol& root, const slang::analysis::AnalysisManager&) override {
        MainVisitor visitor(diagnostics);
        root.visit(visitor);
        visitor.finalize();
        return diagnostics.empty();
    }

    DiagCode diagCode() const override { return diag::LintW191UnusedFunction; }
    DiagnosticSeverity diagDefaultSeverity() const override { return DiagnosticSeverity::Warning; }
    std::string diagString() const override { return "Function declared but not used"; }
    std::string name() const override { return "LintW191UnusedFunction"; }
    std::string description() const override { return shortDescription(); }
    std::string shortDescription() const override { return "Function declared but not used"; }
};

REGISTER(LintW191UnusedFunction, LintW191UnusedFunction, TidyKind::Synthesis)
